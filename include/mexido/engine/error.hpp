#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace mexido {

enum class errc : std::uint8_t {
    none,
    // encoding
    output_full,           // the output buffer is too small
    invalid_content,       // a required element is missing, or a list is too short or too long
    invalid_utf8,          // a string is not valid UTF-8
    // decoding
    truncated,             // the stream ended early
    trailing_data,         // something follows the message
    bad_header,            // not a plain EXI 1.0 header (0x80)
    unknown_root,          // the root element is not one of the generated messages
    invalid_event_code,    // an event code that the grammar does not define
    undeclared_content,    // legal EXI, but content the schema does not declare
    opaque_content,        // a known element that is not supported: rare signature parts, abstract types
    string_table_hit,      // a string by its number in the string table, which it is not in
    invalid_character,     // a string contains something that is not a Unicode character
    arena_full,            // the caller's arena is too small
    too_deep,              // an element that contains itself does so more than max_nesting times
    // both
    value_out_of_range,    // a number or enumeration outside its schema type
    length_out_of_range,   // a string or binary value of a length the schema forbids
    // with compression only
    damaged_compression,   // the compressed data is not valid
    too_many_values,       // more than one block of them, which message classes do not support
};

constexpr std::string_view to_string(errc e) {
    switch (e) {
        case errc::none: return "none";
        case errc::output_full: return "output_full";
        case errc::invalid_content: return "invalid_content";
        case errc::invalid_utf8: return "invalid_utf8";
        case errc::truncated: return "truncated";
        case errc::trailing_data: return "trailing_data";
        case errc::bad_header: return "bad_header";
        case errc::unknown_root: return "unknown_root";
        case errc::invalid_event_code: return "invalid_event_code";
        case errc::undeclared_content: return "undeclared_content";
        case errc::opaque_content: return "opaque_content";
        case errc::string_table_hit: return "string_table_hit";
        case errc::invalid_character: return "invalid_character";
        case errc::arena_full: return "arena_full";
        case errc::too_deep: return "too_deep";
        case errc::value_out_of_range: return "value_out_of_range";
        case errc::length_out_of_range: return "length_out_of_range";
        case errc::damaged_compression: return "damaged_compression";
        case errc::too_many_values: return "too_many_values";
    }
    return "?";
}

struct failure {
    errc code{};
    std::size_t bit{};  // position in the stream where the problem was noticed

    friend constexpr bool operator==(const failure&, const failure&) = default;
};

}  // namespace mexido
