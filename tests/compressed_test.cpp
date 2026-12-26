// Message classes with compression, for messages that are larger than those of classes_test: with
// channels that are compressed on their own, and with little memory. Built for options_5.conf, where
// the values are only grouped, and options_6.conf.
// usage: compressed_test <folder tests/library>

#include <array>
#include <cstddef>
#include <format>
#include <print>
#include <random>
#include <string>
#include <variant>
#include <vector>

#include "check.hpp"
#include "compression/deflate.hpp"
#include "mexido/engine/deflate.hpp"
#include "mexido/xml/codec.hpp"
#include "strict.hpp"
#include "types.hpp"

namespace {

constexpr bool is_compressed = types::schema::is_compressed;

/// The class must read what the library writes, and the other way round.
std::size_t check(mexido::xml_codec& codec, const std::string& xml, auto decode, auto encode) {
    std::vector<std::byte> memory(1 << 22), work(1 << 22);
    std::vector<std::uint8_t> out(1 << 20);
    const auto exi = codec.encode(xml);
    const auto text = codec.decode(exi);
    mexido::arena arena(memory);
    const auto message = decode(exi, arena);
    CHECK(message.has_value());
    if (!message) {
        std::println("  {} at bit {}", to_string(message.error().code), message.error().bit);
        return 0;
    }
    const auto write = [&](std::span<std::uint8_t> to, std::span<std::byte> with) {
        mexido::arena scratch(with);
        const auto size = std::visit([&](const auto& m) { return encode(m, to, scratch); }, *message);
        CHECK(scratch.used() == 0);
        return size;
    };
    const auto size = write(out, work);
    CHECK(size.has_value());
    if (!size) return 0;
    out.resize(*size);
    if (!is_compressed) CHECK(out == exi);
    CHECK(codec.decode(out) == text);
    mexido::arena again(memory);
    CHECK(decode(out, again).has_value());

    // Too little of anything is an error, and nothing else.
    std::vector<std::uint8_t> less(out.size() - 1);
    const auto full = write(less, work);
    CHECK(!full && full.error().code == mexido::errc::output_full);
    std::size_t enough = 0;
    for (std::size_t n = 64; n <= memory.size() && enough == 0; n += n / 3) {
        std::vector<std::byte> small(n);  // of its own, so that sanitizers see its end
        mexido::arena tight(small);
        const auto result = decode(out, tight);
        if (result) enough = n;
        else CHECK(result.error().code == mexido::errc::arena_full && tight.used() == 0);
    }
    CHECK(enough != 0);
    enough = 0;
    for (std::size_t n = 64; n <= work.size() && enough == 0; n += n / 3) {
        std::vector<std::byte> small(n);
        const auto result = write(out, small);
        if (result) enough = n;
        else CHECK(result.error().code == mexido::errc::arena_full);
    }
    CHECK(enough != 0);
    // Something behind the end.
    auto longer = exi;
    longer.insert(longer.end(), {0x03, 0x00});  // an empty stream
    mexido::arena third(memory);
    CHECK(!decode(longer, third));
    return out.size();
}

/// `count` values each of <Name> and <Note>, in folders.
std::string folders(std::size_t count, auto note) {
    std::string xml = "<Folder xmlns=\"urn:example:types\"><Name>top</Name>";
    for (std::size_t i = 0; i < count; ++i) {
        xml += std::format("<Folder hidden=\"{}\"><Name>n{}</Name><Note>{}</Note></Folder>", i % 3 == 0, i % 7, note(i));
    }
    return xml + "</Folder>";
}

void check_deflate() {
    std::mt19937 random(1);
    const auto round_trip = [](const std::vector<std::uint8_t>& in) -> std::size_t {
        std::array<std::uint16_t, 1024> latest;
        std::vector<std::uint8_t> out(in.size() + in.size() / 0xffff * 5 + 5);
        const auto size = mexido::detail::deflate_into(in, out, latest);
        CHECK(size.has_value());
        if (!size) return 0;
        std::vector<std::uint8_t> back;
        CHECK(mexido::inflate(std::span(out).first(*size), back, in.size()) == size && back == in);
        if (*size > 0) CHECK(!mexido::detail::deflate_into(in, std::span(out).first(*size - 1), latest));
        return *size;
    };
    CHECK(round_trip({}) == 2);
    for (const std::size_t n : {1u, 2u, 3u, 4u, 257u, 258u, 259u, 1000u, 32768u, 65535u, 65536u, 70000u, 200000u}) {
        std::vector<std::uint8_t> same(n, 'a'), noise(n), few(n), far(n);
        for (auto& b : noise) b = static_cast<std::uint8_t>(random());
        for (auto& b : few) b = static_cast<std::uint8_t>(random() % 3);
        for (std::size_t i = 0; i < n; ++i) far[i] = i < 32768 + n % 7 ? noise[i] : far[i - 32768 - n % 7];
        CHECK(round_trip(same) <= n / 100 + 10);
        CHECK(round_trip(noise) <= n + (n + 0xfffe) / 0xffff * 5);
        round_trip(few);
        round_trip(far);
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string folder = argv[1];
    mexido::exi_options options;
    options.strict = options.pre_compression = !is_compressed;
    options.compression = options.in_header = is_compressed;
    mexido::xml_codec types_codec(folder + "/types.xsd", {}, options), strict_codec(folder + "/strict.xsd", {}, options);
    const auto check_types = [&](const std::string& xml) {
        return check(types_codec, xml, [](const auto& exi, auto& arena) { return types::decode(exi, arena); },
                     [](const auto& m, auto out, auto& work) { return types::encode(m, out, work); });
    };
    std::mt19937 random(2);
    const auto noise = [&](std::size_t) {
        std::string text;
        for (int i = 0; i < 40; ++i) text += static_cast<char>('!' + random() % 90);
        for (auto& c : text) if (c == '<' || c == '&') c = 'x';
        return text;
    };
    // Around the limit of 100 values, for one channel and for all together.
    for (const std::size_t n : {0u, 1u, 24u, 25u, 32u, 33u, 34u, 99u, 100u, 101u, 300u}) {
        check_types(folders(n, [](std::size_t i) { return std::format("note {}", i); }));
    }
    const auto same = check_types(folders(1000, [](std::size_t) { return "the same words again and again"; }));
    const auto different = check_types(folders(1000, noise));
    CHECK(!is_compressed || same * 20 < different);

    std::string sheet = "<Sheet xmlns=\"urn:example:strict\"><level>5</level><either>true</either><mode>on</mode>";
    for (int i = 0; i < 40; ++i) {
        sheet += "<row>";
        for (int k = 0; k < i; ++k) sheet += std::format("<cell>{}</cell>", random() % 256);
        sheet += "</row>";
    }
    sheet += "<nilRow/><nilTagged/><nilLevel>4</nilLevel><nilMode>off</nilMode><label lang=\"en\">text</label></Sheet>";
    check(strict_codec, sheet, [](const auto& exi, auto& arena) { return strict::decode(exi, arena); },
          [](const auto& m, auto out, auto& work) { return strict::encode(m, out, work); });

    // More than one block of values.
    options.block_size = 10;
    options.in_header = false;
    types_codec.set_options(options);
    auto blocks = types_codec.encode(folders(20, [](std::size_t) { return "x"; }));
    std::vector<std::byte> memory(1 << 16);
    mexido::arena arena(memory);
    CHECK(!types::decode(blocks, arena));
    std::vector<types::Folder> many(1'000'000);
    for (auto& f : many) f.name = "a";
    std::vector<std::uint8_t> out(1 << 24);
    const auto size = types::encode(types::Folder{.name = "top", .folder = many}, out, arena);
    CHECK(!size && size.error().code == mexido::errc::too_many_values);

    check_deflate();
    return failures != 0;
}
