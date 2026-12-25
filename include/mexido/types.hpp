#pragma once

// The types that generated message structs are made of.

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string_view>

namespace mexido {

inline constexpr std::uint32_t unbounded = 0xffffffff;

using bytes = std::span<const std::uint8_t>;

/// xs:integer has no size limit; X.509 serial numbers use up to 20 bytes. The magnitude is
/// big-endian, as in DER. Decoded values have no leading zeros, and zero is empty.
struct big_integer {
    bytes magnitude{};
    bool negative{};
};

/// How often a type may contain itself in a message that is decoded, because each level takes stack.
inline constexpr unsigned max_nesting = 16;

/// xs:decimal: whole + fraction / 10^fraction_digits, so 1.05 is {.whole = 1, .fraction = 5,
/// .fraction_digits = 2}. Up to 19 digits after the point.
struct decimal {
    bool negative{};
    std::uint64_t whole{};
    std::uint64_t fraction{};
    std::uint8_t fraction_digits{};

    constexpr double to_double() const {
        double divisor = 1;
        for (int i = 0; i < fraction_digits; ++i) divisor *= 10;
        const double value = static_cast<double>(whole) + static_cast<double>(fraction) / divisor;
        return negative ? -value : value;
    }
};

/// xs:float and xs:double: mantissa * 10^exponent, which is what EXI transmits. Keeping it that
/// way needs no floating point support, and no conversion that loses digits.
struct floating {
    std::int64_t mantissa{};
    std::int16_t exponent{};

    static constexpr std::int16_t special = -16384;
    static constexpr floating infinity() { return {1, special}; }
    static constexpr floating negative_infinity() { return {-1, special}; }
    static constexpr floating nan() { return {0, special}; }

    /// Close, but not always the nearest double.
    constexpr double to_double() const {
        if (exponent == special) {
            constexpr double inf = std::numeric_limits<double>::infinity();
            return mantissa == 1 ? inf : mantissa == -1 ? -inf : std::numeric_limits<double>::quiet_NaN();
        }
        double scale = 1;
        for (int i = exponent < 0 ? -exponent : exponent; i > 0 && scale < 1e308; --i) scale *= 10;
        const auto m = static_cast<double>(mantissa);
        return exponent < 0 ? m / scale : m * scale;
    }
};

/// The date and time types of XML Schema. A type uses only its own parts: xs:gYear just the year
/// and the zone, for example.
struct date_time {
    std::int32_t year{};
    std::uint8_t month{};
    std::uint8_t day{};
    std::uint8_t hour{};
    std::uint8_t minute{};
    std::uint8_t second{};
    std::uint32_t nanosecond{};
    std::optional<std::int16_t> zone{};  // minutes east of UTC; without: unknown
};

/// The value of an element that may have xsi:nil="true", which is a nillable without value.
template <class T>
struct nillable : std::optional<T> {
    using std::optional<T>::optional;
};

}  // namespace mexido
