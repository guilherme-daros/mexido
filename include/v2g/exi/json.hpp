#pragma once

// Renders messages as JSON, using the element names of the XSD. Meant for logs and tests:
// unlike the codec itself it allocates.

#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

#include "v2g/exi/grammar.hpp"

namespace v2g::exi {

namespace detail {

template <class T>
void json_struct(std::string& out, const T& value);

inline void json_text(std::string& out, std::string_view value) {
    constexpr char digits[] = "0123456789abcdef";
    out += '"';
    for (const char c : value) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            out += "\\u00";
            out += digits[c >> 4];
            out += digits[c & 15];
        } else {
            out += c;
        }
    }
    out += '"';
}

inline void json_binary(std::string& out, bytes value, text form) {
    out += '"';
    if (form == text::hex) {
        for (const std::uint8_t b : value) {
            out += "0123456789ABCDEF"[b >> 4];
            out += "0123456789ABCDEF"[b & 15];
        }
    } else {
        constexpr char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (std::size_t i = 0; i < value.size(); i += 3) {
            const std::size_t have = value.size() - i;
            const std::uint32_t group = std::uint32_t{value[i]} << 16 |
                                        (have > 1 ? std::uint32_t{value[i + 1]} << 8 : 0) |
                                        (have > 2 ? value[i + 2] : 0);
            out += digits[group >> 18];
            out += digits[group >> 12 & 63];
            out += have > 1 ? digits[group >> 6 & 63] : '=';
            out += have > 2 ? digits[group & 63] : '=';
        }
    }
    out += '"';
}

/// Decimal digits by repeated division by ten.
inline void json_big_integer(std::string& out, big_integer value) {
    std::string rest(value.magnitude.begin(), value.magnitude.end()), digits;
    do {
        unsigned remainder = 0;
        bool zero = true;
        for (char& c : rest) {
            const unsigned part = remainder << 8 | static_cast<unsigned char>(c);
            c = static_cast<char>(part / 10);
            remainder = part % 10;
            zero = zero && c == 0;
        }
        digits += static_cast<char>('0' + remainder);
        if (zero) rest.clear();
    } while (!rest.empty());
    if (value.negative && digits != "0") out += '-';
    out.append(digits.rbegin(), digits.rend());
}

template <class Codec>
struct text_form {};
template <text Text, std::uint32_t Min, std::uint32_t Max>
struct text_form<binary<Text, Min, Max>> {
    static constexpr text value = Text;
};

template <class T, class Codec>
void json_value(std::string& out, const T& value, Codec) {
    if constexpr (std::is_same_v<Codec, structure>) {
        json_struct(out, value);
    } else if constexpr (std::is_same_v<T, bool>) {
        out += value ? "true" : "false";
    } else if constexpr (std::is_enum_v<T>) {
        json_text(out, to_string(value));
    } else if constexpr (std::is_integral_v<T>) {
        out += std::to_string(value);
    } else if constexpr (std::is_same_v<T, std::string_view>) {
        json_text(out, value);
    } else if constexpr (std::is_same_v<T, big_integer>) {
        json_big_integer(out, value);
    } else {
        json_binary(out, value, text_form<Codec>::value);
    }
}

template <class T, class Codec>
void json_value(std::string& out, const T& value, attribute<Codec>) {
    json_value(out, value, Codec{});
}

template <std::size_t I, class T>
void json_field(std::string& out, const T& value) {
    using F = typename grammar<T>::fields::template at<I>;
    const auto& member = value.*F::member;
    const auto key = [&] {
        if (out.back() != '{') out += ',';
        json_text(out, grammar<T>::names[I]);
        out += ':';
    };
    if constexpr (std::is_same_v<typename F::shape, required>) {
        key();
        json_value(out, member, typename F::codec{});
    } else if constexpr (std::is_same_v<typename F::shape, optional>) {
        if (!member) return;
        key();
        json_value(out, *member, typename F::codec{});
    } else {
        if (member.empty()) return;
        key();
        out += '[';
        for (const auto& item : member) {
            if (&item != member.data()) out += ',';
            json_value(out, item, typename F::codec{});
        }
        out += ']';
    }
}

template <class T>
void json_struct(std::string& out, const T& value) {
    out += '{';
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (json_field<I>(out, value), ...);
    }(std::make_index_sequence<grammar<T>::fields::size>{});
    out += '}';
}

}  // namespace detail

template <class Schema>
std::string to_json(const typename Schema::message& message) {
    std::string out = "{";
    std::visit(
        [&](const auto& m) {
            detail::json_text(out, Schema::root_names[message.index()]);
            out += ':';
            detail::json_struct(out, m);
        },
        message);
    out += '}';
    return out;
}

}  // namespace v2g::exi
