#pragma once

// Strings of the content, which EXI can number (7.3.3): what occurred before, first within the same
// element or attribute and then anywhere, is replaced by a short number.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "mexido/engine/codec.hpp"
#include "schema/grammar.hpp"
#include "schema/xsd.hpp"
#include "values/text.hpp"

namespace mexido {

class strings {
public:
    /// `lexical`: every value is written as the string it was, whatever its type (EXI 7).
    strings(std::uint32_t max_length, std::uint32_t capacity, bool lexical)
        : max_length_(max_length), capacity_(capacity), lexical_(lexical) {}

    bool lexical() const { return lexical_; }

    /// An empty table for a part of the stream. What repeated strings may add up to is for all of it:
    /// hand it back with continue_after().
    strings fresh() const {
        strings out(max_length_, capacity_, lexical_);
        out.repeated_ = repeated_;
        return out;
    }
    /// Counts text that took much less in the stream. Returns false if it gets too much.
    bool may_expand(std::size_t size) { return (repeated_ += size) <= max_repeated; }
    void continue_after(const strings& part) { repeated_ = part.repeated_; }

    /// The element or attribute that the next strings belong to.
    void use(const schema::qname& name) { local_ = &locals_[name]; }

    /// `characters`: those that are expected, sorted (EXI 7.1.10.1). Empty: any.
    void write(bit_writer& w, std::string_view text, const std::vector<std::uint32_t>& characters = {}) {
        if (const auto known = known_.find(text); known != known_.end()) {
            const auto& same = global_[known->second];
            const bool is_local = same.partition == local_;
            w.uinteger(is_local ? 0 : 1);
            const auto id = is_local ? same.local_id : known->second;
            return w.bits(static_cast<std::uint32_t>(id), schema::code_width(is_local ? local_->size() : global_.size()));
        }
        std::uint32_t c = 0;
        std::uint64_t length = 0;
        for (auto rest = text; !rest.empty(); ++length) {
            if (!detail::next_character(rest, c)) return w.fail(errc::invalid_utf8);
        }
        w.uinteger(length + 2);
        const auto width = schema::code_width(characters.size() + 1);
        for (auto rest = text; w.ok() && !rest.empty() && detail::next_character(rest, c);) {
            if (!characters.empty()) {
                const auto at = std::ranges::lower_bound(characters, c);
                const bool is_expected = at != characters.end() && *at == c;
                w.bits(static_cast<std::uint32_t>(is_expected ? at - characters.begin() : std::ssize(characters)), width);
                if (is_expected) continue;
            }
            w.uinteger(c);
        }
        if (const auto id = add(text, length); id != none) {
            if (!global_[id].text.empty()) known_.erase(known_.find(global_[id].text));
            known_.emplace(text, id);
            replace(id, text);
        }
    }

    std::string read(bit_reader& r, const std::vector<std::uint32_t>& characters = {}) {
        const auto prefix = r.uinteger();
        if (!r.ok()) return "";
        if (prefix < 2) {
            const bool is_local = prefix == 0;
            const auto count = is_local ? local_->size() : global_.size();
            const std::size_t id = count == 0 ? 0 : r.bits(schema::code_width(count));
            if (id >= count) r.fail(errc::string_table_hit);
            if (!r.ok()) return "";
            const auto number = is_local ? (*local_)[id] : id;
            if (number == none) r.fail(errc::string_table_hit);
            if (!r.ok()) return "";
            // A few bytes can stand for a long string, again and again.
            if (!may_expand(global_[number].text.size())) r.fail(errc::output_full);
            return r.ok() ? global_[number].text : "";
        }
        auto text = characters.empty() ? read_characters(r, prefix - 2) : read_expected(r, prefix - 2, characters);
        if (!r.ok()) return "";
        if (const auto id = add(text, prefix - 2); id != none) replace(id, text);
        return text;
    }

private:
    static constexpr std::size_t none = static_cast<std::size_t>(-1);
    static constexpr std::size_t max_repeated = std::size_t{1} << 30;

    using numbers = std::vector<std::size_t>;  // of an element or attribute: numbers in global_
    struct entry {
        std::string text{};
        numbers* partition = nullptr;
        std::size_t local_id = 0;
    };

    static std::string read_expected(bit_reader& r, std::uint64_t length, const std::vector<std::uint32_t>& characters) {
        const auto width = schema::code_width(characters.size() + 1);
        if (length > r.remaining()) r.fail(errc::truncated);  // a character takes at least one bit
        std::string out;
        for (; r.ok() && length > 0; --length) {
            const auto at = r.bits(width);
            if (at > characters.size()) r.fail(errc::invalid_character);
            if (!r.ok()) break;
            if (at < characters.size()) {
                append_utf8(out, characters[at]);
            } else {
                out += read_characters(r, 1);
            }
        }
        return out;
    }

    /// The number that a new string gets, or `none` if it does not get one.
    std::size_t add(std::string_view text, std::uint64_t length) {
        if (capacity_ == 0 || text.empty() || length > max_length_) return none;
        const auto id = next_;
        next_ = next_ + 1 == capacity_ ? 0 : next_ + 1;
        if (id == global_.size()) global_.emplace_back();
        return id;
    }

    /// An older string with this number is forgotten, but the ones after it keep theirs.
    void replace(std::size_t id, std::string_view text) {
        auto& e = global_[id];
        if (e.partition) (*e.partition)[e.local_id] = none;
        e = {std::string(text), local_, local_->size()};
        local_->push_back(id);
    }

    std::uint32_t max_length_;
    std::uint32_t capacity_;
    bool lexical_;
    std::size_t next_ = 0;
    std::size_t repeated_ = 0;
    std::vector<entry> global_{};
    std::map<std::string, std::size_t, std::less<>> known_{};  // only for writing
    std::map<schema::qname, numbers> locals_{};
    numbers* local_ = nullptr;
};

}  // namespace mexido
