// libFuzzer target for the classes of library/types.xsd; build with Clang and -DMEXIDO_FUZZ=ON.
// The first byte selects EXI or JSON. Whatever is accepted must encode to bytes that decode, and
// neither EXI nor JSON may change those bytes any more. (The first encoding may differ from the
// input: 1.50 becomes 1.5, for example.)

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "types.hpp"
#include "types_grammar.hpp"

namespace {

constexpr std::size_t buffer_size = 1 << 20;
alignas(16) std::byte memory_a[buffer_size], memory_b[buffer_size];
std::uint8_t out_a[buffer_size], out_b[buffer_size];

void require(bool condition, const char* what) {
    if (condition) return;
    std::fprintf(stderr, "broken promise: %s\n", what);
    std::abort();
}

auto encode(const types::schema::message& message, std::span<std::uint8_t> out) {
    return std::visit([&](const auto& m) {
        if constexpr (requires { types::encode(m, out); }) {
            return types::encode(m, out);
        } else {  // with compression
            static std::byte work[2 * buffer_size];
            mexido::arena arena(work);
            return types::encode(m, out, arena);
        }
    }, message);
}

void round_trip(const types::schema::message& message, bool must_encode) {
    const auto size = encode(message, out_a);
    if (!size && !must_encode) return;  // JSON may hold values that the schema forbids
    require(size.has_value(), "a decoded message encodes");
    const auto same = [&](const types::schema::message& other) {
        const auto again = encode(other, out_b);
        return again == size && std::equal(out_a, out_a + *size, out_b);
    };
    mexido::arena memory(memory_b);
    const auto back = types::decode(std::span(out_a).first(*size), memory);
    require(back.has_value(), "an encoded message decodes");
    require(same(*back), "encoding is stable");
    const std::string json = mexido::to_json<types::schema>(*back);
    memory.reset();
    const auto parsed = mexido::from_json<types::schema>(json, memory);
    require(parsed.has_value(), "to_json writes what from_json reads");
    require(same(*parsed), "JSON keeps every bit");
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    if (size == 0) return 0;
    mexido::arena memory(memory_a);
    const std::span<const std::uint8_t> input(data + 1, size - 1);
    if (data[0] & 1) {
        const auto message = types::decode(input, memory);
        if (message) round_trip(*message, true);
    } else {
        const auto message =
            mexido::from_json<types::schema>({reinterpret_cast<const char*>(input.data()), input.size()}, memory);
        if (message) round_trip(*message, false);
    }
    return 0;
}
