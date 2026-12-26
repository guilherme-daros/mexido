#pragma once

// Renders messages as JSON, using the element names of the XSD. Meant for logs and tests:
// unlike the codec itself it allocates.

#include <cstdint>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

#include "mexido/engine/grammar.hpp"

namespace mexido {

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

inline void append_binary(std::string& out, bytes value, text form) {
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
}

/// Decimal digits by repeated division by ten.
inline void append_big_integer(std::string& out, big_integer value) {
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

inline void append_digits(std::string& out, std::uint64_t value, std::size_t width) {
    const auto digits = std::to_string(value);
    if (digits.size() < width) out.append(width - digits.size(), '0');
    out += digits;
}

inline void append_decimal(std::string& out, const decimal& value) {
    if (value.negative) out += '-';
    out += std::to_string(value.whole);
    if (value.fraction_digits == 0) return;
    out += '.';
    append_digits(out, value.fraction, value.fraction_digits);
}

inline void append_floating(std::string& out, const floating& value) {
    if (value.exponent == floating::special) {
        out += value.mantissa == 1 ? "\"INF\"" : value.mantissa == -1 ? "\"-INF\"" : "\"NaN\"";
        return;
    }
    out += std::to_string(value.mantissa);
    if (value.exponent != 0) out += "e" + std::to_string(value.exponent);
}

/// The text that XML Schema has for it.
inline void append_date(std::string& out, const date_time& t, date_form form) {
    const bool year = form == date_form::date_time || form == date_form::date || form == date_form::year ||
                      form == date_form::year_month;
    const bool time = form == date_form::date_time || form == date_form::time;
    const bool day = form == date_form::date_time || form == date_form::date || form == date_form::month_day ||
                     form == date_form::day;
    const bool month = form != date_form::time && form != date_form::year && form != date_form::day;
    if (year) {
        if (t.year < 0) out += '-';
        append_digits(out, static_cast<std::uint64_t>(t.year < 0 ? -std::int64_t{t.year} : t.year), 4);
    }
    if (month) {
        out += year ? "-" : "--";
        append_digits(out, t.month, 2);
    }
    if (day) {
        out += month ? "-" : "---";
        append_digits(out, t.day, 2);
    }
    if (time) {
        if (day) out += 'T';
        append_digits(out, t.hour, 2);
        out += ':';
        append_digits(out, t.minute, 2);
        out += ':';
        append_digits(out, t.second, 2);
        if (t.nanosecond != 0) {
            out += '.';
            append_digits(out, t.nanosecond, 9);
            while (out.back() == '0') out.pop_back();
        }
    }
    if (!t.zone) return;
    if (*t.zone == 0) {
        out += 'Z';
        return;
    }
    const auto minutes = static_cast<std::uint64_t>(*t.zone < 0 ? -*t.zone : *t.zone);
    out += *t.zone < 0 ? '-' : '+';
    append_digits(out, minutes / 60, 2);
    out += ':';
    append_digits(out, minutes % 60, 2);
}

template <date_form Form>
void json_value(std::string& out, const date_time& value, date_value<Form>) {
    out += '"';
    append_date(out, value, Form);
    out += '"';
}

template <class T, class Codec, std::uint32_t Attributes>
void json_value(std::string& out, const nillable<T>& value, or_nil<Codec, Attributes>);
template <class T, class Item, std::uint32_t Min, std::uint32_t Max>
void json_value(std::string& out, const std::span<const T>& value, items<Item, Min, Max>);

template <class T, class Codec>
void json_value(std::string& out, const T& value, Codec) {
    if constexpr (std::is_same_v<Codec, structure> || std::is_same_v<Codec, nested>) {
        json_struct(out, value);
    } else if constexpr (std::is_same_v<T, decimal>) {
        append_decimal(out, value);
    } else if constexpr (std::is_same_v<T, floating>) {
        append_floating(out, value);
    } else if constexpr (std::is_same_v<T, bool>) {
        out += value ? "true" : "false";
    } else if constexpr (std::is_enum_v<T>) {
        json_text(out, to_string(value));
    } else if constexpr (std::is_integral_v<T>) {
        out += std::to_string(value);
    } else if constexpr (std::is_same_v<T, std::string_view>) {
        json_text(out, value);
    } else if constexpr (std::is_same_v<T, big_integer>) {
        append_big_integer(out, value);
    } else {
        out += '"';
        append_binary(out, value, Codec::form);
        out += '"';
    }
}

template <class T, class Codec>
void json_value(std::string& out, const T& value, replaceable<Codec>) {
    json_value(out, value, Codec{});
}

template <class T, class Codec, std::uint32_t Attributes, bool Replaceable>
void json_value(std::string& out, const nillable<T>& value, strict_or_nil<Codec, Attributes, Replaceable>) {
    json_value(out, value, or_nil<Codec, Attributes>{});
}

template <class T, class Codec>
void json_value(std::string& out, const T& value, direct<Codec>) {
    json_value(out, value, Codec{});
}

template <class T, class Codec, std::uint32_t Attributes>
void json_value(std::string& out, const nillable<T>& value, or_nil<Codec, Attributes>) {
    if (value) {
        json_value(out, *value, Codec{});
    } else {
        out += "null";
    }
}

template <class T, class Item, std::uint32_t Min, std::uint32_t Max>
void json_value(std::string& out, const std::span<const T>& value, items<Item, Min, Max>) {
    out += '[';
    for (const auto& item : value) {
        if (&item != value.data()) out += ',';
        json_value(out, item, Item{});
    }
    out += ']';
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
    } else if constexpr (!std::is_same_v<typename F::shape, list>) {  // optional or pointer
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
        // In order, and without the limit that compilers have for fold expressions.
        (void)std::initializer_list<int>{(json_field<I>(out, value), 0)...};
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

}  // namespace mexido
