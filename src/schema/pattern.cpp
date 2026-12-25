// Which characters the pattern of a string allows, for EXI's restricted character sets.

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

#include "mexido/engine/codec.hpp"
#include "schema/xsd.hpp"

namespace mexido::schema {
namespace {

constexpr std::uint32_t last_character = 0x10ffff;

/// Sorted ranges that neither overlap nor touch.
using ranges = std::vector<std::pair<std::uint32_t, std::uint32_t>>;

ranges united(ranges a, const ranges& b) {
    a.insert(a.end(), b.begin(), b.end());
    std::ranges::sort(a);
    ranges out;
    for (const auto& [first, last] : a) {
        if (!out.empty() && first <= out.back().second + 1) {
            out.back().second = std::max(out.back().second, last);
        } else {
            out.emplace_back(first, last);
        }
    }
    return out;
}

ranges complement(const ranges& a) {
    ranges out;
    std::uint32_t next = 0;
    for (const auto& [first, last] : a) {
        if (first > next) out.emplace_back(next, first - 1);
        next = last + 1;
    }
    if (next <= last_character) out.emplace_back(next, last_character);
    return out;
}

/// Reads the regular expressions of XML Schema. Only the characters matter, not their order.
class reader {
public:
    explicit reader(std::string_view text) {
        for (std::uint32_t c = 0; !text.empty();) {
            if (!detail::next_character(text, c)) throw schema_error("a pattern is not valid UTF-8");
            text_.push_back(c);
        }
    }

    /// Null when the pattern has escapes for whole categories, which EXI does not follow.
    std::optional<ranges> run() {
        auto out = alternatives();
        if (at_ != text_.size()) broken();
        if (has_category_) return std::nullopt;
        return out;
    }

private:
    [[noreturn]] static void broken() { throw schema_error("a pattern is not a valid regular expression"); }

    bool at(std::uint32_t c) const { return at_ < text_.size() && text_[at_] == c; }
    bool skip(std::uint32_t c) {
        if (!at(c)) return false;
        ++at_;
        return true;
    }
    std::uint32_t next() {
        if (at_ == text_.size()) broken();
        return text_[at_++];
    }

    ranges alternatives() {
        if (++depth_ > 100) broken();
        ranges out;
        while (at_ < text_.size() && !at(')')) {
            const auto c = next();
            if (c == '(') {
                out = united(std::move(out), alternatives());
                if (!skip(')')) broken();
            } else if (c == '[') {
                out = united(std::move(out), char_class());
            } else if (c == '{') {
                while (next() != '}') {}
            } else if (c == '\\') {
                out = united(std::move(out), escape());
            } else if (c == '.') {
                out = united(std::move(out), complement({{'\n', '\n'}, {'\r', '\r'}}));
            } else if (c != '|' && c != '?' && c != '*' && c != '+') {
                out = united(std::move(out), {{c, c}});
            }
        }
        --depth_;
        return out;
    }

    ranges escape() {
        const auto c = next();
        switch (c) {
            case 'n': return {{'\n', '\n'}};
            case 'r': return {{'\r', '\r'}};
            case 't': return {{'\t', '\t'}};
            case 's': return {{'\t', '\n'}, {'\r', '\r'}, {' ', ' '}};
            case 'p':
            case 'P':
                if (next() != '{') broken();
                while (next() != '}') {}
                [[fallthrough]];
            case 'S': case 'i': case 'I': case 'c': case 'C': case 'd': case 'D': case 'w': case 'W':
                has_category_ = true;
                return {};
            default: return {{c, c}};
        }
    }

    /// After the '['.
    ranges char_class() {
        if (++depth_ > 100) broken();
        const bool negative = skip('^');
        ranges out;
        for (bool first = true;; first = false) {
            if (!first && skip(']')) break;
            if (!first && at('-') && at_ + 1 < text_.size() && text_[at_ + 1] == '[') {  // [a-z-[aeiou]]
                at_ += 2;
                const auto removed = char_class();
                if (!skip(']')) broken();
                if (negative) out = complement(out);
                --depth_;
                return complement(united(complement(out), removed));
            }
            const auto one = [&]() -> ranges {
                const auto c = next();
                return c == '\\' ? escape() : ranges{{c, c}};
            };
            auto from = one();
            const bool single = from.size() == 1 && from[0].first == from[0].second;
            if (single && at('-') && at_ + 1 < text_.size() && text_[at_ + 1] != ']' && text_[at_ + 1] != '[') {
                ++at_;
                const auto to = one();
                if (to.size() != 1 || to[0].first < from[0].first) broken();
                from[0].second = to[0].second;
            }
            out = united(std::move(out), from);
        }
        --depth_;
        return negative ? complement(out) : out;
    }

    std::vector<std::uint32_t> text_;
    std::size_t at_ = 0;
    int depth_ = 0;
    bool has_category_ = false;
};

}  // namespace

std::vector<std::uint32_t> characters_of(const std::vector<std::string>& patterns) {
    ranges all;
    for (const auto& pattern : patterns) {
        const auto some = reader(pattern).run();
        if (!some) return {};
        all = united(std::move(all), *some);
    }
    std::vector<std::uint32_t> out;
    for (const auto& [first, last] : all) {
        if (last > 0xffff || last - first >= 256) return {};
        for (auto c = first; c <= last; ++c) out.push_back(c);
    }
    return out.size() < 256 ? out : std::vector<std::uint32_t>{};
}

}  // namespace mexido::schema
