// Interprets the grammars that `mexido generate` would write as tables. How values look as bits is
// left to codec.hpp, so that there is only one version of that.

#include "mexido/xml.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <format>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <utility>

#include <pugixml.hpp>

#include "grammar.hpp"
#include "mexido/codec.hpp"
#include "mexido/json.hpp"
#include "xsd.hpp"

namespace mexido {
namespace {

using schema::kind;
using schema::particle;
using schema::qname;
using schema::simple_type;
using schema::type_ref;
using schema::wide;

constexpr std::string_view xsi = "http://www.w3.org/2001/XMLSchema-instance";
constexpr std::string_view white_space = " \t\r\n";

bool is_blank(std::string_view text) { return text.find_first_not_of(white_space) == text.npos; }

std::string_view trimmed(std::string_view text) {
    if (is_blank(text)) return {};
    text.remove_prefix(text.find_first_not_of(white_space));
    return text.substr(0, text.find_last_not_of(white_space) + 1);
}

/// For error messages.
std::string shortened(std::string_view text) {
    if (text.size() <= 40) return std::string(text);
    auto end = std::size_t{37};
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    return std::string(text.substr(0, end)) + "...";
}

/// XML allows fewer characters than Unicode has.
bool is_xml_character(std::uint32_t c) {
    if (c < 0x20) return c == '\t' || c == '\n' || c == '\r';
    return detail::is_character(c) && c != 0xfffe && c != 0xffff;
}

bool is_xml_text(std::string_view text) {
    std::uint32_t c = 0;
    while (!text.empty()) {
        if (!detail::next_character(text, c) || !is_xml_character(c)) return false;
    }
    return true;
}

void append_utf8(std::string& out, std::uint32_t c) {
    const unsigned count = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    constexpr std::uint32_t lead[]{0, 0, 0xc0, 0xe0, 0xf0};
    for (unsigned k = 0; k < count; ++k) {
        const std::uint32_t part = c >> (6 * (count - 1 - k));
        out += static_cast<char>(k == 0 ? part | lead[count] : (part & 0x3f) | 0x80);
    }
}

/// Resolves character references. Unlike pugixml this reports the unknown ones. Null if malformed.
std::optional<std::string> unescaped(std::string_view text) {
    if (!is_xml_text(text)) return std::nullopt;
    std::string out;
    for (;;) {
        const auto start = text.find('&');
        out += text.substr(0, start);
        if (start == text.npos) return out;
        const auto end = text.find(';', start);
        if (end == text.npos) return std::nullopt;
        auto name = text.substr(start + 1, end - start - 1);
        text.remove_prefix(end + 1);
        constexpr std::pair<std::string_view, char> known[]{
            {"lt", '<'}, {"gt", '>'}, {"amp", '&'}, {"quot", '"'}, {"apos", '\''}};
        if (const auto* k = std::ranges::find(known, name, &std::pair<std::string_view, char>::first);
            k != std::end(known)) {
            out += k->second;
            continue;
        }
        if (!name.starts_with('#')) return std::nullopt;
        const bool hex = name.starts_with("#x");
        name.remove_prefix(hex ? 2 : 1);
        std::uint32_t c = 0;
        const auto [stop, error] = std::from_chars(name.data(), name.data() + name.size(), c, hex ? 16 : 10);
        if (error != std::errc{} || stop != name.data() + name.size() || !is_xml_character(c)) return std::nullopt;
        append_utf8(out, c);
    }
}

void append_escaped(std::string& out, std::string_view text, bool attribute) {
    for (const char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '\r': out += "&#13;"; break;
            case '"': out += attribute ? "&quot;" : "\""; break;
            case '\t': out += attribute ? "&#9;" : "\t"; break;
            case '\n': out += attribute ? "&#10;" : "\n"; break;
            default: out += c;
        }
    }
}

// --- lexical values ----------------------------------------------------------

struct number_text {
    bool negative = false;
    std::string_view digits{};  // without leading zeros
};

std::optional<number_text> read_number(std::string_view text) {
    number_text out{.negative = text.starts_with('-')};
    if (out.negative || text.starts_with('+')) text.remove_prefix(1);
    if (text.empty() || text.find_first_not_of("0123456789") != text.npos) return std::nullopt;
    text.remove_prefix(std::min(text.find_first_not_of('0'), text.size()));
    out.digits = text;
    out.negative = out.negative && !text.empty();
    return out;
}

/// Null if it needs more than 64 bits.
std::optional<wide> to_wide(const number_text& n) {
    if (n.digits.size() > 20) return std::nullopt;
    wide value = 0;
    for (const char c : n.digits) value = value * 10 + (c - '0');
    return n.negative ? -value : value;
}

/// Big-endian, without leading zeros.
std::vector<std::uint8_t> to_bytes(std::string_view digits) {
    std::vector<std::uint8_t> little;
    for (const char c : digits) {
        unsigned carry = static_cast<unsigned>(c - '0');
        for (auto& b : little) {
            carry += b * 10u;
            b = static_cast<std::uint8_t>(carry);
            carry >>= 8;
        }
        if (carry != 0) little.push_back(static_cast<std::uint8_t>(carry));
    }
    std::ranges::reverse(little);
    return little;
}

std::optional<std::vector<std::uint8_t>> read_binary(std::string_view text, bool hex) {
    constexpr std::string_view base64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string digits;
    for (const char c : trimmed(text)) {  // XSD allows white space inside base64
        if (hex || !white_space.contains(c)) digits += c;
    }
    if (digits.size() % (hex ? 2 : 4) != 0) return std::nullopt;
    for (int i = 0; !hex && i < 2 && digits.ends_with('='); ++i) digits.pop_back();
    std::vector<std::uint8_t> out;
    std::uint32_t pending = 0;
    unsigned count = 0;
    for (const char c : digits) {
        const auto at = hex ? std::string_view("0123456789abcdef").find(c >= 'A' && c <= 'F' ? static_cast<char>(c | 0x20) : c)
                            : base64.find(c);
        if (at == base64.npos) return std::nullopt;
        pending = pending << (hex ? 4 : 6) | static_cast<std::uint32_t>(at);
        count += hex ? 4 : 6;
        if (count < 8) continue;
        count -= 8;
        out.push_back(static_cast<std::uint8_t>(pending >> count));
        pending &= (1u << count) - 1;
    }
    if (pending != 0) return std::nullopt;
    return out;
}

bool may_be_empty(const simple_type& t) {
    const bool has_length = t.base == kind::string || t.base == kind::uri || t.base == kind::hex || t.base == kind::base64;
    return has_length && t.values.empty() && t.min_length == 0;
}

using any_text = string<0, unbounded>;
using any_binary = binary<text::hex, 0, unbounded>;

/// Follows one element through its grammar.
struct position {
    const schema::grammar& g;
    std::size_t state = 0;
    int last = schema::end_symbol;
    std::uint32_t count = 0;

    const schema::grammar::state& symbols() const { return g.states[state]; }
    unsigned width() const { return schema::grammar::width(symbols()); }
    const particle& element(int symbol) const { return g.elements[static_cast<std::size_t>(symbol)]; }

    void advance(int symbol) {
        count = symbol == last ? count + 1 : 1;
        last = symbol;
        const auto& o = g.occurrences[static_cast<std::size_t>(symbol)];
        state = count < o.min ? o.again : count < o.max ? o.more : o.done;
    }

    std::string expected() const {
        std::string out;
        for (const int s : symbols()) {
            if (!out.empty()) out += ", ";
            if (s == schema::end_symbol) {
                out += "the end of the element";
            } else if (s == schema::text_symbol || element(s).text) {
                out += "text";
            } else {
                out += std::format("{}{}", element(s).attribute ? "attribute " : "", element(s).name.local);
            }
        }
        return out;
    }
};

const std::string& reason(const particle& p) {
    static const std::string unknown = "it is not supported";
    return p.why.empty() ? unknown : p.why;
}

}  // namespace

struct xml_codec::state {
    schema::schema_set schemas;
    schema::roots document;
    schema::roots fragment;
    std::map<const schema::complex_type*, std::unique_ptr<schema::grammar>> grammars{};
    std::map<qname, particle> elements[2]{};  // that start a document or a fragment

    state(const std::filesystem::path& file, std::vector<std::filesystem::path> search)
        : schemas(file, std::move(search), {}, true),
          document(document_roots(schemas)),
          fragment(fragment_roots(schemas)) {}

    const schema::grammar& grammar_of(const std::shared_ptr<const schema::complex_type>& type) {
        auto& g = grammars[type.get()];
        if (!g) g = std::make_unique<schema::grammar>(build(type));
        return *g;
    }

    const schema::roots& roots(content what) const { return what == content::document ? document : fragment; }

    const particle& root(const qname& name, content what) {
        auto& known = elements[what == content::fragment];
        if (const auto found = known.find(name); found != known.end()) return found->second;
        return known.emplace(name, what == content::document ? schemas.element(name) : schemas.fragment_element(name))
            .first->second;
    }
};

namespace {

// ============================================================================
// XML to EXI
// ============================================================================

class encoder {
public:
    encoder(xml_codec::state& codec, std::string_view source, std::span<std::uint8_t> out)
        : codec_(codec), source_(source), w_(out) {}

    /// Null when the buffer is too small.
    std::optional<std::size_t> run(pugi::xml_node root, content what) {
        const auto& roots = codec_.roots(what);
        const auto name = name_of(root);
        const auto code = roots.codes.find(name);
        if (code == roots.codes.end()) {
            fail(root, std::format("the schema has no {} '{}' in the namespace '{}'",
                                   what == content::document ? "global element" : "element", name.local, name.uri));
        }
        w_.bits(detail::header, 8);
        w_.bits(static_cast<std::uint32_t>(code->second), roots.width);
        element(root, codec_.root(name, what));
        if (roots.end) w_.bits(static_cast<std::uint32_t>(*roots.end), roots.width);
        if (w_.ok()) return w_.bytes_written();
        if (w_.error().code != errc::output_full) fail(root, std::string(to_string(w_.error().code)));
        return std::nullopt;
    }

private:
    struct attribute {
        qname name;
        std::string value;
    };

    [[noreturn]] void fail(pugi::xml_node node, std::string_view why) const {
        const auto at = static_cast<std::size_t>(std::max<std::ptrdiff_t>(node.offset_debug(), 0));
        const auto line = 1 + std::ranges::count(source_.substr(0, at), '\n');
        throw document_error(std::format("line {}, in {}: {}", line, node.name(), why));
    }

    std::string text(pugi::xml_node node, const char* raw) const {
        if (auto out = unescaped(raw)) return *std::move(out);
        fail(node, std::format("invalid character or unknown entity in '{}'", shortened(raw)));
    }

    qname resolve(pugi::xml_node node, std::string_view name, bool is_attribute) const {
        const auto colon = name.find(':');
        const auto prefix = colon == name.npos ? std::string_view{} : name.substr(0, colon);
        const std::string local(colon == name.npos ? name : name.substr(colon + 1));
        if (is_attribute && prefix.empty()) return {"", local};
        const auto uri = schema::lookup(node, prefix);
        if (!uri && !prefix.empty()) fail(node, std::format("the prefix '{}' is not declared", prefix));
        return {uri ? text(node, std::string(*uri).c_str()) : "", local};
    }
    qname name_of(pugi::xml_node node) const { return resolve(node, node.name(), false); }

    /// The attributes that matter, in the order of EXI.
    std::vector<attribute> attributes(pugi::xml_node node) const {
        std::vector<attribute> out;
        for (const auto a : node.attributes()) {
            const std::string_view name = a.name();
            if (name == "xmlns" || name.starts_with("xmlns:")) continue;
            auto resolved = resolve(node, name, true);
            if (resolved.uri == xsi) {
                if (resolved.local == "schemaLocation" || resolved.local == "noNamespaceSchemaLocation") continue;
                fail(node, std::format("xsi:{} is not supported", resolved.local));
            }
            out.push_back({std::move(resolved), text(node, a.value())});
        }
        std::ranges::sort(out, {}, &attribute::name);
        if (const auto twice = std::ranges::adjacent_find(out, {}, &attribute::name); twice != out.end()) {
            fail(node, std::format("two attributes '{}'", twice->name.local));
        }
        return out;
    }

    /// All character data directly inside an element.
    std::string character_data(pugi::xml_node node) const {
        std::string out;
        for (const auto child : node.children()) {
            if (child.type() == pugi::node_pcdata) {
                out += text(node, child.value());
            } else if (child.type() == pugi::node_cdata) {
                if (!is_xml_text(child.value())) fail(node, "invalid character");
                out += child.value();
            }
        }
        return out;
    }

    static pugi::xml_node next_element(pugi::xml_node node) {
        while (node && node.type() != pugi::node_element) node = node.next_sibling();
        return node;
    }

    void event(pugi::xml_node node, position& at, int symbol) {
        const auto& symbols = at.symbols();
        const auto found = std::ranges::find(symbols, symbol);
        if (found == symbols.end()) fail(node, std::format("expected {}", at.expected()));
        w_.bits(static_cast<std::uint32_t>(found - symbols.begin()), at.width());
        if (symbol >= 0) at.advance(symbol);
    }

    static std::optional<int> find(const position& at, const qname& name, bool is_attribute) {
        for (const int s : at.symbols()) {
            if (s >= 0 && !at.element(s).text && at.element(s).attribute == is_attribute && at.element(s).name == name) return s;
        }
        return std::nullopt;
    }

    void element(pugi::xml_node node, const particle& p) {
        if (!p.type) fail(node, reason(p));
        if (p.type.complex) return structure(node, codec_.grammar_of(p.type.complex));
        const auto& type = *p.type.simple;
        if (const auto extra = attributes(node); !extra.empty()) {
            fail(node, std::format("unexpected attribute '{}'", extra.front().name.local));
        }
        no_elements(node);
        const auto content = character_data(node);
        if (content.empty() && may_be_empty(type)) {  // Canonical EXI 4.3.1, as in codec.hpp
            w_.bits(1, 1);
            return w_.bits(detail::undeclared_end, detail::undeclared_bits);
        }
        w_.bits(0, 1);
        value(node, type, content);
        w_.bits(0, 1);
    }

    void structure(pugi::xml_node node, const schema::grammar& g) {
        position at{g};
        for (const auto& a : attributes(node)) {
            const auto symbol = find(at, a.name, true);
            if (!symbol) fail(node, std::format("unexpected attribute '{}', expected {}", a.name.local, at.expected()));
            const auto& type = *at.element(*symbol).type.simple;
            event(node, at, *symbol);
            value(node, type, a.value);
        }
        const auto content = character_data(node);
        const auto is_text = [&](int s) { return s >= 0 && at.element(s).text; };
        if (const auto s = std::ranges::find_if(at.symbols(), is_text); s != at.symbols().end()) {
            const int symbol = *s;
            no_elements(node);
            event(node, at, symbol);
            value(node, *at.element(symbol).type.simple, content);
        } else if (!is_blank(content)) {
            fail(node, std::format("unexpected text '{}'", shortened(trimmed(content))));
        }
        for (auto child = next_element(node.first_child()); child; child = next_element(child.next_sibling())) {
            const auto name = name_of(child);
            const auto symbol = find(at, name, false);
            if (!symbol) {
                fail(child, std::format("'{}' in the namespace '{}' is not allowed here, expected {}", name.local,
                                        name.uri, at.expected()));
            }
            const auto& p = at.element(*symbol);
            event(child, at, *symbol);
            element(child, p);
            if (!w_.ok()) return;
        }
        event(node, at, schema::end_symbol);
    }

    void no_elements(pugi::xml_node node) const {
        if (const auto child = next_element(node.first_child())) {
            fail(child, std::format("'{}' only allows text", node.name()));
        }
    }

    void value(pugi::xml_node node, const simple_type& type, const std::string& raw) {
        const auto invalid = [&](std::string_view what) {
            fail(node, std::format("'{}' is not {}", shortened(raw), what));
        };
        const auto check_length = [&](std::size_t length) {
            if (length >= type.min_length && length <= type.max_length) return;
            fail(node, std::format("the length {} is not between {} and {}", length, type.min_length,
                                   type.max_length == unbounded ? "unbounded" : std::to_string(type.max_length)));
        };
        const auto word = trimmed(raw);
        if (!type.values.empty()) {
            auto found = std::ranges::find(type.values, raw);
            if (found == type.values.end()) found = std::ranges::find(type.values, word);
            if (found == type.values.end()) invalid("one of the enumeration values");
            return w_.bits(static_cast<std::uint32_t>(found - type.values.begin()),
                           schema::code_width(type.values.size()));
        }
        switch (type.base) {
            case kind::string:
            case kind::uri: {
                std::string_view rest = raw;
                std::size_t length = 0;
                for (std::uint32_t c = 0; !rest.empty() && detail::next_character(rest, c);) ++length;
                check_length(length);
                return detail::encode_value(w_, raw, any_text{});
            }
            case kind::boolean:
                if (word != "true" && word != "false" && word != "1" && word != "0") invalid("a boolean");
                return detail::encode_value(w_, word == "true" || word == "1", boolean{});
            case kind::hex:
            case kind::base64: {
                const auto data = read_binary(raw, type.base == kind::hex);
                if (!data) return invalid(type.base == kind::hex ? "hex" : "base64");
                check_length(data->size());
                return detail::encode_value(w_, *data, any_binary{});
            }
            case kind::big_integer: {
                const auto number = read_number(word);
                if (!number) return invalid("a whole number");
                const auto magnitude = to_bytes(number->digits);
                return detail::encode_value(w_, big_integer{magnitude, number->negative}, unbounded_integer{});
            }
            case kind::integer: break;
        }
        const auto number = read_number(word);
        if (!number) return invalid("a whole number");
        const auto n = to_wide(*number);
        if (!n || *n < type.lo || *n > type.hi) {
            return invalid(std::format("between {} and {}", schema::to_string(type.lo), schema::to_string(type.hi)));
        }
        if (const auto width = offset_bits(type)) return w_.bits(static_cast<std::uint32_t>(*n - type.lo), *width);
        if (type.lo < 0) {
            using limits = std::numeric_limits<std::int64_t>;
            return detail::encode_value(w_, static_cast<std::int64_t>(*n), integer<limits::min(), limits::max()>{});
        }
        w_.uinteger(static_cast<std::uint64_t>(*n));
    }

    xml_codec::state& codec_;
    std::string_view source_;
    bit_writer w_;
};

// ============================================================================
// EXI to XML
// ============================================================================

class decoder {
public:
    decoder(xml_codec::state& codec, std::span<const std::uint8_t> in, layout form)
        // A character takes at least two thirds of its UTF-8 size in EXI.
        : codec_(codec), storage_(in.size() * 2 + 16), memory_(storage_), d_(in, memory_),
          pretty_(form == layout::pretty) {}

    std::string run(content what) {
        const auto& roots = codec_.roots(what);
        if (d_.bits(8) != detail::header) d_.fail(errc::bad_header);
        const auto code = d_.bits(roots.width);
        check();
        const auto root = std::ranges::find(roots.codes, code, &std::pair<const qname, std::size_t>::second);
        if (root == roots.codes.end()) fail(to_string(errc::unknown_root));
        const auto& name = root->first;
        const auto& p = codec_.root(name, what);

        // The namespace declarations are only known afterwards; they go right after the first name.
        default_ = name.uri;
        out_ = "<" + name.local;
        const auto declarations = out_.size();
        element(p, name.local, name.uri);
        if (roots.end && d_.bits(roots.width) != *roots.end) d_.fail(errc::trailing_data);
        if (d_.ok() && d_.remaining() >= 8) d_.fail(errc::trailing_data);
        check();

        std::string added;
        const auto declare = [&](std::string_view attribute, std::string_view uri) {
            added += std::format(" {}=\"", attribute);
            append_escaped(added, uri, true);
            added += '"';
        };
        if (!default_.empty()) declare("xmlns", default_);
        for (const auto& [uri, prefix] : prefixes_) declare("xmlns:" + prefix, uri);
        return out_.insert(declarations, added);
    }

private:
    [[noreturn]] void fail(std::string_view why) const {
        std::string where;
        for (const auto& p : path_) where += std::format("/{}", p);
        throw document_error(std::format("{}{}{}", where, where.empty() ? "" : ": ", why));
    }
    void check() const {
        if (!d_.ok()) fail(std::format("{} at bit {}", to_string(d_.error().code), d_.error().bit));
    }

    const std::string& prefix_of(const std::string& uri) {
        const auto [at, added] = prefixes_.try_emplace(uri);
        if (!added) return at->second;
        const auto taken = [&](std::string_view prefix) {
            return std::ranges::count(prefixes_ | std::views::values, prefix) > 0;
        };
        std::string prefix;
        for (const auto a : codec_.schemas.main().attributes()) {
            const std::string_view name = a.name();
            if (name.starts_with("xmlns:") && uri == a.value() && !taken(name.substr(6))) prefix = name.substr(6);
        }
        for (int i = 1; prefix.empty(); ++i) {
            if (const auto candidate = std::format("ns{}", i); !taken(candidate)) prefix = candidate;
        }
        return at->second = prefix;
    }

    int event(position& at) {
        const auto code = d_.bits(at.width());
        check();
        const auto& symbols = at.symbols();
        if (code == symbols.size()) d_.fail(errc::undeclared_content);
        if (code > symbols.size()) d_.fail(errc::invalid_event_code);
        check();
        const int symbol = symbols[code];
        if (symbol == schema::text_symbol) d_.fail(errc::opaque_content);
        check();
        if (symbol >= 0) at.advance(symbol);
        return symbol;
    }

    /// Everything after "<name". `inherited` is the default namespace at this point.
    void element(const particle& p, const std::string& tag, const std::string& inherited) {
        path_.push_back(p.name.local);
        if (!p.type) fail(reason(p));
        bool empty = true;
        if (p.type.complex) {
            empty = structure(codec_.grammar_of(p.type.complex), inherited);
        } else if (d_.bits(1) != 0) {
            const bool ended = d_.bits(detail::undeclared_bits) == detail::undeclared_end;
            if (!ended || !may_be_empty(*p.type.simple)) d_.fail(errc::undeclared_content);
        } else {
            const auto text = value(*p.type.simple);
            if (d_.bits(1) != 0) d_.fail(errc::undeclared_content);
            check();
            empty = text.empty();
            if (!empty) out_ += '>';
            append_escaped(out_, text, false);
        }
        check();
        out_ += empty ? "/>" : std::format("</{}>", tag);
        path_.pop_back();
    }

    /// Only used between elements, where white space means nothing.
    void new_line(std::size_t depth) {
        if (pretty_) out_ += '\n' + std::string(depth * 2, ' ');
    }

    /// Returns true if there is no content.
    bool structure(const schema::grammar& g, const std::string& inherited) {
        position at{g};
        bool empty = true, has_elements = false;
        for (;;) {
            const int symbol = event(at);
            if (symbol == schema::end_symbol) {
                if (has_elements) new_line(path_.size() - 1);
                return empty;
            }
            const auto& p = at.element(symbol);
            if (p.attribute) {
                const auto prefix = p.name.uri.empty() ? "" : prefix_of(p.name.uri) + ":";
                out_ += std::format(" {}{}=\"", prefix, p.name.local);
                append_escaped(out_, value(*p.type.simple), true);
                out_ += '"';
                continue;
            }
            if (empty) out_ += '>';
            empty = false;
            if (p.text) {
                append_escaped(out_, value(*p.type.simple), false);
                continue;
            }
            has_elements = true;
            new_line(path_.size());
            if (p.name.uri == inherited) {
                out_ += '<' + p.name.local;
                element(p, p.name.local, inherited);
            } else if (p.name.uri.empty()) {
                out_ += std::format("<{} xmlns=\"\"", p.name.local);
                element(p, p.name.local, "");
            } else {
                const auto tag = std::format("{}:{}", prefix_of(p.name.uri), p.name.local);
                out_ += '<' + tag;
                element(p, tag, inherited);
            }
        }
    }

    std::string value(const simple_type& type) {
        memory_.reset();
        std::string out;
        const auto check_length = [&](std::size_t length) {
            if (length < type.min_length || length > type.max_length) d_.fail(errc::length_out_of_range);
        };
        if (!type.values.empty()) {
            const auto index = d_.bits(schema::code_width(type.values.size()));
            if (index >= type.values.size()) d_.fail(errc::value_out_of_range);
            check();
            return type.values[index];
        }
        switch (type.base) {
            case kind::string:
            case kind::uri: {
                std::string_view text;
                detail::decode_value(d_, text, any_text{});
                check();
                check_length(static_cast<std::size_t>(
                    std::ranges::count_if(text, [](char c) { return (static_cast<unsigned char>(c) & 0xc0) != 0x80; })));
                check();
                if (!is_xml_text(text)) fail("a string contains a character that XML does not allow");
                return std::string(text);
            }
            case kind::boolean: {
                bool b = false;
                detail::decode_value(d_, b, boolean{});
                check();
                return b ? "true" : "false";
            }
            case kind::hex:
            case kind::base64: {
                bytes data;
                detail::decode_value(d_, data, any_binary{});
                check_length(data.size());
                check();
                detail::append_binary(out, data, type.base == kind::hex ? text::hex : text::base64);
                return out;
            }
            case kind::big_integer: {
                big_integer n;
                detail::decode_value(d_, n, unbounded_integer{});
                check();
                detail::append_big_integer(out, n);
                return out;
            }
            case kind::integer: break;
        }
        wide n = 0;
        if (const auto width = offset_bits(type)) {
            n = type.lo + d_.bits(*width);
        } else if (type.lo < 0) {
            using limits = std::numeric_limits<std::int64_t>;
            std::int64_t v = 0;
            detail::decode_value(d_, v, integer<limits::min(), limits::max()>{});
            n = v;
        } else {
            n = d_.uinteger();
        }
        check();
        if (n < type.lo || n > type.hi) d_.fail(errc::value_out_of_range);
        check();
        return schema::to_string(n);
    }

    xml_codec::state& codec_;
    std::vector<std::byte> storage_;
    arena memory_;
    detail::decoder d_;
    bool pretty_;
    std::string out_;
    std::string default_;
    std::map<std::string, std::string> prefixes_;  // by namespace
    std::vector<std::string> path_;
};

}  // namespace

xml_codec::xml_codec(const std::filesystem::path& schema, std::vector<std::filesystem::path> search)
    : state_(std::make_unique<state>(schema, std::move(search))) {}
xml_codec::~xml_codec() = default;
xml_codec::xml_codec(xml_codec&&) noexcept = default;
xml_codec& xml_codec::operator=(xml_codec&&) noexcept = default;

std::vector<std::uint8_t> xml_codec::encode(std::string_view xml, content what) {
    if (xml.contains('\0')) throw document_error("not UTF-8 text: it contains a zero byte");
    // Without parse_escapes, because pugixml would let unknown entities through as text.
    constexpr unsigned options = pugi::parse_cdata | pugi::parse_ws_pcdata | pugi::parse_eol | pugi::parse_doctype |
                                 pugi::parse_wconv_attribute;
    pugi::xml_document document;
    if (const auto result = document.load_buffer(xml.data(), xml.size(), options, pugi::encoding_utf8); !result) {
        const auto before = xml.substr(0, static_cast<std::size_t>(std::max<std::ptrdiff_t>(result.offset, 0)));
        throw document_error(
            std::format("line {}: {}", 1 + std::ranges::count(before, '\n'), result.description()));
    }
    pugi::xml_node root;
    for (const auto node : document.children()) {
        if (node.type() == pugi::node_doctype) {
            // It could define entities and default values.
            if (std::string_view(node.value()).contains('[')) throw document_error("an internal DTD is not supported");
        } else if (node.type() == pugi::node_element) {
            if (root) throw document_error("more than one root element");
            root = node;
        } else if (!is_blank(node.value())) {
            throw document_error("text outside of the root element");
        }
    }
    if (!root) throw document_error("no root element");
    for (std::vector<std::uint8_t> out(xml.size() + 64);; out.resize(out.size() * 2)) {
        if (const auto size = encoder(*state_, xml, out).run(root, what)) {
            out.resize(*size);
            return out;
        }
    }
}

std::string xml_codec::decode(std::span<const std::uint8_t> exi, content what, layout form) {
    return decoder(*state_, exi, form).run(what);
}

}  // namespace mexido
