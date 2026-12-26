#pragma once

// The DEFLATE format (RFC 1951), which compressed EXI uses, without a heap. Compressing favours
// little code and memory over size; src/compression/deflate.hpp does it better, on a computer.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace mexido::detail {

inline constexpr unsigned max_code_bits = 15;
inline constexpr std::size_t end_of_block = 256;
inline constexpr std::size_t min_match = 3, max_match = 258, max_distance = 32768;

/// What a symbol for a length or distance stands for: the base, plus a number with some extra bits.
struct symbol_range {
    std::uint16_t base;
    std::uint8_t extra;
};
inline constexpr std::array<symbol_range, 29> match_lengths{{
    {3, 0},  {4, 0},  {5, 0},  {6, 0},  {7, 0},  {8, 0},  {9, 0},  {10, 0},  {11, 1},  {13, 1},  {15, 1},  {17, 1},  {19, 2},  {23, 2}, {27, 2},
    {31, 2}, {35, 3}, {43, 3}, {51, 3}, {59, 3}, {67, 4}, {83, 4}, {99, 4}, {115, 4}, {131, 5}, {163, 5}, {195, 5}, {227, 5}, {258, 0}}};
inline constexpr std::array<symbol_range, 30> match_distances{{
    {1, 0},   {2, 0},   {3, 0},   {4, 0},   {5, 1},    {7, 1},    {9, 2},    {13, 2},   {17, 3},    {25, 3},
    {33, 4},  {49, 4},  {65, 5},  {97, 5},  {129, 6},  {193, 6},  {257, 7},  {385, 7},  {513, 8},   {769, 8},
    {1025, 9}, {1537, 9}, {2049, 10}, {3073, 10}, {4097, 11}, {6145, 11}, {8193, 12}, {12289, 12}, {16385, 13}, {24577, 13}}};
/// The order in which the lengths of the codes for code lengths are stored.
inline constexpr std::array<std::uint8_t, 19> code_length_order{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/// The symbol for a length or distance.
constexpr std::size_t symbol_of(std::span<const symbol_range> ranges, std::size_t value) {
    std::size_t i = ranges.size() - 1;
    while (ranges[i].base > value) --i;
    return i;
}

/// The bits of the codes that need no description in the stream.
constexpr std::uint8_t fixed_literal_bits(std::size_t symbol) {
    return symbol < 144 ? 8 : symbol < 256 ? 9 : symbol < 280 ? 7 : 8;
}
inline constexpr unsigned fixed_distance_bits = 5;

// --- decompressing -----------------------------------------------------------

/// The lowest bit of a byte comes first here, unlike in the rest of EXI.
class deflate_input {
public:
    explicit deflate_input(std::span<const std::uint8_t> in) : in_(in) {}

    bool ok() const { return ok_; }
    void fail() { ok_ = false; }
    std::size_t bytes() const { return (position_ + 7) / 8; }
    void align() { position_ = (position_ + 7) / 8 * 8; }

    /// Returns 0 behind the end.
    std::uint32_t bits(unsigned count) {
        if (count > in_.size() * 8 - position_) ok_ = false;
        if (!ok_) return 0;
        std::uint32_t out = 0;
        for (unsigned i = 0; i < count; ++i, ++position_) {
            out |= static_cast<std::uint32_t>(in_[position_ / 8] >> position_ % 8 & 1) << i;
        }
        return out;
    }

private:
    std::span<const std::uint8_t> in_;
    std::size_t position_ = 0;  // never behind the end
    bool ok_ = true;
};

/// Codes of the same length are consecutive numbers, in the order of their symbols. There may be up
/// to 288 symbols.
class decoding_table {
public:
    explicit decoding_table(std::span<const std::uint8_t> bits) {
        for (const auto n : bits) ++counts_[n];
        counts_[0] = 0;
        std::array<std::uint16_t, max_code_bits + 2> first{};
        for (unsigned n = 1; n <= max_code_bits; ++n) {
            unused_ = unused_ * 2 - counts_[n];
            first[n + 1] = static_cast<std::uint16_t>(first[n] + counts_[n]);
        }
        size_ = first[max_code_bits + 1];
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits[i] != 0) symbols_[first[bits[i]]++] = static_cast<std::uint16_t>(i);
        }
    }

    /// Whether every sequence of bits is a code. A single code of one bit is fine too.
    bool is_valid() const { return unused_ == 0 || (size_ == 1 && counts_[1] == 1); }
    bool is_empty() const { return size_ == 0; }

    std::size_t read(deflate_input& in) const {
        std::int32_t code = 0, first = 0, index = 0;
        for (unsigned n = 1; n <= max_code_bits && in.ok(); ++n) {
            code |= static_cast<std::int32_t>(in.bits(1));
            const std::int32_t count = counts_[n];
            if (code - first < count) return in.ok() ? symbols_[static_cast<std::size_t>(index + code - first)] : 0;
            index += count;
            first = (first + count) * 2;
            code *= 2;
        }
        in.fail();
        return 0;
    }

private:
    std::array<std::uint16_t, max_code_bits + 1> counts_{};
    std::array<std::uint16_t, 288> symbols_{};
    std::size_t size_ = 0;
    std::int32_t unused_ = 1;  // codes of the maximum length. Negative: too many
};

/// The code lengths of literals, and behind them those of distances.
struct code_description {
    std::array<std::uint8_t, 320> bits{};
    std::size_t literals = 0, distances = 0;
};

inline bool read_description(deflate_input& in, code_description& out) {
    out.literals = in.bits(5) + 257;
    out.distances = in.bits(5) + 1;
    const std::size_t length_count = in.bits(4) + 4, count = out.literals + out.distances;
    std::array<std::uint8_t, 19> code_bits{};
    for (std::size_t i = 0; i < length_count; ++i) code_bits[code_length_order[i]] = static_cast<std::uint8_t>(in.bits(3));
    const decoding_table codes(code_bits);
    if (!in.ok() || !codes.is_valid() || out.literals > 286 || out.distances > 30) return false;
    for (std::size_t size = 0; size < count;) {
        const auto symbol = codes.read(in);
        if (symbol == 16 && size == 0) return false;
        const auto value = symbol < 16 ? static_cast<std::uint8_t>(symbol) : symbol == 16 ? out.bits[size - 1] : std::uint8_t{0};
        const std::size_t times = symbol < 16 ? 1 : symbol == 16 ? 3 + in.bits(2) : symbol == 17 ? 3 + in.bits(3) : 11 + in.bits(7);
        if (!in.ok() || times > count - size) return false;
        for (std::size_t i = 0; i < times; ++i) out.bits[size++] = value;
    }
    return out.bits[end_of_block] != 0;
}

/// Decompresses one block after its description. `out` needs `bool push(std::uint8_t)` and
/// `bool repeat(std::size_t distance, std::size_t length)`, which return false if that cannot be done.
template <class Output>
bool inflate_block(deflate_input& in, const code_description& codes, Output& out) {
    const std::span all(codes.bits);
    const decoding_table literals(all.first(codes.literals)), distances(all.subspan(codes.literals, codes.distances));
    if (!literals.is_valid() || !(distances.is_valid() || distances.is_empty())) return false;
    for (;;) {
        const auto symbol = literals.read(in);
        if (!in.ok()) return false;
        if (symbol == end_of_block) return true;
        if (symbol < end_of_block) {
            if (!out.push(static_cast<std::uint8_t>(symbol))) return false;
            continue;
        }
        if (symbol - 257 >= match_lengths.size()) return false;
        const std::size_t length = match_lengths[symbol - 257].base + in.bits(match_lengths[symbol - 257].extra);
        const auto which = distances.read(in);
        if (!in.ok() || which >= match_distances.size()) return false;
        const std::size_t distance = match_distances[which].base + in.bits(match_distances[which].extra);
        if (!in.ok() || !out.repeat(distance, length)) return false;
    }
}

/// Decompresses the stream that `in` starts with, and returns its size there, or null if it is damaged
/// or `out` does not take any more.
template <class Output>
std::optional<std::size_t> inflate_into(std::span<const std::uint8_t> in, Output& out) {
    deflate_input bits(in);
    for (bool is_last = false; !is_last;) {
        is_last = bits.bits(1) != 0;
        const auto kind = bits.bits(2);
        if (!bits.ok() || kind == 3) return std::nullopt;
        if (kind == 0) {
            bits.align();
            const auto size = bits.bits(16);
            if ((bits.bits(16) ^ 0xffff) != size) return std::nullopt;
            for (std::uint32_t i = 0; i < size; ++i) {
                const auto byte = static_cast<std::uint8_t>(bits.bits(8));
                if (!bits.ok() || !out.push(byte)) return std::nullopt;
            }
            if (!bits.ok()) return std::nullopt;
            continue;
        }
        code_description codes;
        if (kind == 1) {
            codes.literals = 288;
            codes.distances = 32;  // the last two are never used
            for (std::size_t i = 0; i < codes.bits.size(); ++i) codes.bits[i] = i < 288 ? fixed_literal_bits(i) : fixed_distance_bits;
        } else if (!read_description(bits, codes)) {
            return std::nullopt;
        }
        if (!inflate_block(bits, codes, out)) return std::nullopt;
    }
    return bits.bytes();
}

// --- compressing -------------------------------------------------------------

class deflate_output {
public:
    explicit deflate_output(std::span<std::uint8_t> out) : out_(out) {}

    void bits(std::uint32_t value, unsigned count) {
        pending_ |= value << used_;  // up to 7 + 16 bits
        for (used_ += count; used_ >= 8; used_ -= 8, pending_ >>= 8) {
            if (size_ < out_.size()) out_[size_] = static_cast<std::uint8_t>(pending_);
            ++size_;
        }
    }
    /// The first bit of a code is its highest.
    void code(std::uint32_t value, unsigned count) {
        while (count-- > 0) bits(value >> count & 1, 1);
    }
    void literal(std::size_t symbol) {
        const auto base = symbol < 144 ? 0x30 : symbol < 256 ? 0x190 - 144 : symbol < 280 ? -256 : 0xc0 - 280;
        code(static_cast<std::uint32_t>(static_cast<int>(symbol) + base), fixed_literal_bits(symbol));
    }
    void align() { bits(0, (8 - used_) % 8); }

    /// May be more than there was room for.
    std::size_t size() const { return size_; }

private:
    std::span<std::uint8_t> out_;
    std::size_t size_ = 0;
    std::uint32_t pending_ = 0;
    unsigned used_ = 0;
};

/// Compresses with the codes that need no description, or stores what does not get shorter. Returns
/// the size, or null if `out` is too small. `latest` is for finding repetitions; its size must be a
/// power of two.
inline std::optional<std::size_t> deflate_into(std::span<const std::uint8_t> in, std::span<std::uint8_t> out,
                                               std::span<std::uint16_t> latest) {
    // Positions without their higher bits. A wrong one does no harm: the bytes are compared.
    std::ranges::fill(latest, std::uint16_t{0});
    deflate_output bits(out);
    bits.bits(1 | 1 << 1, 3);
    for (std::size_t at = 0; at < in.size();) {
        std::size_t length = 0, distance = 0;
        const auto add = [&](std::size_t i) {
            const std::uint32_t three = in[i] | std::uint32_t{in[i + 1]} << 8 | std::uint32_t{in[i + 2]} << 16;
            return std::exchange(latest[(three * 2654435761u >> 16) % latest.size()], static_cast<std::uint16_t>(i));
        };
        if (in.size() - at >= min_match) {
            distance = static_cast<std::uint16_t>(at - add(at));
            if (distance > 0 && distance <= std::min(at, max_distance)) {
                const auto most = std::min(max_match, in.size() - at);
                while (length < most && in[at + length] == in[at + length - distance]) ++length;
            }
        }
        if (length < min_match) {
            bits.literal(in[at++]);
            continue;
        }
        const auto l = symbol_of(match_lengths, length), d = symbol_of(match_distances, distance);
        bits.literal(257 + l);
        bits.bits(static_cast<std::uint32_t>(length - match_lengths[l].base), match_lengths[l].extra);
        bits.code(static_cast<std::uint32_t>(d), fixed_distance_bits);
        bits.bits(static_cast<std::uint32_t>(distance - match_distances[d].base), match_distances[d].extra);
        for (const auto end = at + length; ++at < end;) {
            if (in.size() - at >= min_match) add(at);
        }
    }
    bits.literal(end_of_block);
    bits.align();

    constexpr std::size_t most = 0xffff;
    const std::size_t stored = in.size() + (in.size() + most - 1) / most * 5;
    if (bits.size() <= stored || in.empty()) return bits.size() <= out.size() ? std::optional(bits.size()) : std::nullopt;
    if (stored > out.size()) return std::nullopt;
    deflate_output raw(out);
    while (!in.empty()) {
        const auto part = in.first(std::min(in.size(), most));
        in = in.subspan(part.size());
        raw.bits(in.empty(), 8);
        raw.bits(static_cast<std::uint32_t>(part.size()), 16);
        raw.bits(static_cast<std::uint32_t>(part.size() ^ most), 16);
        for (const auto byte : part) raw.bits(byte, 8);
    }
    return raw.size();
}

}  // namespace mexido::detail
