// Feeds damaged messages to the decoder. It may reject them or decode something else, but
// must never misbehave; build with -DMEXIDO_SANITIZE=ON to make that check meaningful.
// Whatever does decode must encode and decode again to the same message.

#include <vector>

#include "check.hpp"
#include "mexido/json/write.hpp"
#include "random_message.hpp"

using namespace v2g;

static long accepted = 0, rejected = 0;

// Reused, because allocating these for every input takes most of the time under the address
// sanitizer. Arenas use the last bytes of a block, so that it still sees any overrun.
constexpr std::size_t memory_size = 1 << 18;
static std::vector<std::byte> block_a(memory_size), block_b(memory_size);

template <class Schema>
static void feed(std::span<const std::uint8_t> bytes, std::size_t arena_size) {
    // Exact-size heap copies let the address sanitizer see any overrun.
    const std::vector<std::uint8_t> input(bytes.begin(), bytes.end());
    mexido::arena memory{std::span(block_a).last(arena_size)};
    const auto message = testing::decode<Schema>(input, memory);
    if (!message) {
        ++rejected;
        return;
    }
    ++accepted;
    std::vector<std::uint8_t> out(input.size() + 16);
    const auto size = testing::encode<Schema>(*message, out);
    CHECK(size.has_value());
    if (!size) return;
    mexido::arena memory2{std::span(block_b).last(arena_size)};
    const auto again = testing::decode<Schema>(std::span(out).first(*size), memory2);
    CHECK(again && mexido::to_json<Schema>(*again) == mexido::to_json<Schema>(*message));
}

template <class Schema>
static void run(std::uint64_t seed, int rounds) {
    std::vector<std::byte> storage(1 << 24);
    std::vector<std::uint8_t> out(1 << 20);
    mexido::arena memory(storage);
    testing::source s{std::mt19937_64(seed), memory};
    for (int round = 0; round < rounds; ++round) {
        memory.reset();
        const auto size = testing::encode<Schema>(testing::random_message<Schema>(s), out);
        CHECK(size.has_value());
        if (!size) return;
        std::vector<std::uint8_t> good(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(*size));
        feed<Schema>(good, memory_size);
        for (std::size_t n = 0; n < good.size(); n += 1 + good.size() / (good.size() > 4096 ? 8 : 64)) {
            feed<Schema>(std::span(good).first(n), memory_size);
        }
        // Large messages decode slowly under the sanitizers, so they get fewer attempts.
        const std::size_t flips = std::min<std::size_t>(good.size() * 8, good.size() > 4096 ? 40 : 400);
        for (std::size_t bit = 0; bit < flips; ++bit) {
            auto bad = good;
            bad[bit / 8] ^= static_cast<std::uint8_t>(0x80 >> bit % 8);
            feed<Schema>(bad, bit % 3 == 0 ? s.below(200) : memory_size);
        }
        std::vector<std::uint8_t> noise(s.below(64) + 1);
        for (auto& b : noise) b = static_cast<std::uint8_t>(s.engine());
        noise[0] = 0x80;
        feed<Schema>(noise, memory_size);
    }
}

int main(int argc, char** argv) {
    const std::uint64_t seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
    testing::for_each_schema([&]<class Schema> {
        run<Schema>(seed, std::is_same_v<Schema, iso20::common::schema> ? 50 : 20);
    });
    std::printf("%ld damaged or valid inputs accepted, %ld rejected, %d failures\n", accepted, rejected, failures);
    return failures != 0;
}
