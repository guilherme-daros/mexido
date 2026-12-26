// Message classes with other EXI options: the same bytes as the XML codec, which options_test
// compares with EXIficient. Built once for each of library/options_*.conf.
// usage: classes_test <folder tests/library> <number of the file>

#include <array>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <print>
#include <string>
#include <variant>
#include <vector>

#include "check.hpp"
#include "mexido/json/write.hpp"
#include "mexido/xml/codec.hpp"
#include "strict.hpp"
#include "strict_grammar.hpp"
#include "types.hpp"
#include "types_grammar.hpp"

namespace {

std::array<std::byte, 1 << 14> storage;

/// Those with compression need memory for it.
constexpr auto encode_types = [](const auto& m, auto& out) {
    if constexpr (requires { types::encode(m, out); }) {
        return types::encode(m, out);
    } else {
        static std::array<std::byte, 1 << 14> work;
        mexido::arena arena(work);
        return types::encode(m, out, arena);
    }
};
constexpr auto encode_strict = [](const auto& m, auto& out) {
    if constexpr (requires { strict::encode(m, out); }) {
        return strict::encode(m, out);
    } else {
        static std::array<std::byte, 1 << 14> work;
        mexido::arena arena(work);
        return strict::encode(m, out, arena);
    }
};

void check(mexido::xml_codec& codec, const std::string& xml, auto decode, auto encode, auto to_json) {
    const auto exi = codec.encode(xml);
    mexido::arena arena(storage);
    const auto message = decode(exi, arena);
    if (!message) {
        ++failures;
        std::println("{}\n  {}\n  {} at bit {}", xml, to_hex(exi), to_string(message.error().code), message.error().bit);
        return;
    }
    CHECK(!to_json(*message).empty());
    std::array<std::uint8_t, 1024> buffer;
    const auto size = std::visit([&](const auto& m) { return encode(m, buffer); }, *message);
    auto got = size ? to_hex(std::span(buffer).first(*size)) : std::string(to_string(size.error().code));
    if (size && codec.options().compression) {  // there is more than one way to compress
        const std::vector<std::uint8_t> bytes(buffer.begin(), buffer.begin() + static_cast<std::ptrdiff_t>(*size));
        if (codec.decode(bytes) == codec.decode(exi)) got = to_hex(exi);
    }
    if (got != to_hex(exi)) {
        ++failures;
        std::println("{}\n  expected {}\n  got      {}", xml, to_hex(exi), got);
    }
    // Every message that ends early must be refused, and nothing may be read behind the end.
    for (std::size_t n = 0; n < exi.size(); ++n) {
        const std::vector<std::uint8_t> part(exi.begin(), exi.begin() + static_cast<std::ptrdiff_t>(n));
        mexido::arena again(storage);
        CHECK(!decode(part, again));
    }
    // Damage: whatever is accepted can be written.
    for (std::size_t bit = 0; bit < exi.size() * 8; ++bit) {
        auto damaged = exi;
        damaged[bit / 8] = static_cast<std::uint8_t>(damaged[bit / 8] ^ 0x80u >> bit % 8);
        mexido::arena again(storage);
        const auto other = decode(damaged, again);
        if (!other) continue;
        CHECK(std::visit([&](const auto& m) { return encode(m, buffer); }, *other).has_value());
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const std::string folder = argv[1], variant = argv[2];
    mexido::exi_options options;
    options.strict = variant == "1" || variant == "3" || variant == "5";
    options.byte_aligned = variant == "2" || variant == "3";
    options.pre_compression = variant == "5";
    options.compression = options.in_header = variant == "6";
    if (variant == "3") {
        options.in_header = options.cookie = true;
        options.schema_id = "library";
    }
    if (variant == "4") {
        const std::string xs = "http://www.w3.org/2001/XMLSchema";
        options.representations = {{{xs, "decimal"}, "string"}, {{xs, "int"}, "decimal"},
                                   {{"urn:example:types", "ColorType"}, "string"}, {{xs, "gYear"}, "string"},
                                   {{xs, "hexBinary"}, "string"}, {{xs, "anySimpleType"}, "string"}};
    }
    mexido::xml_codec types_codec(folder + "/types.xsd", {}, options);
    // This schema does not have all of these types.
    std::erase_if(options.representations, [](const auto& r) { return !r.type.uri.starts_with("http"); });
    mexido::xml_codec strict_codec(folder + "/strict.xsd", {}, options);
    for (const auto* const name : {"values", "values_short", "folder", "settings", "settings_full"}) {
        std::ifstream in(folder + "/" + name + ".xml");
        check(types_codec, {std::istreambuf_iterator(in), {}}, [](auto exi, auto& arena) { return types::decode(exi, arena); },
              encode_types,
              [](const auto& m) { return mexido::to_json<types::schema>(m); });
    }
    std::ifstream in(folder + "/strict.txt");
    int count = 0;
    for (std::string xml; std::getline(in, xml); ++count) {
        check(strict_codec, xml, [](auto exi, auto& arena) { return strict::decode(exi, arena); },
              encode_strict,
              [](const auto& m) { return mexido::to_json<strict::schema>(m); });
    }
    CHECK(count == 4);
    // Another header means other options.
    mexido::arena arena(storage);
    const auto plain = strict::decode(from_hex("8000"), arena);
    if (variant == "3") CHECK(!plain && plain.error().code == mexido::errc::bad_header);
    return failures != 0;
}
