#include "compression/deflate.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

#include "mexido/engine/deflate.hpp"

namespace mexido {
namespace {

using detail::code_length_order;
using detail::end_of_block;
using detail::match_distances;
using detail::match_lengths;
using detail::max_match;
using detail::min_match;
using detail::symbol_of;
constexpr unsigned max_code = detail::max_code_bits;
constexpr std::size_t window = detail::max_distance;

/// The bits of each code, for the codes that need no description in the stream.
constexpr auto fixed_literals = [] {
    std::array<std::uint8_t, 288> out{};
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = detail::fixed_literal_bits(i);
    return out;
}();
constexpr auto fixed_distances = [] {
    std::array<std::uint8_t, 30> out{};
    out.fill(detail::fixed_distance_bits);
    return out;
}();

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
        const auto length = symbol_of(match_lengths, t.length), distance = symbol_of(match_distances, t.distance);
        ++literal_counts[257 + length];
        ++distance_counts[distance];
        extra += match_lengths[length].extra + match_distances[distance].extra;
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
    std::size_t length_count = code_length_order.size();
    while (length_count > 4 && run_table.bits[code_length_order[length_count - 1]] == 0) --length_count;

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
        for (std::size_t i = 0; i < length_count; ++i) out.bits(run_table.bits[code_length_order[i]], 3);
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
        const auto length = symbol_of(match_lengths, t.length), distance = symbol_of(match_distances, t.distance);
        literal_table.write(out, 257 + length);
        out.bits(static_cast<std::uint32_t>(t.length - match_lengths[length].base), match_lengths[length].extra);
        distance_table.write(out, distance);
        out.bits(static_cast<std::uint32_t>(t.distance - match_distances[distance].base), match_distances[distance].extra);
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
    struct {
        std::vector<std::uint8_t>& bytes;
        std::size_t start, end;

        bool push(std::uint8_t byte) {
            if (bytes.size() == end) return false;
            bytes.push_back(byte);
            return true;
        }
        bool repeat(std::size_t distance, std::size_t length) {
            if (distance > bytes.size() - start || length > end - bytes.size()) return false;
            for (std::size_t i = 0; i < length; ++i) bytes.push_back(bytes[bytes.size() - distance]);
            return true;
        }
    } to{out, out.size(), out.size() + std::min(limit, out.max_size() - out.size())};
    return detail::inflate_into(in, to);
}

}  // namespace mexido
