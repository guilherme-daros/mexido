// libFuzzer target; build with Clang and -DMEXIDO_FUZZ=ON. The first byte selects the schema,
// whether the rest is EXI or JSON, and how much memory there is. Besides memory errors it
// looks for broken promises:
// - whatever decodes can be encoded, and decodes to the same message again;
// - encoding is stable: the second round gives the same bytes;
// - an output buffer that is one byte too small is reported;
// - JSON written by to_json is read back as the same message.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "library.hpp"
#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "v2g/iso20/ac_grammar.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"
#include "v2g/iso20/dc_grammar.hpp"
#include "v2g/sap_grammar.hpp"
#include "v2g/xmldsig_grammar.hpp"

using namespace v2g;

namespace {

// Static, because clearing and poisoning fresh buffers would take most of the time. The
// address sanitizer still guards their ends.
constexpr std::size_t buffer_size = 1 << 20;
alignas(16) std::byte memory_a[buffer_size], memory_b[buffer_size], memory_c[buffer_size];
std::uint8_t out_a[buffer_size], out_b[buffer_size], out_c[buffer_size];

void require(bool condition, const char* what) {
    if (condition) return;
    std::fprintf(stderr, "broken promise: %s\n", what);
    std::abort();
}

template <class Schema>
void round_trip(const typename Schema::message& message) {
    const auto size = testing::encode<Schema>(message, out_a);
    require(size.has_value(), "a decoded message encodes");
    const auto shorter = testing::encode<Schema>(message, std::span(out_b).last(*size - 1));
    require(!shorter && shorter.error().code == mexido::errc::output_full, "a full buffer is an error");
    mexido::arena memory(memory_b);
    const auto back = testing::decode<Schema>(std::span(out_a).first(*size), memory);
    require(back.has_value(), "an encoded message decodes");
    const std::string json = mexido::to_json<Schema>(message);
    require(mexido::to_json<Schema>(*back) == json, "the message survives");

    memory.reset();
    const auto parsed = mexido::from_json<Schema>(json, memory);
    require(parsed.has_value(), "to_json writes what from_json reads");
    const auto size2 = testing::encode<Schema>(*parsed, out_b);
    require(size2 == size && std::equal(out_a, out_a + *size, out_b),
            "JSON keeps every bit");
}

template <class Schema>
void run(std::span<const std::uint8_t> in, bool json, bool small) {
    mexido::arena memory(std::span(memory_a).last(small ? 256 : buffer_size));
    if (!json) {
        if (const auto message = testing::decode<Schema>(in, memory)) round_trip<Schema>(*message);
        return;
    }
    const std::string text(in.begin(), in.end());  // an exact-size copy, to catch overruns
    const auto message = mexido::from_json<Schema>(text, memory);
    if (!message) return;
    // JSON may still break schema limits or contain invalid UTF-8; then encoding must fail.
    const auto size = testing::encode<Schema>(*message, out_c);
    if (!size) return;
    mexido::arena memory2(memory_c);
    const auto decoded = testing::decode<Schema>(std::span(out_c).first(*size), memory2);
    require(decoded.has_value(), "an encoded message decodes");
    round_trip<Schema>(*decoded);
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    if (size == 0) return 0;
    std::uint8_t n = 0;
    testing::for_each_schema([&]<class Schema> {
        if (n++ == data[0] % 8) run<Schema>({data + 1, size - 1}, (data[0] & 0x40) != 0, (data[0] & 0x80) != 0);
    });
    return 0;
}
