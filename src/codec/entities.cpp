#include "codec/entities.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <utility>

#include "codec/codec_state.hpp"
#include "values/text.hpp"

namespace mexido {
namespace {

/// A few lines can define entities that expand to gigabytes.
constexpr std::size_t max_added = std::size_t{1} << 26;
constexpr std::size_t max_nested = 64;

template <class... Args>
[[noreturn]] void fail(std::format_string<Args...> text, Args&&... args) {
    throw document_error("the DTD: " + std::format(text, std::forward<Args>(args)...));
}

class expander {
public:
    expander(std::string_view xml, bool also_content) : xml_(xml), also_content_(also_content) {
        const auto start = find_subset(xml);
        if (!start) return;
        auto rest = xml.substr(*start);
        declarations(rest);
        if (entities_.empty() && lists_.empty()) return;
        places_.emplace_back();
        out_ = xml.substr(0, xml.size() - rest.size());
        content(rest);
    }

    std::pair<std::string, std::vector<source_text::place>> result() && { return {std::move(out_), std::move(places_)}; }

private:
    /// Moves behind `end`. Returns what comes before that.
    static std::string_view take_until(std::string_view& rest, std::string_view end) {
        const auto at = std::min(rest.find(end), rest.size());
        const auto out = rest.substr(0, at);
        rest.remove_prefix(std::min(at + end.size(), rest.size()));
        return out;
    }
    static bool skip(std::string_view& rest, std::string_view start) {
        if (!rest.starts_with(start)) return false;
        rest.remove_prefix(start.size());
        return true;
    }
    static void skip_space(std::string_view& rest) {
        rest.remove_prefix(std::min(rest.find_first_not_of(white_space), rest.size()));
    }
    static bool skip_note(std::string_view& rest) {
        if (skip(rest, "<!--")) return take_until(rest, "-->"), true;
        if (skip(rest, "<?")) return take_until(rest, "?>"), true;
        return false;
    }

    /// Where the part of the DTD that is in the document starts.
    static std::optional<std::size_t> find_subset(std::string_view xml) {
        auto rest = xml;
        skip(rest, "\xef\xbb\xbf");
        do skip_space(rest);
        while (skip_note(rest));
        if (!skip(rest, "<!DOCTYPE")) return std::nullopt;
        for (char quote = 0; !rest.empty(); rest.remove_prefix(1)) {
            const char c = rest[0];
            if (quote != 0) {
                if (c == quote) quote = 0;
            } else if (c == '"' || c == '\'') {
                quote = c;
            } else if (c == '[') {
                return xml.size() - rest.size() + 1;
            } else if (c == '>') {
                break;
            }
        }
        return std::nullopt;
    }

    /// Up to and with the final "]". What is malformed is left for the parser to find.
    void declarations(std::string_view& rest) {
        for (;;) {
            skip_space(rest);
            if (skip_note(rest)) continue;
            if (rest.starts_with('%')) {
                if (also_content_) fail("parameter entities are not supported");
                take_until(rest, ";");
                continue;
            }
            if (!rest.starts_with("<!")) break;
            const auto start = rest;
            for (char quote = 0; !rest.empty() && (quote != 0 || rest[0] != '>'); rest.remove_prefix(1)) {
                if (quote == 0 && (rest[0] == '"' || rest[0] == '\'')) {
                    quote = rest[0];
                } else if (rest[0] == quote) {
                    quote = 0;
                }
            }
            auto text = start.substr(0, start.size() - rest.size());
            if (!rest.empty()) rest.remove_prefix(1);
            if (skip(text, "<!ENTITY")) {
                entity(text);
            } else if (skip(text, "<!ATTLIST")) {
                if (also_content_ && text.find_first_of("\"'") != text.npos) {
                    fail("default values of attributes are not supported, unless the options keep the DTD");
                }
                attributes(text);
            }
        }
        skip(rest, "]");
    }

    void entity(std::string_view text) {
        skip_space(text);
        if (text.starts_with('%')) return;  // only matters where it is used
        const auto name = text.substr(0, text.find_first_of(white_space));
        text.remove_prefix(name.size());
        skip_space(text);
        if (text.empty() || (text[0] != '"' && text[0] != '\'')) {  // in another file
            entities_.emplace(name, std::nullopt);
            return;
        }
        const char quote = text[0];
        text.remove_prefix(1);
        text = text.substr(0, text.find(quote));
        if (!is_xml_name(name) || is_known_entity(name)) return;
        std::string value;
        while (!text.empty()) {
            if (text[0] == '%') fail("parameter entities are not supported");
            if (text.starts_with("&#")) {
                const auto reference = take_until(text, ";");
                const auto c = character(reference);
                if (!c) fail("'{};' is not a character", reference);
                append_utf8(value, *c);
                continue;
            }
            if (skip(text, "\r\n") || skip(text, "\r")) {
                value += '\n';
                continue;
            }
            value += text[0];
            text.remove_prefix(1);
        }
        entities_.emplace(name, std::move(value));  // the first one counts
    }

    static std::optional<std::uint32_t> character(std::string_view reference) {
        const bool hex = reference.starts_with("&#x");
        reference.remove_prefix(hex ? 3 : 2);
        std::uint32_t c = 0;
        const auto* const end = reference.data() + reference.size();
        const auto [stop, error] = std::from_chars(reference.data(), end, c, hex ? 16 : 10);
        if (error != std::errc{} || stop != end || !is_xml_character(c)) return std::nullopt;
        return c;
    }

    bool is_nested() const { return !open_.empty(); }

    void mark(std::string_view rest, bool is_replaced) {
        if (is_nested()) return;
        while (places_.back().expanded > out_.size()) places_.pop_back();  // normalize() made it shorter
        places_.push_back({out_.size(), xml_.size() - rest.size(), is_replaced});
    }

    /// Text with elements in it. That of an entity must make sense on its own.
    void content(std::string_view rest) {
        std::size_t depth = 0;
        const auto broken = [] { fail("an entity contains only a part of an element or comment"); };
        while (!rest.empty()) {
            const auto whole = rest;
            const auto copy = [&] { return out_ += whole.substr(0, whole.size() - rest.size()), whole.substr(0, whole.size() - rest.size()); };
            if (skip_note(rest)) {
                const auto note = copy();
                const bool is_closed = note.starts_with("<!--") ? note.size() >= 7 && note.ends_with("-->") : note.ends_with("?>");
                if (is_nested() && !is_closed) broken();
            } else if (skip(rest, "<![CDATA[")) {
                take_until(rest, "]]>");
                if (!copy().ends_with("]]>") && is_nested()) broken();
            } else if (rest[0] == '<') {
                const bool is_end = rest.starts_with("</");
                const auto closed = tag(rest);
                if (!is_nested()) continue;
                if (closed == tag_end::missing || (is_end && depth == 0)) broken();
                if (is_end) {
                    --depth;
                } else if (closed == tag_end::open) {
                    ++depth;
                }
            } else if (rest[0] == '&' && also_content_) {
                reference(rest, false);
            } else if (rest[0] == '\r' && is_nested()) {  // only a character reference leaves one there
                out_ += "&#13;";
                rest.remove_prefix(1);
            } else {
                rest.remove_prefix(std::min(rest.find_first_of(is_nested() ? "<&\r" : "<&", 1), rest.size()));
                copy();
            }
        }
        if (is_nested() && depth != 0) broken();
    }

    enum class tag_end : std::uint8_t { missing, open, empty };

    tag_end tag(std::string_view& rest) {
        const auto whole = rest;
        const auto element = whole.substr(1, whole.find_first_of(" \t\r\n/>", 1) - 1);
        std::size_t after_value = 0;  // where the text before an attribute starts
        std::size_t value_at = 0;
        bool is_list = false;
        for (char quote = 0; !rest.empty();) {
            const char c = rest[0];
            const auto at = whole.size() - rest.size();
            if (quote != 0 && c == '&') {
                reference(rest, true);
                continue;
            }
            if (quote == 0 && (c == '"' || c == '\'')) {
                quote = c;
                value_at = out_.size() + 1;
                is_list = !lists_.empty() && lists_.contains({std::string(element), last_name(whole.substr(after_value, at - after_value))});
            } else if (c == quote) {
                quote = 0;
                after_value = at + 1;
                if (is_list) {
                    normalize(value_at);
                    mark(rest, false);
                }
            }
            out_ += c;
            rest.remove_prefix(1);
            if (quote == 0 && c == '>') return at > 0 && whole[at - 1] == '/' ? tag_end::empty : tag_end::open;
        }
        return tag_end::missing;
    }

    /// Of an attribute. `text` is what comes before its value.
    static std::string last_name(std::string_view text) {
        const auto cut = [&](std::string_view characters) {
            text = text.substr(0, text.find_last_not_of(characters) + 1);
        };
        cut(white_space);
        if (text.ends_with('=')) text.remove_suffix(1);
        cut(white_space);
        return std::string(text.substr(text.find_last_of(white_space) + 1));
    }

    /// The value at the end of the output is a list of words, or just one (XML 3.3.3).
    void normalize(std::size_t from) {
        std::string value;
        for (auto rest = std::string_view(out_).substr(from); !rest.empty();) {
            if (skip(rest, "&#32;") || skip(rest, "&#x20;") || skip(rest, " ") || skip(rest, "\t") || skip(rest, "\r") || skip(rest, "\n")) {
                if (!value.empty() && value.back() != ' ') value += ' ';
                continue;
            }
            value += rest[0];
            rest.remove_prefix(1);
        }
        if (value.ends_with(' ')) value.pop_back();
        out_.replace(from, out_.npos, value);
    }

    void reference(std::string_view& rest, bool in_attribute) {
        const auto end = rest.find_first_of("; \t\r\n&<>\"'", 1);
        const auto name = end == rest.npos || rest[end] != ';' ? std::string_view{} : rest.substr(1, end - 1);
        const auto found = entities_.find(name);
        if (found == entities_.end() || !found->second) {
            out_ += '&';
            rest.remove_prefix(1);
            return;
        }
        mark(rest, true);
        rest.remove_prefix(end + 1);
        const auto& [known, value] = *found;
        if (!open_.insert(known).second) fail("the entity '{}' contains itself", known);
        if (open_.size() > max_nested || (added_ += value->size() + 1) > max_added) fail("the entities are too large");
        in_attribute ? attribute(*value) : content(*value);
        open_.erase(known);
        mark(rest, false);
    }

    void attribute(std::string_view rest) {
        while (!rest.empty()) {
            const char c = rest[0];
            if (c == '&') {
                reference(rest, true);
                continue;
            }
            if (c == '<') fail("an attribute refers to an entity with '<'");
            if (c == '"' || c == '\'') {
                out_ += std::format("&#{};", static_cast<int>(c));
            } else {
                out_ += white_space.contains(c) ? ' ' : c;
            }
            rest.remove_prefix(1);
        }
    }

    /// Remembers the attributes that are not just text.
    void attributes(std::string_view text) {
        const auto word = [&](std::string_view ends = " \t\r\n(\"'") {
            skip_space(text);
            const auto out = text.substr(0, text.find_first_of(ends));
            text.remove_prefix(out.size());
            return out;
        };
        const std::string element(word());
        for (;;) {
            const std::string name(word());
            if (name.empty()) return;
            const auto type = word();
            if (type.empty() || type == "NOTATION") {
                skip_space(text);
                if (!skip(text, "(")) return;
                take_until(text, ")");
            }
            // The first one counts.
            if (declared_.emplace(element, name).second && type != "CDATA") lists_.emplace(element, name);
            if (word() == "#FIXED" || text.starts_with('"') || text.starts_with('\'')) {
                skip_space(text);
                if (text.empty()) return;
                const char quote = text[0];
                text.remove_prefix(1);
                take_until(text, {&quote, 1});
            }
        }
    }

    std::string_view xml_;
    bool also_content_;
    std::map<std::string, std::optional<std::string>, std::less<>> entities_{};  // null for those in other files
    std::set<std::pair<std::string, std::string>> declared_{};                   // elements and their attributes
    std::set<std::pair<std::string, std::string>> lists_{};                      // those that are words, not text
    std::set<std::string_view> open_{};
    std::size_t added_ = 0;
    std::string out_{};
    std::vector<source_text::place> places_{};
};

}  // namespace

source_text::source_text(std::string_view xml, bool also_content) : original_(xml) {
    std::tie(text_, places_) = expander(xml, also_content).result();
}

std::size_t source_text::line_of(std::size_t at) const {
    if (!places_.empty()) {
        const auto& [expanded, original, is_replaced] = *std::prev(std::ranges::upper_bound(places_, at, {}, &place::expanded));
        at = is_replaced ? original : original + (at - expanded);
    }
    return 1 + static_cast<std::size_t>(std::ranges::count(original_.substr(0, at), '\n'));
}

}  // namespace mexido
