#pragma once

// The EXI engine: bit-packed, schema-informed, non-strict, no value string table.
// These are the options ISO 15118 prescribes. Every EXI rule is implemented once, here.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "mexido/arena.hpp"
#include "mexido/bit_stream.hpp"
#include "mexido/error.hpp"
#include "mexido/grammar.hpp"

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
struct event_table {
    const state* states;
    const std::int16_t* symbols;
};
template <class G>
inline constexpr event_table events{G::states.data(), G::symbols.data()};

/// Only lists need this at run time. For other fields `next(1)` is a constant.
template <class G, std::size_t I>
inline constexpr occurs occurrences = G::occurrences[I];

// ============================================================================
// Encoding
// ============================================================================

template <class T>
constexpr void encode_struct(bit_writer& w, const T& value);

template <class T>
constexpr void encode_value(bit_writer& w, const T& value, structure) {
    encode_struct(w, value);
}

constexpr void encode_value(bit_writer& w, bool value, boolean) { w.bits(value, 1); }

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

template <class T, std::int64_t Min, std::int64_t Max>
constexpr void encode_value(bit_writer& w, T value, integer<Min, Max>) {
    if (std::cmp_less(value, Min) || std::cmp_greater(value, Max)) {
        return w.fail(errc::value_out_of_range);
    }
    // A sign bit, then the magnitude. Negative numbers store -(value + 1).
    w.bits(value < 0, 1);
    const auto wide = static_cast<std::int64_t>(value);
    w.uinteger(static_cast<std::uint64_t>(wide < 0 ? -(wide + 1) : wide));
}

constexpr void encode_value(bit_writer& w, big_integer value, unbounded_integer) {
    bytes m = value.magnitude;
    while (!m.empty() && m.front() == 0) m = m.subspan(1);
    const bool negative = value.negative && !m.empty();
    w.bits(negative, 1);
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

template <std::uint32_t Min, std::uint32_t Max>
constexpr void encode_value(bit_writer& w, std::string_view value, string<Min, Max>) {
    std::uint32_t c = 0;
    std::size_t length = 0;
    for (std::string_view rest = value; !rest.empty(); ++length) {
        if (!next_character(rest, c)) return w.fail(errc::invalid_utf8);
    }
    if (length < Min || length > Max) return w.fail(errc::length_out_of_range);
    w.uinteger(length + 2);  // 0 and 1 would announce string table hits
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

/// Everything between SE and the end of the element.
template <class T, class Codec>
constexpr void encode_content(bit_writer& w, const T& value, Codec codec) {
    if constexpr (std::is_same_v<Codec, structure>) {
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
        encode_value(w, value, codec);
        w.bits(0, 1);  // EE, likewise
    }
}

template <class T, class Codec>
constexpr void encode_content(bit_writer& w, const T& value, direct<Codec>) {
    encode_value(w, value, Codec{});
}

constexpr void encode_event(bit_writer& w, const event_table& table, std::uint16_t current, std::int16_t symbol) {
    const state& s = table.states[current];
    for (std::uint32_t code = 0; code < s.count; ++code) {
        if (table.symbols[s.first + code] == symbol) return w.bits(code, s.bits);
    }
    w.fail(errc::invalid_content);
}

template <std::size_t I, class T>
constexpr void encode_field(bit_writer& w, const T& value, std::uint16_t& current) {
    using G = grammar<T>;
    using F = typename G::fields::template at<I>;
    constexpr auto symbol = static_cast<std::int16_t>(I);
    constexpr std::uint16_t after_one = G::occurrences[I].next(1);
    const auto& member = value.*F::member;
    if constexpr (std::is_same_v<typename F::shape, required>) {
        encode_event(w, events<G>, current, symbol);
        encode_content(w, member, typename F::codec{});
        current = after_one;
    } else if constexpr (std::is_same_v<typename F::shape, optional>) {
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

template <class T>
constexpr void encode_struct(bit_writer& w, const T& value) {
    using G = grammar<T>;
    std::uint16_t current = 0;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (encode_field<I>(w, value, current), ...);
    }(std::make_index_sequence<G::fields::size>{});
    encode_event(w, events<G>, current, end_element);
}

// ============================================================================
// Decoding
// ============================================================================

struct decoder : bit_reader {
    decoder(std::span<const std::uint8_t> in, arena& storage) : bit_reader(in), memory(storage) {}
    arena& memory;
};

template <class T>
void decode_struct(decoder& d, T& out);

template <class T>
void decode_value(decoder& d, T& out, structure) {
    decode_struct(d, out);
}

inline void decode_value(decoder& d, bool& out, boolean) { out = d.bits(1) != 0; }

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

template <class T, std::int64_t Min, std::int64_t Max>
void decode_value(decoder& d, T& out, integer<Min, Max>) {
    const bool negative = d.bits(1) != 0;
    const std::uint64_t magnitude = d.uinteger();
    if (!d.ok()) return;
    if (magnitude > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        return d.fail(errc::value_out_of_range);
    }
    const auto signed_magnitude = static_cast<std::int64_t>(magnitude);
    const std::int64_t value = negative ? -signed_magnitude - 1 : signed_magnitude;
    if (value < Min || value > Max) return d.fail(errc::value_out_of_range);
    out = static_cast<T>(value);
}

inline void decode_value(decoder& d, big_integer& out, unbounded_integer) {
    const bool negative = d.bits(1) != 0;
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

template <std::uint32_t Min, std::uint32_t Max>
void decode_value(decoder& d, std::string_view& out, string<Min, Max>) {
    const std::uint64_t prefix = d.uinteger();
    if (!d.ok()) return;
    if (prefix < 2) return d.fail(errc::string_table_hit);
    const std::uint64_t length = prefix - 2;
    if (length < Min || length > Max) return d.fail(errc::length_out_of_range);
    if (length > d.remaining() / 8) return d.fail(errc::truncated);

    const std::span<std::byte> free = d.memory.tail();
    std::size_t size = 0;
    for (std::uint64_t i = 0; i < length; ++i) {
        const std::uint64_t wide = d.uinteger();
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

template <class T, class Codec>
void decode_content(decoder& d, T& out, Codec codec) {
    if constexpr (std::is_same_v<Codec, structure>) {
        decode_struct(d, out);
    } else {
        if (d.bits(1) != 0) {
            // An empty value may also arrive as an ordinary CH of length 0, handled below.
            const bool empty = d.bits(undeclared_bits) == undeclared_end;
            if (!may_be_empty<Codec> || !empty) d.fail(errc::undeclared_content);
            return;
        }
        decode_value(d, out, codec);
        if (d.bits(1) != 0) d.fail(errc::undeclared_content);
    }
}

template <class T, class Codec>
void decode_content(decoder& d, T& out, direct<Codec>) {
    decode_value(d, out, Codec{});
}

/// Reads an event code and returns the symbol it selects.
inline std::int16_t decode_event(decoder& d, const event_table& table, std::uint16_t current) {
    const state& s = table.states[current];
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
template <std::size_t I, class T>
std::int16_t decode_field(decoder& d, T& out, std::uint16_t& current) {
    using G = grammar<T>;
    using F = typename G::fields::template at<I>;
    using value_type = occurrence_t<T, F>;
    auto& member = out.*F::member;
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
        if constexpr (std::is_same_v<typename F::shape, optional>) {
            decode_content(d, member.emplace(), typename F::codec{});
        } else {
            decode_content(d, member, typename F::codec{});
        }
        constexpr std::uint16_t after_one = G::occurrences[I].next(1);
        current = after_one;
        return decode_event(d, events<G>, current);
    }
}

template <class T>
void decode_struct(decoder& d, T& out) {
    using G = grammar<T>;
    std::uint16_t current = 0;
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

}  // namespace detail

/// Encodes a message into `out` and returns the number of bytes used. Allocates nothing.
template <class Schema, class Message>
    requires detail::index_in<Message, typename Schema::message>::found
constexpr std::expected<std::size_t, failure> encode(const Message& message,
                                                     std::span<std::uint8_t> out) {
    bit_writer w(out);
    w.bits(detail::header, 8);
    w.bits(Schema::root_codes[detail::index_in<Message, typename Schema::message>::value],
           Schema::root_bits);
    detail::encode_struct(w, message);
    if constexpr (requires { Schema::end_code; }) w.bits(Schema::end_code, Schema::root_bits);
    if (!w.ok()) return std::unexpected(w.error());
    return w.bytes_written();
}

/// Decodes a message. Strings, binary values and lists in the result point into `memory`.
template <class Schema>
std::expected<typename Schema::message, failure> decode(std::span<const std::uint8_t> in,
                                                        arena& memory) {
    using message = typename Schema::message;
    detail::decoder d(in, memory);
    if (d.bits(8) != detail::header) d.fail(errc::bad_header);
    const std::uint32_t code = d.bits(Schema::root_bits);

    std::expected<message, failure> out;  // built in place: messages can be large for a small stack
    bool known = false;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (void)((d.ok() && code == Schema::root_codes[I] &&
                (detail::decode_struct(d, out->template emplace<I>()), known = true)) ||
               ...);
    }(std::make_index_sequence<std::variant_size_v<message>>{});
    if (!known) d.fail(errc::unknown_root);
    if constexpr (requires { Schema::end_code; }) {
        if (d.bits(Schema::root_bits) != Schema::end_code) d.fail(errc::trailing_data);
    }
    if (d.ok() && d.remaining() >= 8) d.fail(errc::trailing_data);
    if (!d.ok()) out = std::unexpected(d.error());
    return out;
}

}  // namespace mexido
