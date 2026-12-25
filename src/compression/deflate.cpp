#include "compression/deflate.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace mexido {
namespace {

constexpr unsigned max_code = 15;  // bits of a code
constexpr std::size_t end_of_block = 256;
constexpr std::size_t min_match = 3, max_match = 258, window = 32768;

/// What a symbol for a length or distance stands for: the base, plus a number with some extra bits.
struct range {
    std::uint16_t base;
    std::uint8_t extra;
};
constexpr std::array<range, 29> lengths{{{3, 0},  {4, 0},  {5, 0},  {6, 0},  {7, 0},  {8, 0},  {9, 0},   {10, 0},
                                         {11, 1}, {13, 1}, {15, 1}, {17, 1}, {19, 2}, {23, 2}, {27, 2},  {31, 2},
                                         {35, 3}, {43, 3}, {51, 3}, {59, 3}, {67, 4}, {83, 4}, {99, 4},  {115, 4},
                                         {131, 5}, {163, 5}, {195, 5}, {227, 5}, {258, 0}}};
constexpr std::array<range, 30> distances{{{1, 0},     {2, 0},     {3, 0},      {4, 0},      {5, 1},     {7, 1},
                                           {9, 2},     {13, 2},    {17, 3},     {25, 3},     {33, 4},    {49, 4},
                                           {65, 5},    {97, 5},    {129, 6},    {193, 6},    {257, 7},   {385, 7},
                                           {513, 8},   {769, 8},   {1025, 9},   {1537, 9},   {2049, 10}, {3073, 10},
                                           {4097, 11}, {6145, 11}, {8193, 12},  {12289, 12}, {16385, 13}, {24577, 13}}};
/// The order in which the lengths of the codes for code lengths are stored.
constexpr std::array<std::uint8_t, 19> length_order{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/// The bits of each code, for the codes that need no description in the stream.
constexpr auto fixed_literals = [] {
    std::array<std::uint8_t, 288> out{};
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
    return out;
}();
constexpr auto fixed_distances = [] {
    std::array<std::uint8_t, 30> out{};
    out.fill(5);
    return out;
}();

// --- reading -----------------------------------------------------------------

class input {
public:
    explicit input(std::span<const std::uint8_t> in) : in_(in) {}

    bool ok() const { return ok_; }
    void fail() { ok_ = false; }
    std::size_t bytes() const { return (position_ + 7) / 8; }
    void align() { position_ = (position_ + 7) / 8 * 8; }

    /// The lowest bit comes first. Returns 0 behind the end.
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

/// Codes of the same length are consecutive numbers, in the order of their symbols.
class decoding_table {
public:
    explicit decoding_table(std::span<const std::uint8_t> bits) {
        for (const auto n : bits) ++counts_[n];
        counts_[0] = 0;
        std::array<std::uint16_t, max_code + 2> first{};
        for (unsigned n = 1; n <= max_code; ++n) {
            unused_ = unused_ * 2 - counts_[n];
            first[n + 1] = static_cast<std::uint16_t>(first[n] + counts_[n]);
        }
        symbols_.resize(first[max_code + 1]);
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits[i] != 0) symbols_[first[bits[i]]++] = static_cast<std::uint16_t>(i);
        }
    }

    /// Whether every sequence of bits is a code. A single code of one bit is fine too.
    bool is_valid() const { return unused_ == 0 || (symbols_.size() == 1 && counts_[1] == 1); }
    bool is_empty() const { return symbols_.empty(); }

    std::size_t read(input& in) const {
        std::int32_t code = 0, first = 0, index = 0;
        for (unsigned n = 1; n <= max_code && in.ok(); ++n) {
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
    std::array<std::uint16_t, max_code + 1> counts_{};
    std::vector<std::uint16_t> symbols_{};
    std::int32_t unused_ = 1;  // codes of the maximum length. Negative: too many
};

/// Reads the two tables that a block starts with.
std::optional<std::pair<decoding_table, decoding_table>> read_tables(input& in) {
    const std::size_t literal_count = in.bits(5) + 257, distance_count = in.bits(5) + 1, length_count = in.bits(4) + 4;
    std::array<std::uint8_t, 19> code_bits{};
    for (std::size_t i = 0; i < length_count; ++i) code_bits[length_order[i]] = static_cast<std::uint8_t>(in.bits(3));
    const decoding_table codes(code_bits);
    if (!in.ok() || !codes.is_valid() || literal_count > 286 || distance_count > 30) return std::nullopt;
    std::vector<std::uint8_t> bits;
    while (in.ok() && bits.size() < literal_count + distance_count) {
        const auto symbol = codes.read(in);
        if (symbol < 16) {
            bits.push_back(static_cast<std::uint8_t>(symbol));
            continue;
        }
        if (symbol == 16 && bits.empty()) return std::nullopt;
        const auto repeated = symbol == 16 ? bits.back() : std::uint8_t{0};
        bits.insert(bits.end(), symbol == 16 ? 3 + in.bits(2) : symbol == 17 ? 3 + in.bits(3) : 11 + in.bits(7), repeated);
    }
    if (!in.ok() || bits.size() != literal_count + distance_count || bits[end_of_block] == 0) return std::nullopt;
    const std::span all(bits);
    std::pair out{decoding_table(all.first(literal_count)), decoding_table(all.subspan(literal_count))};
    if (!out.first.is_valid() || !(out.second.is_valid() || out.second.is_empty())) return std::nullopt;
    return out;
}

// --- writing -----------------------------------------------------------------

class output {
public:
    explicit output(std::vector<std::uint8_t>& out) : out_(out) {}

    void bits(std::uint32_t value, unsigned count) {
        pending_ |= static_cast<std::uint64_t>(value) << used_;
        for (used_ += count; used_ >= 8; used_ -= 8, pending_ >>= 8) out_.push_back(static_cast<std::uint8_t>(pending_));
    }
    void align() { bits(0, (8 - used_) % 8); }

private:
    std::vector<std::uint8_t>& out_;
    std::uint64_t pending_ = 0;
    unsigned used_ = 0;
};

struct encoding_table {
    std::vector<std::uint8_t> bits;
    std::vector<std::uint16_t> codes{};  // the first bit to send is the lowest

    explicit encoding_table(std::vector<std::uint8_t> all) : bits(std::move(all)), codes(bits.size()) {
        std::array<std::uint32_t, max_code + 1> next{};  // the next code of each length
        for (unsigned n = 1; n < max_code; ++n) {
            next[n + 1] = (next[n] + static_cast<std::uint32_t>(std::ranges::count(bits, n))) * 2;
        }
        for (std::size_t i = 0; i < bits.size(); ++i) {
            if (bits[i] == 0) continue;
            const auto code = next[bits[i]]++;
            for (unsigned b = 0; b < bits[i]; ++b) {
                codes[i] = static_cast<std::uint16_t>(codes[i] | (code >> b & 1) << (bits[i] - 1 - b));
            }
        }
    }
    void write(output& out, std::size_t symbol) const { out.bits(codes[symbol], bits[symbol]); }
};

/// Huffman's algorithm. At least two symbols get a code, as some decoders want.
std::vector<std::uint8_t> code_lengths(std::vector<std::uint32_t> counts, unsigned limit) {
    for (std::size_t i = 0; std::ranges::count(counts, 0u) > std::ssize(counts) - 2; ++i) counts[i] = std::max(counts[i], 1u);
    for (;;) {
        std::vector<std::size_t> parents(counts.size());
        using node = std::pair<std::uint64_t, std::size_t>;
        std::priority_queue<node, std::vector<node>, std::greater<>> open;
        for (std::size_t i = 0; i < counts.size(); ++i) {
            if (counts[i] != 0) open.emplace(counts[i], i);
        }
        while (open.size() > 1) {
            const auto a = open.top();
            open.pop();
            const auto b = open.top();
            open.pop();
            parents[a.second] = parents[b.second] = parents.size();
            open.emplace(a.first + b.first, parents.size());
            parents.push_back(0);
        }
        std::vector<std::size_t> depths(parents.size());  // parents come after their children
        for (std::size_t i = parents.size() - 1; i-- > 0;) {
            if (parents[i] != 0) depths[i] = depths[parents[i]] + 1;
        }
        depths.resize(counts.size());
        if (std::ranges::max(depths) <= limit) return {depths.begin(), depths.end()};
        for (auto& n : counts) n = (n + 1) / 2;  // flatter, so the tree gets lower
    }
}

/// A byte, or `length` bytes that occurred `distance` before.
struct token {
    std::uint16_t length;  // or the byte
    std::uint16_t distance;
};

std::size_t symbol_of(std::span<const range> ranges, std::size_t value) {
    return static_cast<std::size_t>(std::ranges::upper_bound(ranges, value, {}, &range::base) - ranges.begin()) - 1;
}

/// How the code lengths themselves are written: symbols, and the extra bits of 16, 17 and 18.
struct run {
    std::uint8_t symbol;
    std::uint8_t extra;
    std::uint8_t extra_bits;
};
std::vector<run> runs_of(std::span<const std::uint8_t> bits) {
    std::vector<run> out;
    for (std::size_t i = 0; i < bits.size();) {
        std::size_t n = 1;
        while (i + n < bits.size() && bits[i + n] == bits[i]) ++n;
        i += n;
        const auto value = bits[i - 1];
        if (value != 0) {
            out.push_back({value, 0, 0});
            --n;
        }
        while (n > 0) {
            const auto most = value != 0 ? 6u : n > 10 ? 138u : 10u;
            const auto take = std::min<std::size_t>(n, most);
            if (take < 3) {
                out.push_back({value, 0, 0});
                --n;
                continue;
            }
            if (value != 0) out.push_back({16, static_cast<std::uint8_t>(take - 3), 2});
            else if (take <= 10) out.push_back({17, static_cast<std::uint8_t>(take - 3), 3});
            else out.push_back({18, static_cast<std::uint8_t>(take - 11), 7});
            n -= take;
        }
    }
    return out;
}

void write_block(output& out, std::span<const token> tokens, std::span<const std::uint8_t> raw, bool is_last) {
    std::vector<std::uint32_t> literal_counts(286), distance_counts(30);
    std::size_t extra = 0;
    literal_counts[end_of_block] = 1;
    for (const auto& t : tokens) {
        if (t.distance == 0) {
            ++literal_counts[t.length];
            continue;
        }
        const auto length = symbol_of(lengths, t.length), distance = symbol_of(distances, t.distance);
        ++literal_counts[257 + length];
        ++distance_counts[distance];
        extra += lengths[length].extra + distances[distance].extra;
    }
    const auto size = [&](const auto& literal_bits, const auto& distance_bits) {
        auto sum = extra;
        for (std::size_t i = 0; i < literal_counts.size(); ++i) sum += std::size_t{literal_counts[i]} * literal_bits[i];
        for (std::size_t i = 0; i < distance_counts.size(); ++i) sum += std::size_t{distance_counts[i]} * distance_bits[i];
        return sum;
    };

    auto literal_bits = code_lengths(literal_counts, max_code), distance_bits = code_lengths(distance_counts, max_code);
    const auto used = [](const std::vector<std::uint8_t>& bits, std::size_t least) {
        auto n = bits.size();
        while (n > least && bits[n - 1] == 0) --n;
        return n;
    };
    const auto literal_count = used(literal_bits, 257), distance_count = used(distance_bits, 1);
    std::vector<std::uint8_t> both(literal_bits.begin(), literal_bits.begin() + static_cast<std::ptrdiff_t>(literal_count));
    both.insert(both.end(), distance_bits.begin(), distance_bits.begin() + static_cast<std::ptrdiff_t>(distance_count));
    const auto runs = runs_of(both);
    std::vector<std::uint32_t> run_counts(19);
    for (const auto& r : runs) ++run_counts[r.symbol];
    const encoding_table run_table(code_lengths(run_counts, 7));
    std::size_t length_count = length_order.size();
    while (length_count > 4 && run_table.bits[length_order[length_count - 1]] == 0) --length_count;

    auto dynamic_size = 14 + 3 * length_count + size(literal_bits, distance_bits);
    for (const auto& r : runs) dynamic_size += run_table.bits[r.symbol] + std::size_t{r.extra_bits};
    const auto fixed_size = size(fixed_literals, fixed_distances);
    const auto stored_size = raw.size() * 8 + (raw.size() / 0xffff + 1) * 40;

    if (stored_size < std::min(fixed_size, dynamic_size)) {
        do {
            const auto part = raw.first(std::min<std::size_t>(raw.size(), 0xffff));
            raw = raw.subspan(part.size());
            out.bits(is_last && raw.empty(), 3);
            out.align();
            out.bits(static_cast<std::uint32_t>(part.size()), 16);
            out.bits(static_cast<std::uint32_t>(part.size() ^ 0xffff), 16);
            for (const auto byte : part) out.bits(byte, 8);
        } while (!raw.empty());
        return;
    }
    const bool is_fixed = fixed_size <= dynamic_size;
    out.bits(is_last, 1);
    out.bits(is_fixed ? 1 : 2, 2);
    if (is_fixed) {
        literal_bits.assign(fixed_literals.begin(), fixed_literals.end());
        distance_bits.assign(fixed_distances.begin(), fixed_distances.end());
    } else {
        out.bits(static_cast<std::uint32_t>(literal_count - 257), 5);
        out.bits(static_cast<std::uint32_t>(distance_count - 1), 5);
        out.bits(static_cast<std::uint32_t>(length_count - 4), 4);
        for (std::size_t i = 0; i < length_count; ++i) out.bits(run_table.bits[length_order[i]], 3);
        for (const auto& r : runs) {
            run_table.write(out, r.symbol);
            out.bits(r.extra, r.extra_bits);
        }
    }
    const encoding_table literal_table(std::move(literal_bits)), distance_table(std::move(distance_bits));
    for (const auto& t : tokens) {
        if (t.distance == 0) {
            literal_table.write(out, t.length);
            continue;
        }
        const auto length = symbol_of(lengths, t.length), distance = symbol_of(distances, t.distance);
        literal_table.write(out, 257 + length);
        out.bits(static_cast<std::uint32_t>(t.length - lengths[length].base), lengths[length].extra);
        distance_table.write(out, distance);
        out.bits(static_cast<std::uint32_t>(t.distance - distances[distance].base), distances[distance].extra);
    }
    literal_table.write(out, end_of_block);
}

/// Finds earlier occurrences of the bytes at a position.
class matcher {
public:
    explicit matcher(std::span<const std::uint8_t> in) : in_(in), latest_(std::size_t{1} << hash_bits, none), before_(window, none) {}

    /// Every position must be added, in order.
    void add(std::size_t at) {
        if (at + min_match > in_.size()) return;
        auto& latest = latest_[hash(at)];
        before_[at % window] = latest;
        latest = at;
    }

    /// The longest one that is longer than `least`. `at` must not have been added yet.
    token find(std::size_t at, std::size_t least) const {
        token best{0, 0};
        const auto most = std::min(max_match, in_.size() - at);
        if (most < min_match || least >= most) return best;
        auto candidate = latest_[hash(at)];
        for (int tries = 128; tries > 0 && candidate != none && at - candidate <= window; --tries) {
            if (in_[candidate + least] == in_[at + least]) {
                std::size_t n = 0;
                while (n < most && in_[candidate + n] == in_[at + n]) ++n;
                if (n > least && n >= min_match) {
                    best = {static_cast<std::uint16_t>(n), static_cast<std::uint16_t>(at - candidate)};
                    least = n;
                    if (n == most) break;
                }
            }
            const auto next = before_[candidate % window];
            if (next != none && next >= candidate) break;  // overwritten by a later position
            candidate = next;
        }
        return best;
    }

private:
    static constexpr unsigned hash_bits = 15;
    static constexpr std::size_t none = std::numeric_limits<std::size_t>::max();

    std::size_t hash(std::size_t at) const {
        const std::uint32_t three = in_[at] | std::uint32_t{in_[at + 1]} << 8 | std::uint32_t{in_[at + 2]} << 16;
        return three * 2654435761u >> (32 - hash_bits);
    }

    std::span<const std::uint8_t> in_;
    std::vector<std::size_t> latest_;  // by hash
    std::vector<std::size_t> before_;  // the previous position with the same hash
};

}  // namespace

void deflate(std::span<const std::uint8_t> in, std::vector<std::uint8_t>& out) {
    output bits(out);
    matcher matches(in);
    std::vector<token> tokens;
    std::size_t at = 0, block = 0;
    do {
        while (at < in.size() && tokens.size() < 0x8000) {
            const auto match = matches.find(at, 0);
            matches.add(at);
            // A longer one may start at the next byte.
            if (match.distance == 0 || (at + 1 < in.size() && matches.find(at + 1, match.length).distance != 0)) {
                tokens.push_back({in[at++], 0});
                continue;
            }
            tokens.push_back(match);
            for (std::size_t i = 1; i < match.length; ++i) matches.add(at + i);
            at += match.length;
        }
        write_block(bits, tokens, in.subspan(block, at - block), at == in.size());
        tokens.clear();
        block = at;
    } while (at < in.size());
    bits.align();
}

std::optional<std::size_t> inflate(std::span<const std::uint8_t> in, std::vector<std::uint8_t>& out, std::size_t limit) {
    input bits(in);
    const auto start = out.size();
    for (bool is_last = false; !is_last;) {
        is_last = bits.bits(1) != 0;
        const auto kind = bits.bits(2);
        if (!bits.ok() || kind == 3) return std::nullopt;
        if (kind == 0) {
            bits.align();
            const auto size = bits.bits(16);
            if ((bits.bits(16) ^ 0xffff) != size || !bits.ok() || limit - (out.size() - start) < size) return std::nullopt;
            for (std::uint32_t i = 0; i < size && bits.ok(); ++i) out.push_back(static_cast<std::uint8_t>(bits.bits(8)));
            continue;
        }
        static const std::pair fixed{decoding_table(fixed_literals), [] {
                                         std::array<std::uint8_t, 32> all{};  // the last two are never used
                                         all.fill(5);
                                         return decoding_table(all);
                                     }()};
        const auto described = kind == 2 ? read_tables(bits) : std::nullopt;
        if (kind == 2 && !described) return std::nullopt;
        const auto& [literals, offsets] = kind == 2 ? *described : fixed;
        for (;;) {
            const auto symbol = literals.read(bits);
            if (!bits.ok()) return std::nullopt;
            if (symbol == end_of_block) break;
            const auto room = limit - (out.size() - start);
            if (symbol < end_of_block) {
                if (room == 0) return std::nullopt;
                out.push_back(static_cast<std::uint8_t>(symbol));
                continue;
            }
            if (symbol - 257 >= lengths.size()) return std::nullopt;
            const std::size_t length = lengths[symbol - 257].base + bits.bits(lengths[symbol - 257].extra);
            const auto which = offsets.read(bits);
            if (!bits.ok() || which >= distances.size()) return std::nullopt;
            const std::size_t distance = distances[which].base + bits.bits(distances[which].extra);
            if (!bits.ok() || distance > out.size() - start || length > room) return std::nullopt;
            for (std::size_t i = 0; i < length; ++i) out.push_back(out[out.size() - distance]);
        }
    }
    if (!bits.ok()) return std::nullopt;
    return bits.bytes();
}

}  // namespace mexido
