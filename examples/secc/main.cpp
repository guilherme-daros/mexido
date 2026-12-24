// A simulated ISO 15118-20 charger (SECC) for Linux. Plain TCP only, one car at a time.
// usage: secc <interface> [--dynamic] [--no-bpt] [--stop-after N] [--once] [--json]

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "session.hpp"
#include "v2gtp.hpp"

namespace {

using clock_type = std::chrono::steady_clock;
/// How long the charger waits for the next request before it gives up on the car.
constexpr std::chrono::seconds sequence_timeout{60};

volatile std::sig_atomic_t interrupted = 0;

void print(const std::string& line) {
    std::puts(line.c_str());
    std::fflush(stdout);
}

class descriptor {
public:
    explicit descriptor(int fd = -1) : fd_(fd) {}
    descriptor(descriptor&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    descriptor& operator=(descriptor&& other) noexcept {
        std::swap(fd_, other.fd_);
        return *this;
    }
    ~descriptor() {
        if (fd_ >= 0) ::close(fd_);
    }
    int get() const { return fd_; }

private:
    int fd_;
};

int check(int result, const char* what) {
    if (result < 0) throw std::system_error(errno, std::generic_category(), what);
    return result;
}

sockaddr_in6 link_local_address(const std::string& interface) {
    ifaddrs* list = nullptr;
    check(::getifaddrs(&list), "getifaddrs");
    const std::unique_ptr<ifaddrs, void (*)(ifaddrs*)> guard(list, ::freeifaddrs);
    for (const ifaddrs* i = list; i != nullptr; i = i->ifa_next) {
        if (i->ifa_addr == nullptr || i->ifa_addr->sa_family != AF_INET6 || interface != i->ifa_name) continue;
        sockaddr_in6 address{};
        std::memcpy(&address, i->ifa_addr, sizeof address);
        if (IN6_IS_ADDR_LINKLOCAL(&address.sin6_addr)) return address;
    }
    throw std::runtime_error("no IPv6 link-local address on interface " + interface);
}

/// Cars ask for a charger by multicast to ff02::1, port 15118.
descriptor open_discovery(unsigned interface_index) {
    descriptor s(check(::socket(AF_INET6, SOCK_DGRAM | SOCK_CLOEXEC, 0), "UDP socket"));
    const int on = 1;
    check(::setsockopt(s.get(), IPPROTO_IPV6, IPV6_V6ONLY, &on, sizeof on), "IPV6_V6ONLY");
    check(::setsockopt(s.get(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof on), "SO_REUSEADDR");
    sockaddr_in6 any{};
    any.sin6_family = AF_INET6;
    any.sin6_port = htons(15118);
    check(::bind(s.get(), reinterpret_cast<const sockaddr*>(&any), sizeof any), "bind UDP port 15118");
    ipv6_mreq group{};
    check(::inet_pton(AF_INET6, "ff02::1", &group.ipv6mr_multiaddr), "inet_pton");
    group.ipv6mr_interface = interface_index;
    check(::setsockopt(s.get(), IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof group), "join ff02::1");
    return s;
}

/// Listens on a free port and stores it in `address`. ISO 15118 wants one from 49152 to 65535;
/// Linux's own choice may be lower, and cars do refuse that.
descriptor open_listener(sockaddr_in6& address) {
    descriptor s(check(::socket(AF_INET6, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0), "TCP socket"));
    std::random_device random;
    std::uniform_int_distribution<int> port(49152, 65535);
    for (int attempts = 100;; --attempts) {
        address.sin6_port = htons(static_cast<std::uint16_t>(port(random)));
        if (::bind(s.get(), reinterpret_cast<const sockaddr*>(&address), sizeof address) == 0) break;
        if (errno != EADDRINUSE || attempts == 0) check(-1, "bind TCP");
    }
    check(::listen(s.get(), 1), "listen");
    return s;
}

void answer_discovery(int udp, const sockaddr_in6& own) {
    using namespace secc;
    std::uint8_t in[64];
    sockaddr_in6 peer{};
    socklen_t size = sizeof peer;
    const ssize_t n = ::recvfrom(udp, in, sizeof in, 0, reinterpret_cast<sockaddr*>(&peer), &size);
    if (n != static_cast<ssize_t>(v2gtp::header_size + 2) || peer.sin6_scope_id != own.sin6_scope_id) return;
    const auto header = v2gtp::parse(in);
    if (!header || header->type != v2gtp::discovery_request || header->size != 2) return;
    // Payload: security (0x00 TLS, 0x10 none), transport (0x00 TCP).
    print(std::format("discovery request, car {} TLS", in[8] == 0 ? "wants" : "does not want"));

    std::uint8_t out[v2gtp::header_size + 20];
    const auto packed = v2gtp::pack({v2gtp::discovery_response, 20});
    std::memcpy(out, packed.data(), packed.size());
    std::memcpy(out + 8, &own.sin6_addr, 16);
    std::memcpy(out + 24, &own.sin6_port, 2);
    out[26] = 0x10;  // no TLS yet
    out[27] = 0x00;
    if (::sendto(udp, out, sizeof out, 0, reinterpret_cast<const sockaddr*>(&peer), size) < 0) {
        print(std::format("cannot answer discovery: {}", std::strerror(errno)));
    }
}

/// One TCP connection and the session on it.
class connection {
public:
    connection(descriptor socket, secc::charger& hardware, secc::session_config config)
        : socket_(std::move(socket)), session_(hardware, std::move(config)) {}

    int fd() const { return socket_.get(); }
    bool completed() const { return session_.completed(); }
    clock_type::time_point deadline() const { return deadline_; }

    /// Call when there is something to read. Returns false when the connection is over.
    bool read() {
        std::uint8_t chunk[4096];
        const ssize_t n = ::recv(fd(), chunk, sizeof chunk, 0);
        if (n < 0) return errno == EAGAIN || errno == EINTR;
        if (n == 0) return false;
        in_.insert(in_.end(), chunk, chunk + n);
        while (in_.size() >= secc::v2gtp::header_size) {
            const auto header = secc::v2gtp::parse(in_);
            if (!header || header->size > secc::v2gtp::max_payload) {
                print("not a V2GTP message");
                return false;
            }
            const std::size_t total = secc::v2gtp::header_size + header->size;
            if (in_.size() < total) break;
            const secc::reply r =
                session_.handle(header->type, std::span(in_).subspan(secc::v2gtp::header_size, header->size));
            in_.erase(in_.begin(), in_.begin() + static_cast<std::ptrdiff_t>(total));
            if (!r.payload.empty() && !write(r)) return false;
            if (r.close) return false;
            deadline_ = clock_type::now() + sequence_timeout;
        }
        return true;
    }

private:
    bool write(const secc::reply& r) {
        const auto header = secc::v2gtp::pack({r.type, static_cast<std::uint32_t>(r.payload.size())});
        std::vector<std::uint8_t> out(header.begin(), header.end());
        out.insert(out.end(), r.payload.begin(), r.payload.end());
        for (std::size_t sent = 0; sent < out.size();) {
            const ssize_t n = ::send(fd(), out.data() + sent, out.size() - sent, MSG_NOSIGNAL);
            if (n >= 0) {
                sent += static_cast<std::size_t>(n);
                continue;
            }
            if (errno == EINTR) continue;
            pollfd p{fd(), POLLOUT, 0};
            if (errno != EAGAIN || ::poll(&p, 1, 2000) <= 0) return false;
        }
        return true;
    }

    descriptor socket_;
    secc::session session_;
    std::vector<std::uint8_t> in_;
    clock_type::time_point deadline_ = clock_type::now() + sequence_timeout;
};

struct options {
    std::string interface;
    secc::session_config session;
    int stop_after = 0;
    bool once = false;
};

int run(const options& o) {
    sockaddr_in6 address = link_local_address(o.interface);
    const descriptor udp = open_discovery(address.sin6_scope_id);
    const descriptor listener = open_listener(address);
    char text[INET6_ADDRSTRLEN];
    ::inet_ntop(AF_INET6, &address.sin6_addr, text, sizeof text);
    print(std::format("charger ready on [{}%{}]:{}", text, o.interface, ntohs(address.sin6_port)));

    std::unique_ptr<secc::simulated_charger> hardware;
    std::unique_ptr<connection> car;  // declared after the hardware it uses
    for (;;) {
        if (interrupted != 0) {
            if (!car || interrupted > 1) return 0;
            hardware->request_stop();  // let the car finish; a second signal ends at once
        }
        int wait = 500;
        if (car) {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(car->deadline() - clock_type::now());
            if (left.count() <= 0) {
                print("the car has gone silent");
                car.reset();
                if (o.once) return 1;
                continue;
            }
            wait = static_cast<int>(std::min<long long>(wait, left.count() + 1));
        }
        pollfd fds[]{{udp.get(), POLLIN, 0}, {listener.get(), POLLIN, 0}, {car ? car->fd() : -1, POLLIN, 0}};
        if (::poll(fds, 3, wait) < 0) {
            if (errno == EINTR) continue;
            throw std::system_error(errno, std::generic_category(), "poll");
        }
        if (fds[0].revents != 0) answer_discovery(udp.get(), address);
        if (fds[2].revents != 0 && !car->read()) {
            const bool completed = car->completed();
            car.reset();
            print(std::format("session {} after {} charge loops, {:.1f} Wh", completed ? "completed" : "ABORTED",
                              hardware->loops(), hardware->energy_wh()));
            if (o.once) return completed ? 0 : 1;
        }
        if (fds[1].revents != 0) {
            descriptor s(::accept4(listener.get(), nullptr, nullptr, SOCK_CLOEXEC | SOCK_NONBLOCK));
            if (s.get() < 0) continue;
            if (car) {
                print("refused a second connection");
                continue;
            }
            print("car connected");
            hardware = std::make_unique<secc::simulated_charger>(o.stop_after);
            car = std::make_unique<connection>(std::move(s), *hardware, o.session);
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    options o;
    o.session.log = print;
    bool valid = argc >= 2 && argv[1][0] != '-';
    if (valid) o.interface = argv[1];
    for (int i = 2; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--dynamic") {
            o.session.preferred = secc::control_mode::dynamic;
        } else if (a == "--no-bpt") {
            o.session.bidirectional = false;
        } else if (a == "--json") {
            o.session.log_messages = true;
        } else if (a == "--once") {
            o.once = true;
        } else if (a == "--stop-after" && i + 1 < argc) {
            o.stop_after = std::atoi(argv[++i]);
        } else {
            valid = false;
        }
    }
    if (!valid) {
        std::fprintf(stderr, "usage: %s <interface> [--dynamic] [--no-bpt] [--stop-after N] [--once] [--json]\n", argv[0]);
        return 2;
    }
    struct sigaction action{};
    action.sa_handler = [](int) { interrupted = interrupted + 1; };
    ::sigaction(SIGINT, &action, nullptr);
    ::sigaction(SIGTERM, &action, nullptr);
    try {
        return run(o);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "secc: %s\n", e.what());
        return 1;
    }
}
