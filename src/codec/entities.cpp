#include "codec/entities.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <map>
#include <set>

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
    expander(std::string_view xml, bool also_content) : also_content_(also_content) {
        const auto start = find_subset(xml);
        if (!start) return;
        auto rest = xml.substr(*start);
        declarations(rest);
        if (entities_.empty()) return;
        out_ = xml.substr(0, xml.size() - rest.size());
        content(rest);
        is_changed_ = true;
    }

    std::optional<std::string> result() && { return is_changed_ ? std::optional(std::move(out_)) : std::nullopt; }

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
            } else if (skip(text, "<!ATTLIST") && also_content_ && text.find_first_of("\"'") != text.npos) {
                fail("default values of attributes are not supported, unless the options keep the DTD");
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
        if (text.empty() || (text[0] != '"' && text[0] != '\'')) return;  // in another file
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
                // The end of a line would be read as another one.
                *c == '\r' ? static_cast<void>(value += "&#13;") : append_utf8(value, *c);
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

    /// Text with elements in it.
    void content(std::string_view rest) {
        while (!rest.empty()) {
            const auto whole = rest;
            const auto copy = [&] { out_ += whole.substr(0, whole.size() - rest.size()); };
            if (skip_note(rest)) {
                copy();
            } else if (skip(rest, "<![CDATA[")) {
                take_until(rest, "]]>");
                copy();
            } else if (rest[0] == '<') {
                tag(rest);
            } else if (rest[0] == '&' && also_content_) {
                reference(rest, false);
            } else {
                const auto next = std::min(rest.find_first_of("<&", 1), rest.size());
                rest.remove_prefix(next);
                copy();
            }
        }
    }

    void tag(std::string_view& rest) {
        for (char quote = 0; !rest.empty();) {
            const char c = rest[0];
            if (quote != 0 && c == '&') {
                reference(rest, true);
                continue;
            }
            out_ += c;
            rest.remove_prefix(1);
            if (quote == 0 && c == '>') return;
            if (quote == 0 && (c == '"' || c == '\'')) {
                quote = c;
            } else if (c == quote) {
                quote = 0;
            }
        }
    }

    void reference(std::string_view& rest, bool in_attribute) {
        const auto end = rest.find(';');
        const auto name = end == rest.npos ? std::string_view{} : rest.substr(1, end - 1);
        const auto found = entities_.find(name);
        if (found == entities_.end()) {
            out_ += '&';
            rest.remove_prefix(1);
            return;
        }
        rest.remove_prefix(end + 1);
        const auto& [known, value] = *found;
        if (!open_.insert(known).second) fail("the entity '{}' contains itself", known);
        if (open_.size() > max_nested || (added_ += value.size() + 1) > max_added) fail("the entities are too large");
        in_attribute ? attribute(value) : content(value);
        open_.erase(known);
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
                out_ += c;
            }
            rest.remove_prefix(1);
        }
    }

    bool also_content_;
    bool is_changed_ = false;
    std::map<std::string, std::string, std::less<>> entities_{};
    std::set<std::string_view> open_{};
    std::size_t added_ = 0;
    std::string out_{};
};

}  // namespace

std::optional<std::string> without_entities(std::string_view xml, bool also_content) {
    return expander(xml, also_content).result();
}

}  // namespace mexido
