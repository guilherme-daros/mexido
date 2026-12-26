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
#include "mexido/xml/codec.hpp"

namespace {

std::array<std::byte, 4 << 20> memory;  // every choice has room for all of its elements
std::array<std::uint8_t, 1 << 14> output;

/// What the classes make of the document that the library wrote, written again.
std::string again(mexido::xml_codec& codec, const std::string& document, auto&& look) {
    const auto exi = codec.encode(document);
    mexido::arena arena(memory);
    const auto message = large::decode(exi, arena);
    CHECK(message.has_value());
    if (!message) std::printf("error %d\n", static_cast<int>(message.error().code));
    if (!message) return {};
    look(std::get<large::Large>(*message));
    const auto size = large::encode(std::get<large::Large>(*message), output);
    CHECK(size.has_value());
    if (!size) return {};
    const auto written = std::span(output).first(*size);
    CHECK(std::ranges::equal(written, exi));
    return codec.decode(written);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    mexido::exi_options options;
    options.strict = options.byte_aligned = std::string_view(argv[2]) == "strict";
    mexido::xml_codec codec(argv[1], {}, options);

    // Every choice, so that every event code from 0 to 299 is there.
    std::string choices;
    for (int i = 0; i < 300; ++i) choices += std::format("<choice><c{0}>{0}</c{0}></choice>", i);
    choices += "<choice xsi:nil=\"true\"/>";
    const std::string start = "<Large xmlns=\"urn:large\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">";
    again(codec, start + choices + "</Large>", [](const auto& m) {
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
        again(codec, start + "<choice><c1>1</c1></choice><row>" + row + "</row></Large>", [&](const auto& m) {
            CHECK(m.row && m.row->i0 == 1000);
            CHECK(m.row && m.row->i369.has_value() == (369 % step == 0));
        });
    }
    return failures != 0;
}
