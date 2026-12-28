#include "values/values.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <format>
#include <limits>
#include <utility>
#include <vector>

#include "mexido/json/write.hpp"
#include "schema/grammar.hpp"
#include "values/text.hpp"

namespace mexido::values {
namespace {

using schema::date_form;
using schema::kind;
using schema::simple_type;
using schema::wide;

template <class... Args>
[[noreturn]] void refuse(std::format_string<Args...> text, Args&&... args) {
    throw invalid_value(std::format(text, std::forward<Args>(args)...));
}

constexpr std::string_view digits_only = "0123456789";

bool is_digits(std::string_view text) { return !text.empty() && text.find_first_not_of(digits_only) == text.npos; }

std::string_view without_leading_zeros(std::string_view digits) {
    digits.remove_prefix(std::min(digits.find_first_not_of('0'), digits.size()));
    return digits;
}

std::string_view without_trailing_zeros(std::string_view digits) {
    return digits.substr(0, digits.find_last_not_of('0') + 1);
}

// --- numbers of any size, as decimal digits ----------------------------------

/// Numbers are converted digit by digit, which would take too long for huge ones.
constexpr std::size_t max_digits = 5000;
constexpr std::size_t max_groups = 2373;  // of 7 bits, for that many digits

/// A few bytes of xs:double can stand for a long number. This is more than a double can hold.
constexpr std::int32_t max_zeros = 400;

void check_size(std::string_view digits) {
    if (digits.size() > max_digits) refuse("numbers with more than {} digits are not supported", max_digits);
}

/// EXI 7.1.6. No digits mean zero.
void write_unsigned(bit_writer& w, std::string_view digits) {
    check_size(digits);
    std::vector<std::uint8_t> groups;  // of 7 bits, least significant first
    for (const char c : digits) {
        unsigned carry = static_cast<unsigned>(c - '0');
        for (auto& g : groups) {
            carry += g * 10u;
            g = carry & 0x7f;
            carry >>= 7;
        }
        if (carry != 0) groups.push_back(static_cast<std::uint8_t>(carry));
    }
    if (groups.empty()) groups.push_back(0);
    for (std::size_t i = 0; i < groups.size(); ++i) w.bits(i + 1 < groups.size() ? groups[i] | 0x80u : groups[i], 8);
}

std::string read_unsigned(bit_reader& r) {
    std::vector<std::uint8_t> groups;
    for (bool more = true; more && r.ok();) {
        const auto octet = r.bits(8);
        more = (octet & 0x80) != 0;
        groups.push_back(octet & 0x7f);
        if (groups.size() > max_groups) refuse("numbers with more than {} digits are not supported", max_digits);
    }
    if (!r.ok()) return "0";
    std::string digits;  // least significant first
    for (auto i = groups.size(); i-- > 0;) {
        unsigned carry = groups[i];
        for (char& d : digits) {
            carry += static_cast<unsigned>(d - '0') * 128u;
            d = static_cast<char>('0' + carry % 10);
            carry /= 10;
        }
        for (; carry != 0; carry /= 10) digits += static_cast<char>('0' + carry % 10);
    }
    check_size(digits);
    if (digits.empty()) digits = "0";
    std::ranges::reverse(digits);
    return digits;
}

/// Adds or subtracts one. Not for "0" - 1.
std::string stepped(std::string digits, bool up) {
    for (auto i = digits.size(); i-- > 0;) {
        if (digits[i] != (up ? '9' : '0')) {
            digits[i] = static_cast<char>(digits[i] + (up ? 1 : -1));
            return std::string(without_leading_zeros(digits));
        }
        digits[i] = up ? '0' : '9';
    }
    return "1" + digits;
}

/// xs:decimal, and with nothing behind the point xs:integer. Zero has no digits.
struct number {
    bool negative = false;
    std::string whole{};     // without leading zeros
    std::string fraction{};  // without trailing zeros

    std::string text() const {
        return std::format("{}{}{}{}", negative ? "-" : "", whole.empty() ? "0" : whole, fraction.empty() ? "" : ".",
                           fraction);
    }
    friend std::strong_ordering operator<=>(const number& a, const number& b) {
        if (a.negative != b.negative) return a.negative ? std::strong_ordering::less : std::strong_ordering::greater;
        const auto size = [](const number& n) {
            return std::pair(n.whole.size(), n.whole + "." + n.fraction);  // '.' sorts before digits
        };
        return a.negative ? size(b) <=> size(a) : size(a) <=> size(b);
    }
};

std::optional<number> read_number(std::string_view text) {
    number out{.negative = text.starts_with('-')};
    if (out.negative || text.starts_with('+')) text.remove_prefix(1);
    const auto point = text.find('.');
    const auto whole = text.substr(0, point);
    const auto fraction = point == text.npos ? std::string_view{} : text.substr(point + 1);
    if (whole.empty() && fraction.empty()) return std::nullopt;
    if ((!whole.empty() && !is_digits(whole)) || (!fraction.empty() && !is_digits(fraction))) return std::nullopt;
    out.whole = without_leading_zeros(whole);
    out.fraction = without_trailing_zeros(fraction);
    if (out.whole.empty() && out.fraction.empty()) out.negative = false;
    return out;
}

std::optional<wide> to_wide(const number& n) {
    if (n.whole.size() > 38) return std::nullopt;
    wide value = 0;
    for (const char c : n.whole) value = value * 10 + (c - '0');
    return n.negative ? -value : value;
}

/// Checks the facets.
void check(const simple_type& type, const number& n) {
    if (n.whole.size() + n.fraction.size() > type.total_digits) refuse("more than {} digits", type.total_digits);
    if (n.fraction.size() > type.fraction_digits) refuse("more than {} digits after the point", type.fraction_digits);
    if (type.base == kind::integer) {
        const auto value = to_wide(n);
        const bool too_low = type.lo != schema::lowest && (value ? *value < type.lo : n.negative);
        const bool too_high = type.hi != schema::highest && (value ? *value > type.hi : !n.negative);
        if (!too_low && !too_high) return;
        if (type.hi == schema::highest) refuse("not {} or more", schema::to_string(type.lo));
        if (type.lo == schema::lowest) refuse("not {} or less", schema::to_string(type.hi));
        refuse("not between {} and {}", schema::to_string(type.lo), schema::to_string(type.hi));
    }
    const auto compare = [&](const std::optional<schema::bound>& limit, bool is_lower) {
        if (!limit) return;
        const auto other = read_number(limit->value);
        if (!other) refuse("the limit '{}' in the schema is not a number", limit->value);
        const auto order = is_lower ? n <=> *other : *other <=> n;
        if (order < 0 || (order == 0 && !limit->inclusive)) refuse("not within the limit {}", limit->value);
    };
    compare(type.lower, true);
    compare(type.upper, false);
}

// --- floating point ----------------------------------------------------------

/// mantissa * 10^exponent, as EXI has it (7.1.4).
struct floating {
    std::int64_t mantissa = 0;
    std::int32_t exponent = 0;

    static constexpr std::int32_t special = -16384;  // with mantissa 1 INF, -1 -INF, 0 NaN
    static constexpr std::int32_t limit = 16383;

    double value() const {
        if (exponent == special) {
            return mantissa == 0 ? std::numeric_limits<double>::quiet_NaN()
                                 : static_cast<double>(mantissa) * std::numeric_limits<double>::infinity();
        }
        return std::strtod(std::format("{}e{}", mantissa, exponent).c_str(), nullptr);
    }

    std::string text() const {
        if (exponent == special) return mantissa == 0 ? "NaN" : mantissa > 0 ? "INF" : "-INF";
        if (mantissa == 0) return "0";
        const bool negative = mantissa < 0;
        auto digits = std::to_string(mantissa).substr(negative ? 1 : 0);
        std::int32_t e = exponent;
        for (; digits.ends_with('0'); ++e) digits.pop_back();
        const auto size = static_cast<std::int32_t>(digits.size());
        const auto point = size + e;  // where the point is, counted from the first digit
        std::string out = negative ? "-" : "";
        if (e >= 0 && point <= 18) return out + digits + std::string(static_cast<std::size_t>(e), '0');
        if (e < 0 && point > 0) return out + digits.insert(static_cast<std::size_t>(point), ".");
        if (e < 0 && point > -6) return out + "0." + std::string(static_cast<std::size_t>(-point), '0') + digits;
        if (size > 1) digits.insert(1, ".");
        return out + std::format("{}E{}", digits, point - 1);
    }
};

std::optional<floating> read_floating(std::string_view text) {
    if (text == "INF") return floating{1, floating::special};
    if (text == "-INF") return floating{-1, floating::special};
    if (text == "NaN") return floating{0, floating::special};
    const auto e = text.find_first_of("eE");
    const auto n = read_number(text.substr(0, e));
    if (!n) return std::nullopt;
    std::int64_t exponent = 0;
    if (e != text.npos) {
        auto rest = text.substr(e + 1);
        const bool negative = rest.starts_with('-');
        if (negative || rest.starts_with('+')) rest.remove_prefix(1);
        if (!is_digits(rest)) return std::nullopt;
        rest = without_leading_zeros(rest);
        exponent = rest.size() > 9 ? 1'000'000'000 : 0;
        if (rest.size() <= 9) std::from_chars(rest.data(), rest.data() + rest.size(), exponent);
        if (negative) exponent = -exponent;
    }
    auto digits = n->whole + n->fraction;
    exponent -= static_cast<std::int64_t>(n->fraction.size());
    digits = without_leading_zeros(digits);
    if (digits.empty()) return floating{};
    const auto size = digits.size();
    digits = without_trailing_zeros(digits);
    exponent += static_cast<std::int64_t>(size - digits.size());
    if (n->negative) digits.insert(0, "-");
    floating out;
    if (std::from_chars(digits.data(), digits.data() + digits.size(), out.mantissa).ec != std::errc{}) {
        // Has more digits than EXI can hold, and than a double has.
        const auto value = std::strtod(std::string(text).c_str(), nullptr);
        if (!std::isfinite(value)) refuse("out of range");
        return read_floating(std::format("{:.16e}", value));
    }
    if (exponent < -floating::limit || exponent > floating::limit) refuse("out of range");
    out.exponent = static_cast<std::int32_t>(exponent);
    return out;
}

void check(const simple_type& type, const floating& f) {
    const auto compare = [&](const std::optional<schema::bound>& limit, bool is_lower) {
        if (!limit) return;
        const auto other = read_floating(limit->value);
        if (!other) refuse("the limit '{}' in the schema is not a number", limit->value);
        const double a = is_lower ? f.value() : other->value(), b = is_lower ? other->value() : f.value();
        if (!(a > b || (limit->inclusive && a == b))) refuse("not within the limit {}", limit->value);
    };
    compare(type.lower, true);
    compare(type.upper, false);
}

// --- dates and times ---------------------------------------------------------

/// The parts that a type does not have stay zero.
struct moment {
    std::int64_t year = 0;
    std::uint32_t month = 0;
    std::uint32_t day = 0;
    std::uint32_t hour = 0;
    std::uint32_t minute = 0;
    std::uint32_t second = 0;
    std::string fraction{};             // digits after the point, without trailing zeros
    std::optional<std::int32_t> zone{};  // minutes east of UTC
};

struct date_parts {
    bool year, month, day, time;
};

constexpr date_parts parts_of(date_form form) {
    switch (form) {
        case date_form::date_time: return {true, true, true, true};
        case date_form::date: return {true, true, true, false};
        case date_form::time: return {false, false, false, true};
        case date_form::year: return {true, false, false, false};
        case date_form::year_month: return {true, true, false, false};
        case date_form::month: return {false, true, false, false};
        case date_form::month_day: return {false, true, true, false};
        case date_form::day: return {false, false, true, false};
    }
    std::unreachable();
}

constexpr std::int64_t max_year = 999'999'999;

bool is_valid(const moment& m, const date_parts& has) {
    constexpr std::array<std::uint32_t, 13> days{31, 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m.year > max_year || m.year < -max_year) return false;
    if (has.month ? m.month < 1 || m.month > 12 : m.month != 0) return false;
    if (has.day ? m.day < 1 || m.day > days[m.month] : m.day != 0) return false;
    if (has.year && m.month == 2 && m.day == 29) {
        const auto y = m.year < 0 ? m.year + 1 : m.year;  // XML Schema 1.0 has no year 0
        if (y % 4 != 0 || (y % 100 == 0 && y % 400 != 0)) return false;
    }
    const bool midnight = m.hour == 24 && m.minute == 0 && m.second == 0 && m.fraction.empty();
    if ((m.hour > 23 && !midnight) || m.minute > 59 || m.second > 60) return false;
    return !m.zone || std::abs(*m.zone) <= 14 * 60;
}

std::optional<moment> read_moment(std::string_view text, date_form form) {
    const auto has = parts_of(form);
    moment out;
    const auto skip = [&](std::string_view expected) {
        if (!text.starts_with(expected)) return false;
        text.remove_prefix(expected.size());
        return true;
    };
    const auto two = [&](std::uint32_t& value) {
        if (text.size() < 2 || !is_digits(text.substr(0, 2))) return false;
        value = static_cast<std::uint32_t>((text[0] - '0') * 10 + (text[1] - '0'));
        text.remove_prefix(2);
        return true;
    };
    if (has.year) {
        const bool negative = skip("-");
        const auto size = std::min(text.find_first_not_of(digits_only), text.size());
        if (size < 4 || size > 9) return std::nullopt;
        std::from_chars(text.data(), text.data() + size, out.year);
        if (negative) out.year = -out.year;
        text.remove_prefix(size);
        if (has.month && !skip("-")) return std::nullopt;
    } else if (has.month || has.day) {
        if (!skip("--")) return std::nullopt;
    }
    if (has.month && !two(out.month)) return std::nullopt;
    if (has.day && (!skip("-") || !two(out.day))) return std::nullopt;
    if (has.time) {
        if (has.day && !skip("T")) return std::nullopt;
        if (!two(out.hour) || !skip(":") || !two(out.minute) || !skip(":") || !two(out.second)) return std::nullopt;
        if (skip(".")) {
            const auto size = std::min(text.find_first_not_of(digits_only), text.size());
            if (size == 0) return std::nullopt;
            out.fraction = without_trailing_zeros(text.substr(0, size));
            text.remove_prefix(size);
        }
    }
    if (skip("Z")) {
        out.zone = 0;
    } else if (text.starts_with('+') || text.starts_with('-')) {
        const int sign = text[0] == '-' ? -1 : 1;
        text.remove_prefix(1);
        std::uint32_t hours = 0, minutes = 0;
        if (!two(hours) || !skip(":") || !two(minutes) || minutes > 59) return std::nullopt;
        out.zone = sign * static_cast<std::int32_t>(hours * 60 + minutes);
    }
    if (!text.empty() || !is_valid(out, has)) return std::nullopt;
    return out;
}

std::string to_text(const moment& m, date_form form) {
    const auto has = parts_of(form);
    std::string out;
    if (has.year) out = std::format("{}{:04}", m.year < 0 ? "-" : "", std::abs(m.year));
    if (has.month) out += std::format("{}{:02}", has.year ? "-" : "--", m.month);
    if (has.day) out += std::format("{}{:02}", has.month ? "-" : "---", m.day);
    if (has.time) {
        out += std::format("{}{:02}:{:02}:{:02}", has.day ? "T" : "", m.hour, m.minute, m.second);
        if (!m.fraction.empty()) out += "." + m.fraction;
    }
    if (m.zone && *m.zone == 0) return out + "Z";
    if (m.zone) out += std::format("{}{:02}:{:02}", *m.zone < 0 ? '-' : '+', std::abs(*m.zone) / 60, std::abs(*m.zone) % 60);
    return out;
}

void write_integer(bit_writer& w, std::int64_t value) {
    using limits = std::numeric_limits<std::int64_t>;
    detail::encode_value(w, value, integer<limits::min(), limits::max()>{});
}

std::int64_t read_integer(bit_reader& r) {
    const bool negative = r.bits(1) != 0;
    const auto magnitude = r.uinteger();
    if (magnitude > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) r.fail(errc::value_out_of_range);
    if (!r.ok()) return 0;
    const auto value = static_cast<std::int64_t>(magnitude);
    return negative ? -value - 1 : value;
}

// EXI 7.1.8. Fractions have their digits in reverse order, which keeps the leading zeros.
void write(bit_writer& w, moment m, date_form form) {
    const auto has = parts_of(form);
    if (has.year) write_integer(w, m.year - 2000);
    if (has.month || has.day) w.bits(m.month * 32 + m.day, 9);
    if (has.time) {
        w.bits((m.hour * 64 + m.minute) * 64 + m.second, 17);
        w.bits(!m.fraction.empty(), 1);
        std::ranges::reverse(m.fraction);
        if (!m.fraction.empty()) write_unsigned(w, m.fraction);
    }
    w.bits(m.zone.has_value(), 1);
    if (m.zone) w.bits(static_cast<std::uint32_t>(*m.zone / 60 * 64 + *m.zone % 60 + 14 * 64), 11);
}

moment read_moment(bit_reader& r, date_form form) {
    const auto has = parts_of(form);
    moment out;
    if (has.year) {
        const auto offset = read_integer(r);
        if (offset > max_year || offset < -max_year - 2000) r.fail(errc::value_out_of_range);
        if (r.ok()) out.year = offset + 2000;
    }
    if (has.month || has.day) {
        const auto value = r.bits(9);
        out.month = value / 32;
        out.day = value % 32;
    }
    if (has.time) {
        const auto value = r.bits(17);
        out.hour = value / 4096;
        out.minute = value / 64 % 64;
        out.second = value % 64;
        if (r.bits(1) != 0) {
            out.fraction = read_unsigned(r);
            std::ranges::reverse(out.fraction);
            out.fraction = without_trailing_zeros(out.fraction);
        }
    }
    if (r.bits(1) != 0) {
        const auto value = static_cast<std::int32_t>(r.bits(11)) - 14 * 64;
        if (std::abs(value) % 64 > 59) r.fail(errc::value_out_of_range);
        out.zone = value / 64 * 60 + value % 64;
    }
    if (r.ok() && !is_valid(out, has)) r.fail(errc::value_out_of_range);
    return out;
}

// --- binary data -------------------------------------------------------------

std::optional<std::vector<std::uint8_t>> read_binary(std::string_view text, bool hex) {
    constexpr std::string_view base64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string digits;
    for (const char c : trimmed(text)) {  // XSD allows white space inside base64
        if (hex || !white_space.contains(c)) digits += c;
    }
    if (digits.size() % (hex ? 2 : 4) != 0) return std::nullopt;
    for (int i = 0; !hex && i < 2 && digits.ends_with('='); ++i) digits.pop_back();
    std::vector<std::uint8_t> out;
    std::uint32_t pending = 0;
    unsigned count = 0;
    for (const char c : digits) {
        const auto at = hex ? std::string_view("0123456789abcdef").find(c >= 'A' && c <= 'F' ? static_cast<char>(c | 0x20) : c)
                            : base64.find(c);
        if (at == base64.npos) return std::nullopt;
        pending = pending << (hex ? 4 : 6) | static_cast<std::uint32_t>(at);
        count += hex ? 4 : 6;
        if (count < 8) continue;
        count -= 8;
        out.push_back(static_cast<std::uint8_t>(pending >> count));
        pending &= (1u << count) - 1;
    }
    if (pending != 0) return std::nullopt;
    return out;
}

std::string binary_text(const std::vector<std::uint8_t>& data, kind base) {
    std::string out;
    detail::append_binary(out, data, base == kind::hex ? text::hex : text::base64);
    return out;
}

// --- everything --------------------------------------------------------------

std::size_t character_count(std::string_view text) {
    return static_cast<std::size_t>(
        std::ranges::count_if(text, [](char c) { return (static_cast<unsigned char>(c) & 0xc0) != 0x80; }));
}

std::size_t word_count(std::string_view text) {
    std::size_t count = 0;
    while (!next_word(text).empty()) ++count;
    return count;
}

std::string_view description(const simple_type& type) {
    switch (type.base) {
        case kind::boolean: return "a boolean";
        case kind::integer: return "a whole number";
        case kind::decimal:
        case kind::floating: return "a number";
        case kind::hex: return "hex";
        case kind::base64: return "base64";
        case kind::any_of: return "allowed by any type of the union";
        case kind::date_time: {
            constexpr std::string_view names[]{"a date and time", "a date", "a time", "a year",
                                               "a year and month", "a month", "a month and day", "a day"};
            return names[static_cast<std::size_t>(type.form)];
        }
        default: return "valid";
    }
}

[[noreturn]] void refuse_text(const simple_type& type, std::string_view text) {
    refuse("'{}' is not {}", shortened(text), description(type));
}

/// Two bits tell "false", "0", "true" and "1" apart when the type has a pattern (EXI 7.1.2).
constexpr std::array<std::string_view, 4> booleans{"false", "0", "true", "1"};

/// normalized() without the enumeration values. Throws.
std::string checked(const simple_type& type, std::string_view text) {
    const auto word = trimmed(text);
    const auto check_length = [&](std::size_t length) {
        if (length >= type.min_length && length <= type.max_length) return;
        refuse("of length {}, which is not between {} and {}", length, type.min_length,
               type.max_length == unbounded ? "unbounded" : std::to_string(type.max_length));
    };
    switch (type.base) {
        case kind::string:
            if (type.qualified) {
                const auto colon = word.find(':');
                const bool has_prefix = colon != word.npos;
                if ((has_prefix && !is_xml_name(word.substr(0, colon))) ||
                    !is_xml_name(has_prefix ? word.substr(colon + 1) : word)) {
                    refuse("'{}' is not a name", shortened(text));
                }
                return std::string(word);
            }
            [[fallthrough]];
        case kind::uri: check_length(character_count(text)); return std::string(text);
        case kind::boolean: {
            const auto at = std::ranges::find(booleans, word) - booleans.begin();
            if (at == 4) refuse_text(type, text);
            return at < 2 ? "false" : "true";
        }
        case kind::integer:
        case kind::decimal: {
            const auto n = read_number(word);
            if (!n || (type.base == kind::integer && word.contains('.'))) refuse_text(type, text);
            check(type, *n);
            return n->text();
        }
        case kind::floating: {
            const auto f = read_floating(word);
            if (!f) refuse_text(type, text);
            check(type, *f);
            return f->text();
        }
        case kind::date_time: {
            const auto m = read_moment(word, type.form);
            if (!m) refuse_text(type, text);
            return to_text(*m, type.form);
        }
        case kind::hex:
        case kind::base64: {
            const auto data = read_binary(text, type.base == kind::hex);
            if (!data) refuse_text(type, text);
            check_length(data->size());
            return binary_text(*data, type.base);
        }
        case kind::list: {
            std::string out;
            for (auto rest = text;;) {
                const auto item = next_word(rest);
                if (item.empty()) break;
                const auto value = normalized(*type.members[0], item);
                if (!value) refuse("'{}' is not a valid item of the list", shortened(item));
                if (!out.empty()) out += ' ';
                out += *value;
            }
            check_length(word_count(out));
            return out;
        }
        case kind::any_of:
            if (type.members.empty()) return std::string(text);  // see without_limits()
            for (const auto& member : type.members) {
                if (auto value = normalized(*member, text)) return *std::move(value);
            }
            refuse_text(type, text);
    }
    std::unreachable();
}

/// The place of a value in the enumeration.
std::size_t value_index(const simple_type& type, std::string_view text) {
    if (const auto same = std::ranges::find(type.values, text); same != type.values.end()) {
        return static_cast<std::size_t>(same - type.values.begin());
    }
    const auto wanted = type.base == kind::string || type.base == kind::uri ? std::string(trimmed(text))
                                                                            : checked(type, text);
    for (std::size_t i = 0; i < type.values.size(); ++i) {
        if (type.values[i] == wanted) return i;
        if (type.base != kind::string && type.base != kind::uri && checked(type, type.values[i]) == wanted) return i;
    }
    refuse("'{}' is not one of the enumeration values", shortened(text));
}

/// EXI table 7-2: the characters of values that are written as they were.
std::vector<std::uint32_t> expected_characters(const simple_type& type) {
    std::string_view all;
    switch (type.base) {
        case kind::string:
        case kind::uri:
        case kind::any_of: return {};
        case kind::list: return expected_characters(*type.members[0]);
        case kind::boolean: all = "01aeflrstu"; break;
        case kind::integer: all = "+-0123456789"; break;
        case kind::decimal: all = "+-.0123456789"; break;
        case kind::floating: all = "+-.0123456789EFINae"; break;
        case kind::date_time: all = "+-.0123456789:TZ"; break;
        case kind::hex: all = "0123456789ABCDEFabcdef"; break;
        case kind::base64: all = "+/0123456789=ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"; break;
    }
    std::vector<std::uint32_t> out{'\t', '\n', '\r', ' '};
    for (const char c : all) out.push_back(static_cast<std::uint32_t>(c));
    return out;
}

/// Throws if the type does not allow the text. Does not change it.
void check_text(const simple_type& type, std::string_view text) {
    if (type.is_enumeration()) {
        value_index(type, text);
        return;
    }
    checked(type, text);
    if (!type.values.empty() && !normalized(type, text)) {
        refuse("'{}' is not one of the enumeration values", shortened(text));
    }
}

/// Reads a value that is not a number in an enumeration, without checking the facets.
std::string read_plain(bit_reader& r, const simple_type& type, strings& table, const representations& how) {
    switch (type.base) {
        case kind::string:
        case kind::uri:
        case kind::any_of: return table.read(r, type.characters);
        case kind::boolean: return std::string(type.has_pattern ? booleans[r.bits(2)] : r.bits(1) != 0 ? "true" : "false");
        case kind::integer: {
            if (const auto width = schema::offset_bits(type)) return schema::to_string(type.lo + r.bits(*width));
            const bool negative = type.lo < 0 && r.bits(1) != 0;
            const auto digits = read_unsigned(r);
            return negative ? "-" + stepped(digits, true) : digits;
        }
        case kind::decimal: {
            const bool negative = r.bits(1) != 0;
            auto out = (negative ? "-" : "") + read_unsigned(r);
            auto fraction = read_unsigned(r);
            std::ranges::reverse(fraction);
            return out + "." + fraction;
        }
        case kind::floating: {
            const auto mantissa = read_integer(r), exponent = read_integer(r);
            if (exponent < floating::special || exponent > floating::limit) r.fail(errc::value_out_of_range);
            if (!r.ok()) return "0";
            floating out{mantissa, static_cast<std::int32_t>(exponent)};
            if (out.exponent == floating::special && mantissa != 1 && mantissa != -1) out.mantissa = 0;
            return out.text();
        }
        case kind::date_time: return to_text(read_moment(r, type.form), type.form);
        case kind::hex:
        case kind::base64: {
            const auto length = r.uinteger();
            if (length > r.remaining() / 8) r.fail(errc::truncated);
            std::vector<std::uint8_t> data;
            for (std::uint64_t i = 0; r.ok() && i < length; ++i) data.push_back(static_cast<std::uint8_t>(r.bits(8)));
            return binary_text(data, type.base);
        }
        case kind::list: {
            std::string out;
            const auto count = r.uinteger();
            // The only value of an enumeration takes no bits, so this is just a sane limit.
            if (count > r.remaining() + 0x10000) r.fail(errc::truncated);
            for (std::uint64_t i = 0; r.ok() && i < count; ++i) {
                const auto item = values::read(r, *type.members[0], table, how);
                if (r.ok() && (item.empty() || item.find_first_of(white_space) != item.npos)) {
                    refuse("a list item is empty or has white space in it");
                }
                if (i > 0) out += ' ';
                out += item;
            }
            return out;
        }
    }
    std::unreachable();
}

/// The same for writing.
void write_plain(bit_writer& w, const simple_type& type, std::string_view text, strings& table, const representations& how) {
    const auto word = trimmed(text);
    switch (type.base) {
        case kind::string:
        case kind::uri:
        case kind::any_of: return table.write(w, type.qualified ? word : text, type.characters);
        case kind::boolean: {
            const auto at = static_cast<std::uint32_t>(std::ranges::find(booleans, word) - booleans.begin());
            return type.has_pattern ? w.bits(at, 2) : w.bits(at / 2, 1);
        }
        case kind::integer: {
            const auto n = read_number(word).value();
            if (const auto width = schema::offset_bits(type)) {
                return w.bits(static_cast<std::uint32_t>(to_wide(n).value() - type.lo), *width);
            }
            // The magnitude of negative numbers is one less (EXI 7.1.5).
            if (type.lo < 0) w.bits(n.negative, 1);
            return write_unsigned(w, n.negative ? stepped(n.whole, false) : n.whole);
        }
        case kind::decimal: {
            auto n = read_number(word).value();
            w.bits(n.negative, 1);
            write_unsigned(w, n.whole);
            std::ranges::reverse(n.fraction);
            return write_unsigned(w, n.fraction);
        }
        case kind::floating: {
            const auto f = read_floating(word).value();
            write_integer(w, f.mantissa);
            return write_integer(w, f.exponent);
        }
        case kind::date_time: return write(w, read_moment(word, type.form).value(), type.form);
        case kind::hex:
        case kind::base64: {
            const auto data = read_binary(text, type.base == kind::hex).value();
            return detail::encode_value(w, data, binary<text::hex, 0, unbounded>{});
        }
        case kind::list: {
            w.uinteger(word_count(text));
            while (w.ok()) {
                const auto item = next_word(text);
                if (item.empty()) return;
                values::write(w, *type.members[0], item, table, how);
            }
            return;
        }
    }
}

/// What a value of `from` is as text of another type. Only numbers with an exponent look different.
std::string text_for(const simple_type& to, const simple_type& from, const std::string& text) {
    const bool is_whole = to.base == kind::integer, has_exponent = from.base == kind::floating;
    if (from.base == kind::boolean && (is_whole || to.base == kind::decimal || to.base == kind::floating)) {
        return text == "true" ? "1" : "0";
    }
    if (!has_exponent || (!is_whole && to.base != kind::decimal)) return text;
    const auto f = read_floating(text);
    if (!f || f->exponent == floating::special) refuse("'{}' is not {}", text, description(to));
    if (std::abs(f->exponent) > max_zeros) refuse("numbers with an exponent beyond {} are not supported", max_zeros);
    const bool negative = f->mantissa < 0;
    auto digits = std::to_string(f->mantissa).substr(negative ? 1 : 0);
    if (f->exponent >= 0) {
        digits += std::string(static_cast<std::size_t>(f->exponent), '0');
    } else {
        const auto places = static_cast<std::size_t>(-f->exponent);
        if (digits.size() <= places) digits.insert(0, std::string(places + 1 - digits.size(), '0'));
        digits.insert(digits.size() - places, ".");
    }
    const auto n = read_number(digits).value();
    return (negative && !(n.whole.empty() && n.fraction.empty()) ? "-" : "") + n.text();
}

/// The value of `type` that was written as `text` of another type.
std::string from_other(const simple_type& type, const simple_type& other, const std::string& text) {
    const auto own = text_for(type, other, text);
    check_text(type, own);
    return checked(type, own);
}

/// The text of a value, already checked, as one of the other type. Refuses what would come back as
/// something else.
std::string to_other(const simple_type& type, const simple_type& other, const std::string& value) {
    try {
        const auto out = checked(other, text_for(other, type, value));
        if (from_other(type, other, out) == value) return out;
    } catch (const invalid_value&) {
    }
    refuse("'{}' cannot be written as {}, which the datatype representation map asks for", shortened(value), description(other));
}

/// The text to write for a value that is represented as one of the other type.
std::string represented(const simple_type& type, const simple_type& other, std::string_view text, const representations& how) {
    std::string value;
    try {
        check_text(type, text);
        value = checked(type, text);
    } catch (const invalid_value&) {
        if (!how.any_value()) throw;
        return checked(other, text);
    }
    return to_other(type, other, value);
}

}  // namespace

bool needs_prefixes(const simple_type& type) {
    return type.qualified || std::ranges::any_of(type.members, [](const auto& m) { return needs_prefixes(*m); });
}

std::optional<std::string> normalized(const simple_type& type, std::string_view text) try {
    if (type.values.empty() || type.qualified) return checked(type, text);
    if (type.is_enumeration()) return type.values[value_index(type, text)];
    const auto value = checked(type, text);  // a list or union
    for (const auto& allowed : type.values) {
        if (checked(type, allowed) == value) return value;
    }
    return std::nullopt;
} catch (const invalid_value&) {
    return std::nullopt;
}

simple_type without_limits(const simple_type& type) {
    if (type.is_enumeration()) return type;
    auto out = type;
    out.lower.reset();
    out.upper.reset();
    out.total_digits = out.fraction_digits = out.max_length = unbounded;
    out.min_length = 0;
    out.values.clear();
    out.qualified = false;  // a string, too
    if (type.base == kind::integer && !schema::offset_bits(type)) {
        out.lo = type.lo < 0 ? schema::lowest : 0;  // whether there is a sign does make a difference
        out.hi = schema::highest;
    }
    if (type.base == kind::any_of) out.members.clear();  // written as a string, whatever it is
    for (auto& member : out.members) member = std::make_shared<const simple_type>(without_limits(*member));
    return out;
}

bool can_write(const simple_type& type, std::string_view text, const representations& how) try {
    const auto fits = [](const simple_type& as, std::string_view value) {
        if (as.base == kind::date_time) {
            const auto m = read_moment(trimmed(value), as.form);
            return m && m->fraction.size() <= max_digits;
        }
        if (as.base == kind::floating) {  // EXI 7.1.4
            const auto word = trimmed(value);
            const auto n = read_number(word.substr(0, word.find_first_of("eE")));
            if (!n) return true;  // INF
            const auto digits = n->whole + n->fraction;
            std::int64_t mantissa = 0;
            const auto number = (n->negative ? "-" : "") + std::string(without_trailing_zeros(without_leading_zeros(digits)));
            return n->whole.empty() && n->fraction.empty() ? true
                   : std::from_chars(number.data(), number.data() + number.size(), mantissa).ec == std::errc{};
        }
        if (as.base != kind::integer && as.base != kind::decimal) return true;
        const auto n = read_number(trimmed(value));
        return n && n->whole.size() <= max_digits && n->fraction.size() <= max_digits;
    };
    const auto other = how.instead_of(type);
    if (other && !same_values(type, *other)) {
        if (other->base != kind::string) return fits(*other, represented(type, *other, text, how));
        if (!how.any_value()) check_text(type, text);
        return true;
    }
    if (other && how.any_value()) return checked(*other, text), fits(*other, text);
    check_text(type, text);
    if (type.is_enumeration()) return true;
    if (type.base == kind::list) {
        for (auto item = next_word(text); !item.empty(); item = next_word(text)) {
            if (!can_write(*type.members[0], item, how)) return false;
        }
    }
    return fits(type, text);
} catch (const invalid_value&) {
    return false;
}

void write(bit_writer& w, const simple_type& type, std::string_view text, strings& table, const representations& how,
           bool any_text) {
    if (table.lexical()) {
        if (!any_text) check_text(type, text);
        const auto other = how.instead_of(type);
        return table.write(w, text, expected_characters(other ? *other : type));
    }
    const auto other = how.instead_of(type);
    if (type.is_enumeration() && !other) {
        return w.bits(static_cast<std::uint32_t>(value_index(type, text)), schema::code_width(type.values.size()));
    }
    if (other && !same_values(type, *other) && other->base != kind::string) {
        return write_plain(w, *other, represented(type, *other, text, how), table, {});
    }
    if (other && how.any_value()) {
        checked(*other, text);
    } else {
        check_text(type, text);
    }
    if (!other || same_values(type, *other)) return write_plain(w, type, text, table, how);
    table.write(w, trimmed(text));
}

std::string read(bit_reader& r, const simple_type& type, strings& table, const representations& how, bool any_text) {
    const auto other = how.instead_of(type);
    const auto text_as_is = [&](std::string text) {
        if (!r.ok()) return std::string();
        if (!is_xml_text(text)) refuse("a string contains a character that XML does not allow");
        if (other && how.any_value() && !table.lexical()) {
            checked(*other, text);
        } else if (!any_text || !table.lexical()) {
            check_text(type, text);
        }
        return text;
    };
    if (table.lexical()) return text_as_is(table.read(r, expected_characters(other ? *other : type)));
    if (type.is_enumeration() && !other) {
        const auto index = r.bits(schema::code_width(type.values.size()));
        if (index >= type.values.size()) r.fail(errc::value_out_of_range);
        return r.ok() ? type.values[index] : "";
    }
    if (other && !same_values(type, *other)) {
        if (other->base == kind::string) return std::string(trimmed(text_as_is(table.read(r))));  // like the writer
        const auto text = read_plain(r, *other, table, {});
        if (!r.ok()) return "";
        auto value = checked(*other, text);
        try {
            auto own = from_other(type, *other, value);
            to_other(type, *other, own);  // like the writer: "00" is not a way to write 0 as xs:hexBinary
            value = std::move(own);
        } catch (const invalid_value&) {
            if (!how.any_value()) throw;
        }
        if (!table.may_expand(value.size())) r.fail(errc::output_full);
        return value;
    }
    const auto text = text_as_is(read_plain(r, type, table, how));
    const bool as_is = !r.ok() || type.base == kind::boolean || type.base == kind::any_of || type.base == kind::list;
    return as_is ? text : checked(other ? *other : type, text);
}

}  // namespace mexido::values
