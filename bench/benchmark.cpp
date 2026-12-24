// Measures the messages of a recorded charging session.
// usage: benchmark <tests/vectors/session.tsv>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "../tests/check.hpp"
#include "../tests/library.hpp"

using namespace v2g;

namespace {

/// Nanoseconds per call: the fastest of several rounds, which is the least disturbed one.
template <class F>
double measure(F&& f) {
    using clock = std::chrono::steady_clock;
    double best = 1e18;
    int repeat = 1;
    for (int round = 0; round < 12;) {
        const auto start = clock::now();
        for (int i = 0; i < repeat; ++i) f();
        const double ns = std::chrono::duration<double, std::nano>(clock::now() - start).count();
        if (ns < 2e6) {
            repeat *= 2;
            continue;
        }
        best = std::min(best, ns / repeat);
        ++round;
    }
    return best;
}

template <class Schema>
void report(std::string_view name, const std::vector<std::uint8_t>& stream) {
    std::vector<std::byte> storage(1 << 20);
    std::vector<std::uint8_t> out(1 << 16);
    exi::arena memory(storage);
    const auto message = testing::decode<Schema>(stream, memory);
    if (!message) return void(std::printf("%.*s does not decode\n", static_cast<int>(name.size()), name.data()));
    const std::size_t used = memory.used();
    volatile std::size_t sink = 0;  // keeps the calls
    const double encoding = measure([&] { sink = testing::encode<Schema>(*message, out).value_or(0); });
    std::vector<std::byte> other(1 << 20);
    const double decoding = measure([&] {
        exi::arena arena(other);
        sink = testing::decode<Schema>(stream, arena)->index();
    });
    std::printf("%-34.*s %6zu %9zu %9.0f %9.0f\n", static_cast<int>(name.size()), name.data(), stream.size(), used,
                encoding, decoding);
}

}  // namespace

int main(int argc, char** argv) {
    std::ifstream file(argc > 1 ? argv[1] : "");
    if (!file) return std::fprintf(stderr, "usage: benchmark <session.tsv>\n"), 1;
    std::printf("%-34s %6s %9s %9s %9s\n", "message", "bytes", "arena", "encode ns", "decode ns");
    for (std::string line; std::getline(file, line);) {
        const auto a = line.find('\t'), b = line.rfind('\t');
        const std::string uri = line.substr(0, a);
        const std::string name = line.substr(a + 3, line.find('"', a + 3) - a - 3);
        const auto stream = from_hex(std::string_view(line).substr(b + 1));
        testing::for_each_schema([&]<class Schema> {
            if (uri == Schema::uri && std::ranges::contains(Schema::root_names, name)) report<Schema>(name, stream);
        });
    }
}
