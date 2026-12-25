// Message classes generated from library/types.xsd: the data types and structures that library.xsd
// leaves out. The expected bytes come from EXIficient; see exificient/encode.sh.
// usage: types_test <types.tsv>

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <string>

#include "check.hpp"
#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "types.hpp"
#include "types_grammar.hpp"

using namespace types;
using mexido::errc;

namespace {

std::map<std::string, std::string> expected;
std::array<std::byte, 1 << 14> storage;

constexpr std::array<std::int32_t, 3> numbers{1, -2, 300};
constexpr std::array<Color, 2> two_colors{Color::blue, Color::red};
constexpr std::array<Color, 1> one_color{Color::green};
constexpr std::array<std::span<const Color>, 2> colors{two_colors, one_color};
// 123456789012345678901234567890
constexpr std::array<std::uint8_t, 13> huge{0x01, 0x8e, 0xe9, 0x0f, 0xf6, 0xc3, 0x73, 0xe0, 0xee, 0x4e, 0x3f, 0x0a, 0xd2};
constexpr std::array<std::string_view, 2> words{"one", "two"};
constexpr std::array<std::uint8_t, 2> key_1{0x00, 0xff};
constexpr std::array<std::uint8_t, 1> key_2{0xab};
constexpr std::array<mexido::bytes, 2> keys{key_1, key_2};
const Values values{
    .version = mexido::decimal{.whole = 2, .fraction = 5, .fraction_digits = 1},
    .price = {.negative = true, .whole = 1234, .fraction = 500, .fraction_digits = 4},
    .ratio = {.mantissa = 125, .exponent = -5},
    .at = {.year = 2024, .month = 2, .day = 29, .hour = 23, .minute = 59, .second = 58, .nanosecond = 50'000'000, .zone = 330},
    .day = mexido::date_time{.year = 1969, .month = 7, .day = 20, .zone = 0},
    .opens = mexido::date_time{.hour = 8, .minute = 30},
    .year = mexido::date_time{.year = -44},
    .birthday = mexido::date_time{.month = 12, .day = 31},
    .pin = "0420",
    .numbers = numbers,
    .colors = colors,
    .either = "red",
    .huge = mexido::big_integer{.magnitude = huge},
    .small = 100,
    .flag = true,
    .volts = Volts::_400,
    .words = words,
    .keys = keys,
    .anything = "P1D"};
const Values values_short{.ratio = mexido::floating::infinity(), .at = {.year = 2000, .month = 1, .day = 1}, .pin = "12a4"};

const Folder b{.name = "b"};
const std::array<Folder, 2> inner{{{.hidden = true, .name = "a", .note = "n", .folder = {&b, 1}}, {.name = "c"}}};
const Folder target{.name = "d"};
const Folder folder{.hidden = false, .name = "root", .folder = inner, .link = Link{&target}};

const Settings settings{.speed = 40, .limit = mexido::nillable<std::int32_t>{}, .owner = mexido::nillable<Owner>{}};
const Settings settings_full{
    .speed = 40, .limit = 5, .owner = Owner{.since = mexido::date_time{.year = 1999}, .id = 7}};

std::string json(const schema::message& message) { return mexido::to_json<schema>(message); }

void check(const std::string& file, const auto& message) {
    std::array<std::uint8_t, 512> buffer;
    const auto size = encode(message, buffer);
    CHECK(size.has_value());
    if (!size) return;
    const auto hex = to_hex(std::span(buffer).first(*size));
    if (hex != expected[file]) {
        ++failures;
        std::printf("%s\n  mexido     %s\n  exificient %s\n", file.c_str(), hex.c_str(), expected[file].c_str());
    }
    mexido::arena arena(storage);
    const auto back = decode(from_hex(expected[file]), arena);
    CHECK(back.has_value());
    if (!back) return;
    CHECK(encode(std::get<std::decay_t<decltype(message)>>(*back), buffer) == size);
    CHECK(to_hex(std::span(buffer).first(*size)) == expected[file]);
}

errc encoding_error(const auto& message) {
    std::array<std::uint8_t, 512> buffer;
    const auto size = encode(message, buffer);
    return size ? errc::none : size.error().code;
}

template <class Change>
errc error_after(Change change) {
    Values v = values;
    change(v);
    return encoding_error(v);
}

void check_json() {
    CHECK(json(values) ==
          R"({"Values":{"version":2.5,"Price":-1234.0500,"Ratio":125e-5,"At":"2024-02-29T23:59:58.05+05:30",)"
          R"("Day":"1969-07-20Z","Opens":"08:30:00","Year":"-0044","Birthday":"--12-31","Pin":"0420",)"
          R"("Numbers":[1,-2,300],"Colors":[["blue","red"],["green"]],"Either":"red",)"
          R"("Huge":123456789012345678901234567890,"Small":100,"Flag":true,"Volts":"400","Words":["one","two"],"Keys":["00FF","AB"],"Anything":"P1D"}})");
    CHECK(json(settings) == R"({"Settings":{"Speed":40,"Limit":null,"Owner":null}})");
    CHECK(json(folder).starts_with(R"({"Folder":{"hidden":false,"Name":"root","Folder":[{"hidden":true,)"));
}

void check_limits() {
    CHECK(error_after([](Values& v) { v.small = 101; }) == errc::value_out_of_range);
    CHECK(error_after([](Values& v) { v.price.fraction = 12345; }) == errc::value_out_of_range);
    CHECK(error_after([](Values& v) { v.price.fraction_digits = 20; }) == errc::value_out_of_range);
    CHECK(error_after([](Values& v) { v.at.month = 13; }) == errc::value_out_of_range);
    CHECK(error_after([](Values& v) { v.at.zone = 900; }) == errc::value_out_of_range);
    // Whatever mantissa it has, NaN is written the same way.
    std::array<std::uint8_t, 64> nan_a, nan_b;
    Values odd = values_short;
    std::array<std::uint8_t, 256> limit_buffer;
    odd.ratio = {.mantissa = 10, .exponent = 16383};  // the zero cannot move into the exponent
    CHECK(encode(odd, limit_buffer).has_value());
    odd.ratio = {.mantissa = 10, .exponent = 16384};
    CHECK(!encode(odd, limit_buffer).has_value());
    odd.ratio = mexido::floating::nan();
    const auto size_a = encode(odd, nan_a);
    odd.ratio.mantissa = 36;
    CHECK(size_a && encode(odd, nan_b) == size_a && std::equal(nan_a.begin(), nan_a.begin() + *size_a, nan_b.begin()));
    CHECK(error_after([](Values& v) { v.huge = mexido::big_integer{}; }) == errc::value_out_of_range);
    CHECK(error_after([](Values& v) { v.huge->negative = true; }) == errc::value_out_of_range);

    // <Speed>40</Speed> once and twice. EXI has no limit in xs:all, but the schema does.
    {
        mexido::arena arena(storage);
        CHECK(decode(from_hex("80414180"), arena).has_value());
        const auto twice = decode(from_hex("8041401418"), arena);
        CHECK(!twice && twice.error().code == errc::invalid_content);
    }

    // A type that contains itself is only decoded down to max_nesting.
    std::array<Folder, mexido::max_nesting + 2> chain;
    for (std::size_t i = 0; i < chain.size(); ++i) {
        chain[i].name = "x";
        if (i > 0) chain[i].folder = {&chain[i - 1], 1};
    }
    std::array<std::uint8_t, 512> buffer;
    for (const std::size_t depth : {chain.size() - 1, chain.size()}) {
        const auto size = encode(chain[depth - 1], buffer);
        CHECK(size.has_value());
        mexido::arena arena(storage);
        const auto back = decode(std::span(buffer).first(size.value_or(0)), arena);
        // The document's own folder is not nested yet.
        CHECK(back.has_value() == (depth <= mexido::max_nesting + 1));
        if (!back) CHECK(back.error().code == errc::too_deep);
    }

    // Every shorter stream and every smaller arena has to fail cleanly.
    for (const auto& [file, hex] : expected) {
        const auto bytes = from_hex(hex);
        for (std::size_t n = 0; n < bytes.size(); ++n) {
            mexido::arena arena(storage);
            CHECK(!decode(std::span(bytes).first(n), arena));
        }
        mexido::arena whole(storage);
        CHECK(decode(bytes, whole).has_value());
        for (std::size_t n = 0; n < whole.used(); ++n) {
            mexido::arena arena(std::span<std::byte>(storage).first(n));
            const auto back = decode(bytes, arena);
            CHECK(!back && back.error().code == errc::arena_full);
        }
    }
}

void check_from_json() {
    for (const schema::message& message : {schema::message(values), schema::message(values_short), schema::message(folder),
                                           schema::message(settings), schema::message(settings_full)}) {
        mexido::arena arena(storage);
        const auto back = mexido::from_json<schema>(json(message), arena);
        CHECK(back && json(*back) == json(message));
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream in(argv[1]);
    for (std::string file, hex; std::getline(in, file, '\t') && std::getline(in, hex);) expected[file] = hex;
    CHECK(expected.size() == 5);
    check("values.xml", values);
    check("values_short.xml", values_short);
    check("folder.xml", folder);
    check("settings.xml", settings);
    check("settings_full.xml", settings_full);
    check_json();
    check_limits();
    check_from_json();
    return failures == 0 ? 0 : 1;
}
