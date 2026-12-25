#pragma once

// Compressed EXI (EXI 9) for message classes. The values are not among the events, but grouped behind
// them by the element or attribute that they belong to. Each such channel is written in order, and
// what belongs together is then compressed with DEFLATE, unless a channel compresses anyway.
//
// To do without memory for every value, a message is encoded once per channel, each time skipping
// all other values. Decoding does the same, to find out where each channel starts.
//
// Positions in a failure are those in the data before it was compressed.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include "mexido/engine/arena.hpp"
#include "mexido/engine/bit_stream.hpp"
#include "mexido/engine/codec.hpp"
#include "mexido/engine/deflate.hpp"
#include "mexido/engine/error.hpp"

namespace mexido {

namespace detail {

/// If a message has at most this many values, everything is in one stream. Otherwise the events have
/// their own, and so has each channel with more; the smaller channels share one between them.
inline constexpr std::size_t few_values = 100;
/// Another block would start then. This is the default of EXI.
inline constexpr std::size_t block_size = 1'000'000;

struct value_channel {
    std::uint16_t id;
    std::uint32_t count;
    std::size_t position;  // of the next value, when decoding
};

/// The channels that a message uses, in the order of their first values.
class channel_table {
public:
    explicit channel_table(std::span<value_channel> room) : room_(room) {}

    /// Counts a value.
    errc add(std::uint16_t id) {
        if (++count_ >= block_size) return errc::too_many_values;
        if (auto* const known = find(id)) return ++known->count, errc::none;
        if (size_ == room_.size()) return errc::arena_full;
        room_[size_++] = {id, 1, 0};
        return errc::none;
    }
    value_channel* find(std::uint16_t id) {
        for (auto& c : all()) {
            if (c.id == id) return &c;
        }
        return nullptr;
    }

    std::span<value_channel> all() const { return room_.first(size_); }

    bool is_split() const { return count_ > few_values; }
    /// Whether it is in a stream with others, which come first.
    static bool is_small(const value_channel& c) { return c.count <= few_values; }

private:
    std::span<value_channel> room_;
    std::size_t size_ = 0;
    std::size_t count_ = 0;
};

/// Memory for channels at the end of `free`, which gets smaller. Empty if there is too little.
inline std::span<value_channel> take_channels(std::span<std::byte>& free, std::size_t count) {
    void* start = free.data();
    std::size_t space = free.size();
    const auto size = count * sizeof(value_channel);
    if (std::align(alignof(value_channel), size, start, space) == nullptr) return {};
    const auto unused = (space - size) / alignof(value_channel) * alignof(value_channel);
    auto* const first = reinterpret_cast<value_channel*>(static_cast<std::byte*>(start) + unused);
    for (std::size_t i = 0; i < count; ++i) std::construct_at(first + i);
    free = free.first(free.size() - space + unused);
    return {first, count};
}

/// Which part of a message is written or read.
enum class part : std::uint8_t { count, events, one_channel, everything };

struct channel_writer : bit_writer {
    channel_writer(const bit_writer& w, channel_table& all, part what) : bit_writer(w), channels(all), now(what) {}

    channel_table& channels;
    part now;
    std::uint16_t channel = 0;
    std::uint16_t wanted = 0;

    void bits(std::uint32_t value, unsigned count) {
        if (now == part::events) bit_writer::bits(value, count);
    }
    void value(auto write) {
        if (now == part::count) {
            if (!ok()) return;
            if (const auto e = channels.add(channel); e != errc::none) fail(e);
        } else if (now == part::one_channel && channel == wanted) {
            write(static_cast<bit_writer&>(*this));
        }
    }
};

struct channel_decoder : decoder {
    channel_decoder(std::span<const std::uint8_t> in, arena& storage, channel_table& all, part what)
        : decoder(in, storage), channels(all), now(what) {}

    channel_table& channels;
    part now;
    std::uint16_t channel = 0;
    std::uint16_t wanted = 0;
    std::uint32_t left = 0;  // values of the wanted channel

    void value(auto read) {
        if (!ok()) return;
        if (now == part::count) {
            if (const auto e = channels.add(channel); e != errc::none) fail(e);
            return;
        }
        if (now == part::one_channel && channel != wanted) return;
        auto* const c = channels.find(channel);
        if (c == nullptr) return fail(errc::invalid_content);
        const auto events = bytes_read();
        move_to(c->position);
        read(static_cast<decoder&>(*this));
        if (!ok()) return;
        c->position = bytes_read();
        move_to(events);
        // Going through the rest of the message would be a waste of time, and a failure ends that.
        if (now == part::one_channel && --left == 0) fail(errc::invalid_content);
    }
};

// Each message type needs its own functions to go through it, but nothing else.

/// A message, and how to write it.
struct any_message {
    const void* message;
    void (*write)(channel_writer&, const void*);
};
/// Where to put a message, and how to read it.
struct any_place {
    void* message;
    void (*read)(channel_decoder&, void*);
};

/// `w` is where the header ends.
inline std::expected<std::size_t, failure> encode_channels(bit_writer w, std::span<std::uint8_t> out, any_message m,
                                                           std::span<std::byte> work, bool is_compressed) {
    w.align_to_bytes();
    if (!w.ok()) return std::unexpected(w.error());

    // Count the values. The number of channels is not known before.
    std::span<value_channel> room;
    std::span<std::byte> free;
    std::optional<channel_table> table;
    for (std::size_t capacity = 16;; capacity *= 2) {
        free = work;
        room = take_channels(free, capacity);
        if (room.empty()) return std::unexpected(failure{errc::arena_full, 0});
        table.emplace(room);
        channel_writer counter(bit_writer({}), *table, part::count);
        m.write(counter, m.message);
        if (counter.ok()) break;
        if (counter.error().code != errc::arena_full) return std::unexpected(counter.error());
    }
    const auto write = [&](bit_writer& to, part what, std::uint16_t channel) {
        channel_writer next(to, *table, what);
        next.wanted = channel;
        m.write(next, m.message);
        to = next;
    };

    std::span<std::uint16_t> latest;
    std::span<std::uint8_t> plain;
    std::size_t size = w.bytes_written();
    if (is_compressed) {
        arena scratch(free);
        constexpr std::size_t entries = 1024;
        auto* const first = static_cast<std::uint16_t*>(scratch.allocate(entries * sizeof(std::uint16_t), alignof(std::uint16_t)));
        if (first == nullptr) return std::unexpected(failure{errc::arena_full, 0});
        std::uninitialized_fill_n(first, entries, std::uint16_t{0});
        latest = {first, entries};
        plain = {reinterpret_cast<std::uint8_t*>(scratch.tail().data()), scratch.tail().size()};
        w = bit_writer(plain);
        w.align_to_bytes();
    }
    /// Everything since the last time belongs together.
    const auto end_stream = [&] {
        if (!w.ok()) return failure{is_compressed && w.error().code == errc::output_full ? errc::arena_full : w.error().code, w.error().bit};
        if (!is_compressed || w.bytes_written() == 0) return failure{};
        const auto added = deflate_into(plain.first(w.bytes_written()), out.subspan(size), latest);
        if (!added) return failure{errc::output_full, w.bits_written()};
        size += *added;
        w = bit_writer(plain);
        w.align_to_bytes();
        return failure{};
    };

    write(w, part::events, 0);
    if (table->is_split()) {
        if (const auto f = end_stream(); f.code != errc::none) return std::unexpected(f);
    }
    for (const auto& c : table->all()) {
        if (w.ok() && table->is_small(c)) write(w, part::one_channel, c.id);
    }
    if (const auto f = end_stream(); f.code != errc::none) return std::unexpected(f);
    for (const auto& c : table->all()) {
        if (table->is_small(c)) continue;
        write(w, part::one_channel, c.id);
        if (const auto f = end_stream(); f.code != errc::none) return std::unexpected(f);
    }
    return is_compressed ? size : w.bytes_written();
}

/// Decompressed data at the start of some memory. The rest is free.
struct inflated {
    std::span<std::byte> room;
    std::size_t size = 0;
    std::size_t start = 0;  // of the current stream

    std::span<const std::uint8_t> bytes() const { return {reinterpret_cast<const std::uint8_t*>(room.data()), size}; }
    bool push(std::uint8_t byte) {
        if (size == room.size()) return false;
        room[size++] = static_cast<std::byte>(byte);
        return true;
    }
    bool repeat(std::size_t distance, std::size_t length) {
        if (distance > size - start) return false;
        while (length-- > 0) {
            if (!push(std::to_integer<std::uint8_t>(room[size - distance]))) return false;
        }
        return true;
    }
};

/// `start` is the size of the header.
inline failure decode_channels(std::span<const std::uint8_t> in, std::size_t start, arena& memory, any_place m, bool is_compressed) {
    // The memory has the decompressed data at the start, the channels at the end, and between them
    // what the message needs. The last time, the data moves out of the way, as the message stays.
    const auto all = memory.tail();
    auto rest = in.subspan(start);
    inflated plain{all};
    std::size_t next = is_compressed ? 0 : start;  // what comes before that has been read
    const auto begin = next;
    const auto data = [&] { return is_compressed ? plain.bytes() : in; };
    /// If all has been read, there may be another stream. Empty ones mean nothing.
    const auto open_stream = [&]() -> failure {
        while (is_compressed && next == plain.size && !rest.empty()) {
            plain.start = plain.size;
            const auto size = inflate_into(rest, plain);
            if (!size) return {plain.size == plain.room.size() ? errc::arena_full : errc::damaged_compression, plain.size * 8};
            rest = rest.subspan(*size);
        }
        // Otherwise the previous one had more than belongs into it.
        return {next == plain.size || next == plain.start || !is_compressed ? errc::none : errc::trailing_data, next * 8};
    };
    if (const auto f = open_stream(); f.code != errc::none) return f;

    std::optional<channel_table> table;
    std::span<std::byte> free;
    const auto read = [&](arena& to, part what, const value_channel& wanted) {
        channel_decoder d(data(), to, *table, what);
        d.move_to(begin);
        d.align_to_bytes();
        d.wanted = wanted.id;
        d.left = wanted.count;
        m.read(d, m.message);
        if (what == part::count) next = d.bytes_read();
        return what == part::one_channel && d.left == 0 ? failure{} : d.error();
    };
    for (std::size_t capacity = 16;; capacity *= 2) {
        free = all.subspan(plain.size);
        const auto room = take_channels(free, capacity);
        if (room.empty()) return {errc::arena_full, 0};
        table.emplace(room);
        arena scratch(free);
        const auto f = read(scratch, part::count, {});
        if (f.code == errc::none) break;
        if (f.code != errc::arena_full || table->all().size() < capacity) return f;
    }
    const auto channels_at = static_cast<std::size_t>(free.data() + free.size() - all.data());

    plain.room = all.first(channels_at);
    for (const bool is_small : {true, false}) {
        bool is_new = is_small ? table->is_split() : true;  // the stream
        for (auto& c : table->all()) {
            if (table->is_small(c) != is_small) continue;
            if (is_new) {
                if (const auto f = open_stream(); f.code != errc::none) return f;
            }
            is_new = !is_small;
            const auto from = c.position = next;
            arena scratch(all.first(channels_at).subspan(plain.size));
            if (const auto f = read(scratch, part::one_channel, c); f.code != errc::none) return f;
            next = std::exchange(c.position, from);
        }
    }
    if (next != data().size() || (is_compressed && !rest.empty())) return {errc::trailing_data, next * 8};

    if (is_compressed) {
        const auto place = all.first(channels_at).last(plain.size);
        if (plain.size > 0) std::memmove(place.data(), all.data(), plain.size);
        plain.room = place;
    }
    arena last(all.first(channels_at - (is_compressed ? plain.size : 0)));
    const auto f = read(last, part::everything, {});
    if (f.code == errc::none) memory.commit(last.used());
    return f;
}

}  // namespace detail

/// Encodes a message into `out` and returns the number of bytes used. `work` is only used meanwhile:
/// 2 KB, the size of the message with the option pre-compress instead of compress, and a table with 16
/// bytes for every kind of element or attribute that has a value. The table has room for 16 kinds, or
/// 32, or 64 and so on. With pre-compress, only the table.
template <class Schema, class Message>
    requires(detail::index_in<Message, typename Schema::message>::found && detail::is_grouped<Schema>)
std::expected<std::size_t, failure> encode(const Message& message, std::span<std::uint8_t> out, arena& work) {
    bit_writer w(out);
    detail::visit_header<Schema>([&](std::uint8_t byte, unsigned count) { w.bits(byte, count); });
    const auto write = [](detail::channel_writer& to, const void* m) {
        detail::encode_body<Schema>(to, *static_cast<const Message*>(m));
    };
    return detail::encode_channels(w, out, {&message, write}, work.tail(), Schema::is_compressed);
}

/// Decodes a message. Strings, binary values and lists in the result point into `memory`, which must
/// also have room for the decompressed data and the table meanwhile, as for encode(). The size of the
/// memory limits how much time a malicious message can take: it is gone through once for each kind.
template <class Schema>
    requires(detail::is_grouped<Schema>)
std::expected<typename Schema::message, failure> decode(std::span<const std::uint8_t> in, arena& memory) {
    bit_reader r(in);
    detail::visit_header<Schema>([&](std::uint8_t byte, unsigned count) {
        if (r.bits(count) != byte) r.fail(errc::bad_header);
    });
    if (!r.ok()) return std::unexpected(r.error());
    std::expected<typename Schema::message, failure> out;
    const auto read = [](detail::channel_decoder& from, void* m) {
        detail::decode_body<Schema>(from, *static_cast<typename Schema::message*>(m));
    };
    const auto f = detail::decode_channels(in, r.bytes_read(), memory, {&*out, read}, Schema::is_compressed);
    if (f.code != errc::none) out = std::unexpected(f);
    return out;
}

}  // namespace mexido
