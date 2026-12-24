// Prints random messages as "namespace <tab> JSON <tab> EXI hex" for the Java comparison.

#include <cstdlib>
#include <vector>

#include "check.hpp"
#include "random_message.hpp"
#include "v2g/exi/json.hpp"

using namespace v2g;

template <class Schema>
static bool print_one(testing::source& s, std::vector<std::uint8_t>& out) {
    s.memory.reset();
    const auto message = testing::random_message<Schema>(s);
    const auto size = testing::encode_any(message, out);
    if (!size) {
        std::fprintf(stderr, "encode failed: %s\n", exi::to_string(size.error().code).data());
        return false;
    }
    std::printf("%s\t%s\t%s\n", Schema::uri.data(), exi::to_json<Schema>(message).c_str(),
                to_hex(std::span(out).first(*size)).c_str());
    return true;
}

int main(int argc, char** argv) {
    const int count = argc > 1 ? std::atoi(argv[1]) : 10;
    const std::uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    std::vector<std::byte> storage(1 << 24);
    std::vector<std::uint8_t> out(1 << 24);
    exi::arena memory(storage);
    testing::source s{std::mt19937_64(seed), memory};
    for (int i = 0; i < count; ++i) {
        bool ok = true;
        std::size_t n = 0;
        // Roughly in proportion to the number of messages: 2, 26, 10 and 4.
        constexpr std::size_t share[]{0, 1, 1, 1, 1, 2, 2, 3};
        testing::for_each_schema([&]<class Schema> {
            if (n++ == share[i % 8]) ok = print_one<Schema>(s, out);
        });
        if (!ok) return 1;
    }
}
