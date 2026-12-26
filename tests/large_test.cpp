// Classes for types with hundreds of elements, compared with the library that reads the schema.
#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <variant>

#include "check.hpp"
#include "large.hpp"
#include "large_grammar.hpp"
#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "mexido/xml/codec.hpp"

namespace {

std::array<std::byte, 4 << 20> memory;  // every choice has room for all of its elements
std::array<std::byte, 4 << 20> more_memory;
std::array<std::uint8_t, 1 << 14> output;

/// Only compression needs memory to encode.
auto encode(const auto& message, mexido::arena& work) {
    if constexpr (requires { large::encode(message, output, work); }) {
        return large::encode(message, output, work);
    } else {
        return large::encode(message, output);
    }
}

/// Reads with the classes what the library wrote, and writes it again. The same with JSON.
void check(mexido::xml_codec& codec, const std::string& document, auto&& look) {
    const auto exi = codec.encode(document);
    mexido::arena arena(memory);
    const auto message = large::decode(exi, arena);
    CHECK(message.has_value());
    if (!message) std::printf("error %d\n", static_cast<int>(message.error().code));
    if (!message) return;
    look(std::get<large::Large>(*message));
    mexido::arena work(more_memory);
    const auto size = encode(std::get<large::Large>(*message), work);
    CHECK(size.has_value());
    if (!size) return;
    const auto written = std::span(output).first(*size);
    // Compressed, only the content has to be the same.
    CHECK(codec.options().compression ? codec.decode(written) == codec.decode(exi) : std::ranges::equal(written, exi));

    const auto json = mexido::to_json<large::schema>(*message);
    mexido::arena other(more_memory);
    const auto parsed = mexido::from_json<large::schema>(json, other);
    CHECK(parsed && mexido::to_json<large::schema>(*parsed) == json);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    mexido::exi_options options;
    const std::string_view variant = argv[2];
    options.strict = options.byte_aligned = variant == "strict";
    options.compression = variant == "compress";
    mexido::xml_codec codec(argv[1], {}, options);

    // Every choice, so that every event code from 0 to 299 is there.
    std::string choices;
    for (int i = 0; i < 300; ++i) choices += std::format("<choice><c{0}>{0}</c{0}></choice>", i);
    choices += "<choice xsi:nil=\"true\"/>";
    const std::string start = "<Large xmlns=\"urn:large\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">";
    check(codec, start + choices + "</Large>", [](const auto& m) {
        CHECK(m.choice.size() == 301);
        if (m.choice.size() != 301) return;
        CHECK(m.choice[0]->c0 == 0);
        CHECK(m.choice[255]->c255 == 255);
        CHECK(m.choice[256]->c256 == 256);
        CHECK(m.choice[299]->c299 == 299);
        CHECK(!m.choice[299]->c43);  // 299 - 256
        CHECK(!m.choice[300]);
    });

    // Rows with gaps: the last states of the table are more than 65535 events from its start.
    for (int step : {1, 2, 7, 129, 369}) {
        std::string row;
        for (int i = 0; i < 370; i += step) row += std::format("<i{0}>{1}</i{0}>", i, 1000 - i);
        check(codec, start + "<choice><c1>1</c1></choice><row>" + row + "</row></Large>", [&](const auto& m) {
            CHECK(m.row && m.row->i0 == 1000);
            CHECK(m.row && m.row->i369.has_value() == (369 % step == 0));
        });
    }
    // The code of the end after xsi:nil="true" comes after those of all attributes.
    std::string labels;
    for (int i = 0; i < 300; ++i) labels += std::format(" a{0}=\"{0}\"", i);
    for (const auto& element : {"<labels" + labels + "><last>1</last></labels>", std::string("<labels a299=\"5\"><last>1</last></labels>"),
                                std::string("<labels xsi:nil=\"true\"/>")}) {
        check(codec, start + "<choice><c1>1</c1></choice>" + element + "</Large>", [&](const auto& m) {
            CHECK(m.labels.has_value());
            if (!m.labels) return;
            CHECK(m.labels->has_value() != element.contains("nil"));
            CHECK(!*m.labels || (*m.labels)->a299.has_value());
        });
    }
    return failures != 0;
}
