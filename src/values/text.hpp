#pragma once

// Small helpers for XML text.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "mexido/engine/codec.hpp"

namespace mexido {

inline constexpr std::string_view white_space = " \t\r\n";

inline bool is_blank(std::string_view text) { return text.find_first_not_of(white_space) == text.npos; }

inline std::string_view trimmed(std::string_view text) {
    if (is_blank(text)) return {};
    text.remove_prefix(text.find_first_not_of(white_space));
    return text.substr(0, text.find_last_not_of(white_space) + 1);
}

/// Takes the next word off a white space separated list. Empty at the end.
inline std::string_view next_word(std::string_view& text) {
    text.remove_prefix(std::min(text.find_first_not_of(white_space), text.size()));
    const auto word = text.substr(0, text.find_first_of(white_space));
    text.remove_prefix(word.size());
    return word;
}

/// For error messages.
inline std::string shortened(std::string_view text) {
    if (text.size() <= 40) return std::string(text);
    auto end = std::size_t{37};
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    return std::string(text.substr(0, end)) + "...";
}

/// XML allows fewer characters than Unicode has.
inline bool is_xml_character(std::uint32_t c) {
    if (c < 0x20) return c == '\t' || c == '\n' || c == '\r';
    return detail::is_character(c) && c != 0xfffe && c != 0xffff;
}

inline bool is_xml_text(std::string_view text) {
    std::uint32_t c = 0;
    while (!text.empty()) {
        if (!detail::next_character(text, c) || !is_xml_character(c)) return false;
    }
    return true;
}

/// A name without colon.
inline bool is_xml_name(std::string_view text) {
    if (text.empty() || !is_xml_text(text)) return false;
    const auto lead = static_cast<unsigned char>(text[0]);
    if (lead == '-' || lead == '.' || (lead >= '0' && lead <= '9')) return false;
    return std::ranges::all_of(text, [](char c) {
        const auto lower = static_cast<char>(c | 0x20);
        return static_cast<unsigned char>(c) >= 0x80 || (lower >= 'a' && lower <= 'z') || (c >= '0' && c <= '9') ||
               c == '_' || c == '-' || c == '.';
    });
}

inline void append_utf8(std::string& out, std::uint32_t c) {
    const unsigned count = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    constexpr std::uint32_t lead[]{0, 0, 0xc0, 0xe0, 0xf0};
    for (unsigned k = 0; k < count; ++k) {
        const std::uint32_t part = c >> (6 * (count - 1 - k));
        out += static_cast<char>(k == 0 ? part | lead[count] : (part & 0x3f) | 0x80);
    }
}

/// The characters of a string whose length is already known.
inline std::string read_characters(bit_reader& r, std::uint64_t length) {
    std::string out;
    if (length > r.remaining() / 8) r.fail(errc::truncated);
    for (; r.ok() && length > 0; --length) {
        const auto c = r.uinteger();
        if (c > 0x10ffff || !detail::is_character(static_cast<std::uint32_t>(c))) r.fail(errc::invalid_character);
        if (r.ok()) append_utf8(out, static_cast<std::uint32_t>(c));
    }
    return out;
}

}  // namespace mexido
