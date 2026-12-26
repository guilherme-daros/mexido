#pragma once

// The EXI engine: bit-packed, schema-informed, non-strict, no value string table.
// These are the options ISO 15118 prescribes. Every EXI rule is implemented once, here, except for
// those of compression, which are in compressed.hpp.

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "mexido/engine/arena.hpp"
#include "mexido/engine/bit_stream.hpp"
#include "mexido/engine/error.hpp"
#include "mexido/engine/grammar.hpp"

namespace mexido {

namespace detail {

inline constexpr std::uint8_t header = 0x80;  // "10", no options, final version 1

// Simple content allows one declared event, so its first code is 1 bit wide: 0 for the
// declared event, 1 for the undeclared ones. Those are EE, AT(xsi:type), AT(xsi:nil), AT(*),
// AT(*) untyped, SE(*) and CH untyped (EXI 8.5.4.4.1), hence a second code of 3 bits.
inline constexpr unsigned undeclared_bits = 3;
inline constexpr std::uint32_t undeclared_end = 0;

/// Only these types have an empty text form.
template <class Codec>
inline constexpr bool may_be_empty = false;
template <std::uint32_t Max>
inline constexpr bool may_be_empty<string<0, Max>> = true;
template <text Text, std::uint32_t Max>
inline constexpr bool may_be_empty<binary<Text, 0, Max>> = true;
template <std::uint32_t Max, characters Allowed>
inline constexpr bool may_be_empty<restricted_string<0, Max, Allowed>> = true;
template <class Item, std::uint32_t Max>
inline constexpr bool may_be_empty<items<Item, 0, Max>> = true;

template <class Codec>
inline constexpr bool is_structure = std::is_same_v<Codec, structure> || std::is_same_v<Codec, nested>;

constexpr bool is_character(std::uint32_t c) {
    return c <= 0x10ffff && !(c >= 0xd800 && c <= 0xdfff);
}

/// Reads one character and advances `text`. Returns false on malformed UTF-8.
constexpr bool next_character(std::string_view& text, std::uint32_t& out) {
    const auto lead = static_cast<std::uint8_t>(text[0]);
    const unsigned size = lead < 0x80 ? 1 : lead >= 0xf0 ? 4 : lead >= 0xe0 ? 3 : 2;
    if ((lead >= 0x80 && lead < 0xc2) || lead > 0xf4 || size > text.size()) return false;
    std::uint32_t c = size == 1 ? lead : lead & (0x7fu >> size);
    for (unsigned i = 1; i < size; ++i) {
        const auto next = static_cast<std::uint8_t>(text[i]);
        if ((next & 0xc0) != 0x80) return false;
        c = (c << 6) | (next & 0x3f);
    }
    constexpr std::uint32_t smallest[]{0, 0, 0x80, 0x800, 0x10000};
    if (c < smallest[size] || !is_character(c)) return false;
    text.remove_prefix(size);
    out = c;
    return true;
}

// What follows avoids doing per type what can be done once: on a small device, code size is
// mostly the number of functions that the compiler makes out of these templates.

/// The part of a grammar that is looked up at run time.
template <class State>
struct event_table {
    const State* states;
    const std::int16_t* symbols;
};
template <class G>
inline constexpr event_table<typename decltype(G::states)::value_type> events{G::states.data(), G::symbols.data()};

/// The parts of a date_time, as bits.
enum : unsigned { has_year = 1, has_month = 2, has_day = 4, has_time = 8 };
constexpr unsigned parts_of(date_form form) {
    constexpr unsigned parts[]{has_year | has_month | has_day | has_time, has_year | has_month | has_day, has_time,
                               has_year, has_year | has_month, has_month, has_month | has_day, has_day};
    return parts[static_cast<std::size_t>(form)];
}

constexpr bool is_valid(const date_time& t, unsigned parts) {
    if ((parts & has_month) && (t.month < 1 || t.month > 12)) return false;
    if ((parts & has_day) && (t.day < 1 || t.day > 31)) return false;
    if ((parts & has_time) && (t.hour > 24 || t.minute > 59 || t.second > 60 || t.nanosecond > 999'999'999)) return false;
    return !t.zone || (*t.zone >= -14 * 60 && *t.zone <= 14 * 60);
}

/// The state that a structure starts in.
template <class T, bool Nillable = false>
constexpr std::uint16_t first_state() {
    using G = grammar<T>;
    if constexpr (requires { G::first; }) return Nillable ? G::first_if_nillable : G::first;
    return 0;
}

/// The codes of xsi:nil="true", and of the end of the element.
struct nil_event {
    std::uint16_t code;      // of what is not declared
    std::uint16_t end_code;  // comes after the attributes that may occur
    std::uint8_t bits;
    std::uint8_t second_code;
    std::uint8_t second_bits;
    std::uint8_t end_bits;
};
template <class T, class Codec, std::uint32_t Attributes>
constexpr nil_event nil_event_of(or_nil<Codec, Attributes>) {
    std::uint16_t count = 1;
    std::uint8_t bits = 1;
    bool can_end = false;
    if constexpr (is_structure<Codec>) {
        using G = grammar<T>;
        count = G::states[0].count;
        bits = G::states[0].bits;
        for (std::size_t i = 0; i < count; ++i) can_end = can_end || G::symbols[i] == end_element;
    }
    // EE unless declared, AT(xsi:type), AT(xsi:nil): see undeclared_bits.
    return {count, static_cast<std::uint16_t>(Attributes), bits, static_cast<std::uint8_t>(can_end ? 1 : 2),
            undeclared_bits, static_cast<std::uint8_t>(std::bit_width(Attributes + 1))};
}
template <class T, class Codec, std::uint32_t Attributes, bool Replaceable>
constexpr nil_event nil_event_of(strict_or_nil<Codec, Attributes, Replaceable>) {
    std::uint16_t count = 1;
    std::uint8_t bits = 1;
    if constexpr (is_structure<Codec>) {
        constexpr auto first = grammar<T>::states[first_state<T, true>()];
        count = first.count;
        bits = first.bits;
    }
    return {count, static_cast<std::uint16_t>(Attributes), bits, Replaceable, Replaceable,
            static_cast<std::uint8_t>(std::bit_width(Attributes))};
}

/// Only lists need this at run time. For other fields `next(1)` is a constant.
template <class G, std::size_t I>
inline constexpr occurs occurrences = G::occurrences[I];

// ============================================================================
// Encoding
// ============================================================================

template <class T, bool Nillable = false, class W>
constexpr void encode_struct(W& w, const T& value);

template <class T>
constexpr void encode_value(bit_writer& w, const T& value, structure) {
    encode_struct(w, value);
}

template <class T>
constexpr void encode_value(bit_writer& w, const T& value, nested) {
    encode_struct(w, value);
}

constexpr void encode_value(bit_writer& w, bool value, boolean) { w.bits(value, 1); }
constexpr void encode_value(bit_writer& w, bool value, patterned_boolean) { w.bits(value ? 2 : 0, 2); }

template <class T, std::uint32_t Count, unsigned Bits>
constexpr void encode_value(bit_writer& w, T value, enumeration<Count, Bits>) {
    const auto index = static_cast<std::uint32_t>(value);
    if (index >= Count) return w.fail(errc::value_out_of_range);
    w.bits(index, Bits);
}

template <class T, std::int64_t Min, std::int64_t Max, unsigned Bits>
constexpr void encode_value(bit_writer& w, T value, ranged<Min, Max, Bits>) {
    if (std::cmp_less(value, Min) || std::cmp_greater(value, Max)) {
        return w.fail(errc::value_out_of_range);
    }
    w.bits(static_cast<std::uint32_t>(static_cast<std::int64_t>(value) - Min), Bits);
}

template <class T, std::uint64_t Min, std::uint64_t Max>
constexpr void encode_value(bit_writer& w, T value, uinteger<Min, Max>) {
    if (std::cmp_less(value, Min) || std::cmp_greater(value, Max)) {
        return w.fail(errc::value_out_of_range);
    }
    w.uinteger(value);
}

/// A sign bit, then the magnitude. Negative numbers store -(value + 1).
constexpr void encode_integer(bit_writer& w, std::int64_t value) {
    w.bits(value < 0, 1);
    w.uinteger(static_cast<std::uint64_t>(value < 0 ? -(value + 1) : value));
}

template <class T, std::int64_t Min, std::int64_t Max>
constexpr void encode_value(bit_writer& w, T value, integer<Min, Max>) {
    if (std::cmp_less(value, Min) || std::cmp_greater(value, Max)) {
        return w.fail(errc::value_out_of_range);
    }
    encode_integer(w, static_cast<std::int64_t>(value));
}

constexpr void encode_value(bit_writer& w, const decimal& value, decimal_number) {
    std::uint64_t fraction = value.fraction;
    unsigned digits = value.fraction_digits;
    if (digits > 19) return w.fail(errc::value_out_of_range);
    for (; digits > 0 && fraction % 10 == 0; --digits) fraction /= 10;
    std::uint64_t reversed = 0;  // keeps the leading zeros (EXI 7.1.3)
    for (; digits > 0; --digits) {
        reversed = reversed * 10 + fraction % 10;
        fraction /= 10;
    }
    if (fraction != 0) return w.fail(errc::value_out_of_range);  // more digits than announced
    w.bits(value.negative && (value.whole | reversed) != 0, 1);
    w.uinteger(value.whole);
    w.uinteger(reversed);
}

constexpr void encode_value(bit_writer& w, floating value, floating_number) {
    std::int32_t exponent = value.exponent;
    if (exponent != floating::special) {
        // No trailing zeros, unless the exponent cannot grow any more.
        for (; value.mantissa != 0 && value.mantissa % 10 == 0 && exponent != 16383; ++exponent) value.mantissa /= 10;
        if (value.mantissa == 0) exponent = 0;
        if (exponent <= floating::special || exponent > 16383) return w.fail(errc::value_out_of_range);
    } else if (value.mantissa != 1 && value.mantissa != -1) {
        value.mantissa = 0;  // all of these are NaN
    }
    encode_integer(w, value.mantissa);
    encode_integer(w, exponent);
}

constexpr void encode_date(bit_writer& w, const date_time& value, unsigned parts) {
    if (!is_valid(value, parts)) return w.fail(errc::value_out_of_range);
    if (parts & has_year) encode_integer(w, std::int64_t{value.year} - 2000);
    if (parts & (has_month | has_day)) {
        w.bits((parts & has_month ? value.month * 32u : 0) + (parts & has_day ? value.day : 0u), 9);
    }
    if (parts & has_time) {
        w.bits((value.hour * 64u + value.minute) * 64u + value.second, 17);
        w.bits(value.nanosecond != 0, 1);
        std::uint32_t reversed = 0;  // of all nine digits, so that zeros at the end vanish
        for (std::uint32_t i = 0, rest = value.nanosecond; i < 9; ++i, rest /= 10) reversed = reversed * 10 + rest % 10;
        if (value.nanosecond != 0) w.uinteger(reversed);
    }
    w.bits(value.zone.has_value(), 1);
    if (value.zone) w.bits(static_cast<std::uint32_t>(*value.zone / 60 * 64 + *value.zone % 60 + 14 * 64), 11);
}

template <date_form Form>
constexpr void encode_value(bit_writer& w, const date_time& value, date_value<Form>) {
    encode_date(w, value, parts_of(Form));
}

constexpr void encode_big_integer(bit_writer& w, big_integer value, bool is_signed) {
    bytes m = value.magnitude;
    while (!m.empty() && m.front() == 0) m = m.subspan(1);
    const bool negative = value.negative && !m.empty();
    if (negative && !is_signed) return w.fail(errc::value_out_of_range);
    if (is_signed) w.bits(negative, 1);
    // Negative numbers store magnitude - 1: the borrow turns the zero bytes at the end into
    // 0xff and stops at the last byte that is not zero.
    std::size_t borrow_end = 0;
    while (negative && m[m.size() - 1 - borrow_end] == 0) ++borrow_end;
    const auto byte = [&](std::size_t i) -> std::uint32_t {  // i counts from the least significant
        if (i >= m.size()) return 0;
        const std::uint32_t b = m[m.size() - 1 - i];
        return !negative || i > borrow_end ? b : i == borrow_end ? b - 1 : 0xff;
    };
    std::size_t bits = m.size() * 8;
    while (bits > 0 && (byte((bits - 1) / 8) >> ((bits - 1) % 8) & 1) == 0) --bits;
    for (std::size_t at = 0; w.ok(); at += 7) {
        const std::uint32_t group = (byte(at / 8) | byte(at / 8 + 1) << 8) >> (at % 8) & 0x7f;
        const bool last = at + 7 >= bits;
        w.bits(last ? group : group | 0x80, 8);
        if (last) return;
    }
}

constexpr void encode_value(bit_writer& w, big_integer value, unbounded_integer) { encode_big_integer(w, value, true); }

template <std::uint32_t Min>
constexpr void encode_value(bit_writer& w, big_integer value, unbounded_uinteger<Min>) {
    if (Min > 0 && std::ranges::all_of(value.magnitude, [](std::uint8_t b) { return b == 0; })) {
        return w.fail(errc::value_out_of_range);
    }
    encode_big_integer(w, value, false);
}

/// Checks a string and writes its length.
constexpr void encode_length(bit_writer& w, std::string_view value, std::uint32_t min, std::uint32_t max) {
    std::uint32_t c = 0;
    std::size_t length = 0;
    for (; !value.empty(); ++length) {
        if (!next_character(value, c)) return w.fail(errc::invalid_utf8);
    }
    if (length < min || length > max) return w.fail(errc::length_out_of_range);
    w.uinteger(length + 2);  // 0 and 1 would announce string table hits
}

constexpr void encode_restricted(bit_writer& w, std::string_view value, std::span<const char16_t> allowed) {
    const auto width = static_cast<unsigned>(std::bit_width(allowed.size()));
    for (std::uint32_t c = 0; !value.empty() && w.ok();) {
        next_character(value, c);
        std::uint32_t index = 0;
        while (index < allowed.size() && allowed[index] != c) ++index;
        w.bits(index, width);
        if (index == allowed.size()) w.uinteger(c);
    }
}

template <std::uint32_t Min, std::uint32_t Max, characters Allowed>
constexpr void encode_value(bit_writer& w, std::string_view value, restricted_string<Min, Max, Allowed>) {
    encode_length(w, value, Min, Max);
    if (w.ok()) encode_restricted(w, value, Allowed.view());
}

template <std::uint32_t Min, std::uint32_t Max>
constexpr void encode_value(bit_writer& w, std::string_view value, string<Min, Max>) {
    encode_length(w, value, Min, Max);
    std::uint32_t c = 0;
    for (std::string_view rest = value; !rest.empty() && w.ok();) {
        next_character(rest, c);
        w.uinteger(c);
    }
}

template <text Text, std::uint32_t Min, std::uint32_t Max>
constexpr void encode_value(bit_writer& w, bytes value, binary<Text, Min, Max>) {
    if (value.size() < Min || value.size() > Max) return w.fail(errc::length_out_of_range);
    w.uinteger(value.size());
    for (const std::uint8_t b : value) w.bits(b, 8);
}

// After all others, because an item can be any of them.
template <class T, class Item, std::uint32_t Min, std::uint32_t Max>
constexpr void encode_value(bit_writer& w, std::span<const T> value, items<Item, Min, Max>) {
    if (value.size() < Min || value.size() > Max) return w.fail(errc::length_out_of_range);
    w.uinteger(value.size());
    for (const T& item : value) {
        if (!w.ok()) return;
        encode_value(w, item, Item{});
    }
}

/// Values can be somewhere else than the events, see compressed.hpp. Then the stream has a channel,
/// which is the element or attribute that the next value belongs to.
template <class Stream>
concept has_channels = requires(Stream s) { s.channel; };

/// While this exists, values belong to field I of the grammar.
template <class Stream>
struct channel_scope {
    constexpr channel_scope(Stream& s, std::uint16_t channel) : stream(s), outside(s.channel) { s.channel = channel; }
    constexpr ~channel_scope() { stream.channel = outside; }
    channel_scope(const channel_scope&) = delete;
    channel_scope& operator=(const channel_scope&) = delete;

    Stream& stream;
    std::uint16_t outside;
};
template <class G, std::size_t I, class Stream>
constexpr auto in_channel(Stream& s) {
    if constexpr (has_channels<Stream>) {
        return channel_scope<Stream>(s, G::channels[I] == own_channel ? s.channel : G::channels[I]);
    } else {
        return 0;
    }
}

template <class W, class T, class Codec>
constexpr void put_value(W& w, const T& value, Codec codec) {
    if constexpr (has_channels<W>) {
        w.value([&](bit_writer& to) { encode_value(to, value, codec); });
    } else {
        encode_value(w, value, codec);
    }
}

/// Everything between SE and the end of the element.
template <class W, class T, class Codec>
constexpr void encode_content(W& w, const T& value, Codec codec) {
    if constexpr (is_structure<Codec>) {
        encode_struct(w, value);
    } else {
        if constexpr (may_be_empty<Codec>) {
            // Canonical EXI 4.3.1: never write an empty CH where EE alone will do.
            if (value.empty()) {
                w.bits(1, 1);
                return w.bits(undeclared_end, undeclared_bits);
            }
        }
        w.bits(0, 1);  // CH, in a state that also allows undeclared content
        put_value(w, value, codec);
        w.bits(0, 1);  // EE, likewise
    }
}

template <class W, class T, class Codec>
constexpr void encode_content(W& w, const T& value, direct<Codec>) {
    put_value(w, value, Codec{});
}

template <class W, class T, class Codec>
constexpr void encode_content(W& w, const T& value, replaceable<Codec>) {
    w.bits(0, 1);
    put_value(w, value, Codec{});
}

template <class W>
constexpr void encode_nil(W& w, const nil_event& nil) {
    w.bits(nil.code, nil.bits);
    w.bits(nil.second_code, nil.second_bits);
    w.bits(1, 1);
    w.bits(nil.end_code, nil.end_bits);
}

template <class W, class T, class Codec, std::uint32_t Attributes>
constexpr void encode_content(W& w, const nillable<T>& value, or_nil<Codec, Attributes> codec) {
    if (value) return encode_content(w, *value, Codec{});
    encode_nil(w, nil_event_of<T>(codec));
}

template <class W, class T, class Codec, std::uint32_t Attributes, bool Replaceable>
constexpr void encode_content(W& w, const nillable<T>& value, strict_or_nil<Codec, Attributes, Replaceable> codec) {
    if (!value) return encode_nil(w, nil_event_of<T>(codec));
    if constexpr (is_structure<Codec>) {
        encode_struct<T, true>(w, *value);
    } else {
        encode_content(w, *value, replaceable<Codec>{});
    }
}

template <class W, class State>
constexpr void encode_event(W& w, const event_table<State>& table, std::uint16_t current, std::int16_t symbol) {
    const State& s = table.states[current];
    for (std::uint32_t code = 0; code < s.count; ++code) {
        if (table.symbols[s.first + code] == symbol) return w.bits(code, s.bits);
    }
    w.fail(errc::invalid_content);
}

template <std::size_t I, class W, class T>
constexpr void encode_field(W& w, const T& value, std::uint16_t& current) {
    using G = grammar<T>;
    using F = typename G::fields::template at<I>;
    constexpr auto symbol = static_cast<std::int16_t>(I);
    constexpr std::uint16_t after_one = G::occurrences[I].next(1);
    const auto& member = value.*F::member;
    [[maybe_unused]] const auto scope = in_channel<G, I>(w);
    if constexpr (std::is_same_v<typename F::shape, required>) {
        encode_event(w, events<G>, current, symbol);
        encode_content(w, member, typename F::codec{});
        current = after_one;
    } else if constexpr (!std::is_same_v<typename F::shape, list>) {  // optional or pointer
        if (!member) return;
        encode_event(w, events<G>, current, symbol);
        encode_content(w, *member, typename F::codec{});
        current = after_one;
    } else {
        std::uint32_t count = 0;
        for (const auto& occurrence : member) {
            if (!w.ok()) return;
            encode_event(w, events<G>, current, symbol);
            encode_content(w, occurrence, typename F::codec{});
            current = occurrences<G, I>.next(++count);
        }
    }
}

template <std::size_t First, std::size_t Last, class W, class T>
constexpr void encode_fields(W& w, const T& value, std::uint16_t& current) {
    if constexpr (Last - First > longest_fold) {
        constexpr std::size_t middle = First + (Last - First) / 2;
        encode_fields<First, middle>(w, value, current);
        encode_fields<middle, Last>(w, value, current);
    } else {
        [&]<std::size_t... I>(std::index_sequence<I...>) {
            (encode_field<First + I>(w, value, current), ...);
        }(std::make_index_sequence<Last - First>{});
    }
}

template <class T, bool Nillable, class W>
constexpr void encode_struct(W& w, const T& value) {
    using G = grammar<T>;
    std::uint16_t current = first_state<T, Nillable>();
    if constexpr (G::fields::size > longest_fold) {
        encode_fields<0, G::fields::size>(w, value, current);
    } else {  // not one more function, which would make Clang's code much larger
        [&]<std::size_t... I>(std::index_sequence<I...>) {
            (encode_field<I>(w, value, current), ...);
        }(std::make_index_sequence<G::fields::size>{});
    }
    encode_event(w, events<G>, current, end_element);
}

// ============================================================================
// Decoding
// ============================================================================

struct decoder : bit_reader {
    decoder(std::span<const std::uint8_t> in, arena& storage) : bit_reader(in), memory(storage) {}
    arena& memory;
    unsigned depth = 0;  // of types that contain themselves
};

template <class T, bool Nillable = false, class D>
void decode_struct(D& d, T& out);

template <class D, class T>
void decode_value(D& d, T& out, structure) {
    decode_struct(d, out);
}

template <class D, class T>
void decode_value(D& d, T& out, nested) {
    if (++d.depth > max_nesting) d.fail(errc::too_deep);
    if (d.ok()) decode_struct(d, out);
    --d.depth;
}

inline void decode_value(decoder& d, bool& out, boolean) { out = d.bits(1) != 0; }
inline void decode_value(decoder& d, bool& out, patterned_boolean) { out = d.bits(2) >= 2; }

template <class T, std::uint32_t Count, unsigned Bits>
void decode_value(decoder& d, T& out, enumeration<Count, Bits>) {
    const std::uint32_t index = d.bits(Bits);
    if (index >= Count) return d.fail(errc::value_out_of_range);
    out = static_cast<T>(index);
}

template <class T, std::int64_t Min, std::int64_t Max, unsigned Bits>
void decode_value(decoder& d, T& out, ranged<Min, Max, Bits>) {
    const std::int64_t value = Min + static_cast<std::int64_t>(d.bits(Bits));
    if (value > Max) return d.fail(errc::value_out_of_range);
    out = static_cast<T>(value);
}

template <class T, std::uint64_t Min, std::uint64_t Max>
void decode_value(decoder& d, T& out, uinteger<Min, Max>) {
    const std::uint64_t value = d.uinteger();
    if (!d.ok()) return;
    if (value < Min || value > Max) return d.fail(errc::value_out_of_range);
    out = static_cast<T>(value);
}

/// Returns 0 after a failure.
inline std::int64_t decode_integer(decoder& d) {
    const bool negative = d.bits(1) != 0;
    const std::uint64_t magnitude = d.uinteger();
    if (magnitude > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        d.fail(errc::value_out_of_range);
    }
    if (!d.ok()) return 0;
    const auto signed_magnitude = static_cast<std::int64_t>(magnitude);
    return negative ? -signed_magnitude - 1 : signed_magnitude;
}

template <class T, std::int64_t Min, std::int64_t Max>
void decode_value(decoder& d, T& out, integer<Min, Max>) {
    const std::int64_t value = decode_integer(d);
    if (!d.ok()) return;
    if (value < Min || value > Max) return d.fail(errc::value_out_of_range);
    out = static_cast<T>(value);
}

inline void decode_value(decoder& d, decimal& out, decimal_number) {
    out = {.negative = d.bits(1) != 0, .whole = d.uinteger()};
    for (std::uint64_t reversed = d.uinteger(); reversed != 0; reversed /= 10) {
        if (++out.fraction_digits > 19) return d.fail(errc::value_out_of_range);
        out.fraction = out.fraction * 10 + reversed % 10;
    }
}

inline void decode_value(decoder& d, floating& out, floating_number) {
    out.mantissa = decode_integer(d);
    const std::int64_t exponent = decode_integer(d);
    if (exponent < floating::special || exponent > 16383) return d.fail(errc::value_out_of_range);
    out.exponent = static_cast<std::int16_t>(exponent);
}

inline void decode_date(decoder& d, date_time& out, unsigned parts) {
    if (parts & has_year) {
        const std::int64_t year = decode_integer(d);
        if (year < -999'999'999 || year > 999'999'999) return d.fail(errc::value_out_of_range);
        out.year = static_cast<std::int32_t>(year + 2000);
    }
    if (parts & (has_month | has_day)) {
        const std::uint32_t value = d.bits(9);
        out.month = static_cast<std::uint8_t>(value / 32);
        out.day = static_cast<std::uint8_t>(value % 32);
    }
    if (parts & has_time) {
        const std::uint32_t value = d.bits(17);
        out.hour = static_cast<std::uint8_t>(value / 4096);
        out.minute = static_cast<std::uint8_t>(value / 64 % 64);
        out.second = static_cast<std::uint8_t>(value % 64);
        if (d.bits(1) != 0) {
            std::uint64_t reversed = d.uinteger();
            if (reversed > 999'999'999) return d.fail(errc::value_out_of_range);
            for (int i = 0; i < 9; ++i, reversed /= 10) {
                out.nanosecond = out.nanosecond * 10 + static_cast<std::uint32_t>(reversed % 10);
            }
        }
    }
    if (d.bits(1) != 0) {
        const std::int32_t value = static_cast<std::int32_t>(d.bits(11)) - 14 * 64;
        const std::int32_t minutes = value % 64;
        if (minutes < -59 || minutes > 59) return d.fail(errc::value_out_of_range);
        out.zone = static_cast<std::int16_t>(value / 64 * 60 + minutes);
    }
    if (d.ok() && !is_valid(out, parts)) d.fail(errc::value_out_of_range);
}

template <date_form Form>
void decode_value(decoder& d, date_time& out, date_value<Form>) {
    decode_date(d, out, parts_of(Form));
}

inline void decode_big_integer(decoder& d, big_integer& out, bool is_signed) {
    const bool negative = is_signed && d.bits(1) != 0;
    const std::span<std::byte> free = d.memory.tail();
    std::size_t size = 0, used = 0;  // bytes written, and written up to the last nonzero one
    const auto put = [&](std::uint32_t b) {  // least significant byte first
        if (size == free.size()) return d.fail(errc::arena_full);
        free[size++] = static_cast<std::byte>(b);
        if (b != 0) used = size;
    };
    std::uint32_t pending = 0;
    unsigned count = 0;
    for (bool more = true; more && d.ok();) {
        const std::uint32_t octet = d.bits(8);
        more = (octet & 0x80) != 0;
        pending |= (octet & 0x7f) << count;
        count += 7;
        if (count >= 8) {
            put(pending & 0xff);
            pending >>= 8;
            count -= 8;
        }
    }
    if (d.ok() && pending != 0) put(pending);
    if (d.ok() && negative) {  // the stream holds magnitude - 1
        std::size_t i = 0;
        while (i < used && free[i] == std::byte{0xff}) free[i++] = std::byte{0};
        if (i == used) {
            size = used;
            put(1);
        } else {
            free[i] = static_cast<std::byte>(std::to_integer<unsigned>(free[i]) + 1);
        }
    }
    if (!d.ok()) return;
    std::reverse(free.begin(), free.begin() + static_cast<std::ptrdiff_t>(used));
    d.memory.commit(used);
    out = {{reinterpret_cast<const std::uint8_t*>(free.data()), used}, negative};
}

inline void decode_value(decoder& d, big_integer& out, unbounded_integer) { decode_big_integer(d, out, true); }

template <std::uint32_t Min>
void decode_value(decoder& d, big_integer& out, unbounded_uinteger<Min>) {
    decode_big_integer(d, out, false);
    if (Min > 0 && d.ok() && out.magnitude.empty()) d.fail(errc::value_out_of_range);
}

/// `allowed` is empty for strings that may contain anything.
inline void decode_string(decoder& d, std::string_view& out, std::uint32_t min, std::uint32_t max,
                          std::span<const char16_t> allowed) {
    const std::uint64_t prefix = d.uinteger();
    if (!d.ok()) return;
    if (prefix < 2) return d.fail(errc::string_table_hit);
    const std::uint64_t length = prefix - 2;
    if (length < min || length > max) return d.fail(errc::length_out_of_range);
    const auto width = static_cast<unsigned>(std::bit_width(allowed.size()));
    if (length > d.remaining() / (width == 0 ? 8 : width)) return d.fail(errc::truncated);

    const std::span<std::byte> free = d.memory.tail();
    std::size_t size = 0;
    for (std::uint64_t i = 0; i < length; ++i) {
        const std::uint32_t index = d.bits(width);
        if (index > allowed.size()) return d.fail(errc::invalid_character);
        const std::uint64_t wide = index < allowed.size() ? allowed[index] : d.uinteger();
        if (!d.ok()) return;
        if (wide > 0x10ffff || !is_character(static_cast<std::uint32_t>(wide))) {
            return d.fail(errc::invalid_character);
        }
        const auto c = static_cast<std::uint32_t>(wide);
        const unsigned count = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        if (free.size() - size < count) return d.fail(errc::arena_full);
        constexpr std::uint32_t lead[]{0, 0, 0xc0, 0xe0, 0xf0};
        for (unsigned k = 0; k < count; ++k) {
            const std::uint32_t part = c >> (6 * (count - 1 - k));
            free[size++] = static_cast<std::byte>(k == 0 ? part | lead[count] : (part & 0x3f) | 0x80);
        }
    }
    d.memory.commit(size);
    out = {reinterpret_cast<const char*>(free.data()), size};
}

template <std::uint32_t Min, std::uint32_t Max>
void decode_value(decoder& d, std::string_view& out, string<Min, Max>) {
    decode_string(d, out, Min, Max, {});
}

template <std::uint32_t Min, std::uint32_t Max, characters Allowed>
void decode_value(decoder& d, std::string_view& out, restricted_string<Min, Max, Allowed>) {
    decode_string(d, out, Min, Max, Allowed.view());
}

template <class T, text Text, std::uint32_t Min, std::uint32_t Max>
void decode_value(decoder& d, T& out, binary<Text, Min, Max>) {
    const std::uint64_t length = d.uinteger();
    if (!d.ok()) return;
    if (length < Min || length > Max) return d.fail(errc::length_out_of_range);
    if (length > d.remaining() / 8) return d.fail(errc::truncated);
    if constexpr (std::is_same_v<T, bytes>) {
        const std::span<std::byte> free = d.memory.tail();
        if (length > free.size()) return d.fail(errc::arena_full);
        for (std::size_t i = 0; i < length; ++i) free[i] = static_cast<std::byte>(d.bits(8));
        d.memory.commit(static_cast<std::size_t>(length));
        out = {reinterpret_cast<const std::uint8_t*>(free.data()), static_cast<std::size_t>(length)};
    } else {
        for (std::uint8_t& b : out) b = static_cast<std::uint8_t>(d.bits(8));
    }
}

// After all others, because an item can be any of them.
template <class T, class Item, std::uint32_t Min, std::uint32_t Max>
void decode_value(decoder& d, std::span<const T>& out, items<Item, Min, Max>) {
    const std::uint64_t length = d.uinteger();
    if (!d.ok()) return;
    if (length < Min || length > Max) return d.fail(errc::length_out_of_range);
    list_builder<T> all(d.memory);
    for (std::uint64_t i = 0; i < length; ++i) {
        T item{};
        decode_value(d, item, Item{});
        if (d.ok() && !all.push(item)) d.fail(errc::arena_full);
        if (!d.ok()) return;
    }
    out = all.view();
}

template <class D, class T, class Codec>
void get_value(D& d, T& out, Codec codec) {
    if constexpr (has_channels<D>) {
        d.value([&](decoder& from) { decode_value(from, out, codec); });
    } else {
        decode_value(d, out, codec);
    }
}

template <class D, class T, class Codec>
void decode_content(D& d, T& out, Codec codec) {
    if constexpr (is_structure<Codec>) {
        decode_value(d, out, codec);
    } else {
        if (d.bits(1) != 0) {
            // An empty value may also arrive as an ordinary CH of length 0, handled below.
            const bool empty = d.bits(undeclared_bits) == undeclared_end;
            if (!may_be_empty<Codec> || !empty) d.fail(errc::undeclared_content);
            return;
        }
        get_value(d, out, codec);
        if (d.bits(1) != 0) d.fail(errc::undeclared_content);
    }
}

template <class D, class T, class Codec>
void decode_content(D& d, T& out, direct<Codec>) {
    get_value(d, out, Codec{});
}

template <class D, class T, class Codec>
void decode_content(D& d, T& out, replaceable<Codec>) {
    if (d.bits(1) != 0) return d.fail(errc::undeclared_content);
    get_value(d, out, Codec{});
}

/// Returns whether xsi:nil="true" was there. xsi:nil="false" says nothing, and is skipped.
inline bool decode_nil(decoder& d, const nil_event& nil) {
    bit_reader ahead = d;
    if (ahead.bits(nil.bits) != nil.code || ahead.bits(nil.second_bits) != nil.second_code) return false;
    const bool value = ahead.bits(1) != 0;
    if (!ahead.ok()) return false;
    static_cast<bit_reader&>(d) = ahead;
    if (value && d.bits(nil.end_bits) != nil.end_code) d.fail(errc::undeclared_content);
    return value;
}

template <class D, class T, class Codec, std::uint32_t Attributes>
void decode_content(D& d, nillable<T>& out, or_nil<Codec, Attributes> codec) {
    if (decode_nil(d, nil_event_of<T>(codec))) return out.reset();
    decode_content(d, out.emplace(), Codec{});
}

template <class D, class T, class Codec, std::uint32_t Attributes, bool Replaceable>
void decode_content(D& d, nillable<T>& out, strict_or_nil<Codec, Attributes, Replaceable> codec) {
    if (decode_nil(d, nil_event_of<T>(codec))) return out.reset();
    if constexpr (is_structure<Codec>) {
        decode_struct<T, true>(d, out.emplace());
    } else {
        decode_content(d, out.emplace(), replaceable<Codec>{});
    }
}

/// Reads an event code and returns the symbol it selects.
template <class State>
std::int16_t decode_event(decoder& d, const event_table<State>& table, std::uint16_t current) {
    const State& s = table.states[current];
    const std::uint32_t code = d.bits(s.bits);
    if (!d.ok()) return end_element;
    if (code < s.count) {
        const std::int16_t symbol = table.symbols[s.first + code];
        if (symbol == opaque_element) d.fail(errc::opaque_content);
        return symbol;
    }
    d.fail(code == s.count ? errc::undeclared_content : errc::invalid_event_code);
    return end_element;
}

/// Decodes field I, and for lists every directly following occurrence. Returns the symbol
/// after it, having updated `current`.
template <std::size_t I, class D, class T>
std::int16_t decode_field(D& d, T& out, std::uint16_t& current) {
    using G = grammar<T>;
    using F = typename G::fields::template at<I>;
    using value_type = occurrence_t<T, F>;
    auto& member = out.*F::member;
    [[maybe_unused]] const auto scope = in_channel<G, I>(d);
    if constexpr (std::is_same_v<typename F::shape, list>) {
        list_builder<value_type> items(d.memory);
        std::int16_t symbol;
        std::uint32_t count = 0;
        do {
            value_type item{};
            decode_content(d, item, typename F::codec{});
            if (d.ok() && !items.push(item)) d.fail(errc::arena_full);
            if (!d.ok()) return end_element;
            current = occurrences<G, I>.next(++count);
            symbol = decode_event(d, events<G>, current);
        } while (d.ok() && symbol == static_cast<std::int16_t>(I));
        member = items.view();
        return symbol;
    } else {
        constexpr std::uint16_t after_one = G::occurrences[I].next(1);
        // Only the items of an xs:all could come again.
        constexpr bool may_repeat = [] {
            const auto& next = G::states[after_one];
            for (std::size_t i = 0; i < next.count; ++i) {
                if (G::symbols[next.first + i] == static_cast<std::int16_t>(I)) return true;
            }
            return false;
        }();
        if constexpr (may_repeat) {
            if (member) d.fail(errc::invalid_content);
        }
        if constexpr (std::is_same_v<typename F::shape, optional>) {
            decode_content(d, member.emplace(), typename F::codec{});
        } else if constexpr (std::is_same_v<typename F::shape, pointer>) {
            void* place = d.memory.allocate(sizeof(value_type), alignof(value_type));
            if (place == nullptr) {
                d.fail(errc::arena_full);
                return end_element;
            }
            auto* item = std::construct_at(static_cast<value_type*>(place));
            decode_content(d, *item, typename F::codec{});
            member = item;
        } else {
            decode_content(d, member, typename F::codec{});
        }
        current = after_one;
        return decode_event(d, events<G>, current);
    }
}

template <class T, bool Nillable, class D>
void decode_struct(D& d, T& out) {
    using G = grammar<T>;
    std::uint16_t current = first_state<T, Nillable>();
    std::int16_t symbol = decode_event(d, events<G>, current);
    while (d.ok() && symbol != end_element) {
        visit_field<T>(static_cast<std::size_t>(symbol), [&]<std::size_t I> {
            symbol = decode_field<I>(d, out, current);
        });
    }
}

template <class T, class Variant>
struct index_in;
template <class T, class... Ts>
struct index_in<T, std::variant<Ts...>> {
    static constexpr std::size_t value = [] {
        std::size_t i = 0;
        (void)((std::is_same_v<T, Ts> || (++i, false)) || ...);
        return i;
    }();
    static constexpr bool found = value < sizeof...(Ts);
};

/// Whether the values are grouped by what they belong to. Then compressed.hpp has the functions.
template <class Schema>
inline constexpr bool is_grouped = requires { Schema::root_channels; };

/// Calls `next` for each byte of what comes before the body, with its number of bits.
template <class Schema>
constexpr void visit_header(auto next) {
    if constexpr (requires { Schema::header; }) {
        for (std::size_t i = 0; i < Schema::header.size(); ++i) {
            const bool is_last = i + 1 == Schema::header.size();
            next(Schema::header[i], is_last ? static_cast<unsigned>(Schema::header_bits - i * 8) : 8u);
        }
    } else {
        next(header, 8u);
    }
}

/// All events of a message. Those of the document or fragment itself come first and last.
template <class Schema, class W, class Message>
constexpr void encode_body(W& w, const Message& message) {
    constexpr std::size_t root = index_in<Message, typename Schema::message>::value;
    if constexpr (has_channels<W>) w.channel = Schema::root_channels[root];
    w.bits(Schema::root_codes[root], Schema::root_bits);
    encode_struct(w, message);
    if constexpr (requires { Schema::end_code; }) w.bits(Schema::end_code, Schema::root_bits);
}
template <class Schema, class D>
void decode_body(D& d, typename Schema::message& out) {
    const std::uint32_t code = d.bits(Schema::root_bits);
    bool known = false;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (void)((d.ok() && code == Schema::root_codes[I] && ([&] {
                   if constexpr (has_channels<D>) d.channel = Schema::root_channels[I];
                   decode_struct(d, out.template emplace<I>());
               }(), known = true)) ||
               ...);
    }(std::make_index_sequence<std::variant_size_v<typename Schema::message>>{});
    if (!known) d.fail(errc::unknown_root);
    if constexpr (requires { Schema::end_code; }) {
        if (d.bits(Schema::root_bits) != Schema::end_code) d.fail(errc::trailing_data);
    }
}

}  // namespace detail

/// Encodes a message into `out` and returns the number of bytes used. Allocates nothing.
template <class Schema, class Message>
    requires(detail::index_in<Message, typename Schema::message>::found && !detail::is_grouped<Schema>)
constexpr std::expected<std::size_t, failure> encode(const Message& message,
                                                     std::span<std::uint8_t> out) {
    bit_writer w(out);
    detail::visit_header<Schema>([&](std::uint8_t byte, unsigned count) { w.bits(byte, count); });
    if constexpr (requires { Schema::byte_aligned; }) w.align_to_bytes();
    detail::encode_body<Schema>(w, message);
    if (!w.ok()) return std::unexpected(w.error());
    return w.bytes_written();
}

/// Decodes a message. Strings, binary values and lists in the result point into `memory`.
template <class Schema>
    requires(!detail::is_grouped<Schema>)
std::expected<typename Schema::message, failure> decode(std::span<const std::uint8_t> in,
                                                        arena& memory) {
    detail::decoder d(in, memory);
    detail::visit_header<Schema>([&](std::uint8_t byte, unsigned count) {
        if (d.bits(count) != byte) d.fail(errc::bad_header);
    });
    if constexpr (requires { Schema::byte_aligned; }) d.align_to_bytes();
    std::expected<typename Schema::message, failure> out;  // built in place: messages can be large for a small stack
    detail::decode_body<Schema>(d, *out);
    if (d.ok() && d.remaining() >= 8) d.fail(errc::trailing_data);
    if (!d.ok()) out = std::unexpected(d.error());
    return out;
}

}  // namespace mexido
