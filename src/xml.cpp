// Walks through a document along the grammars of its schema. The values are left to values.cpp.

#include "mexido/xml.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <format>
#include <map>
#include <optional>
#include <ranges>
#include <set>
#include <utility>

#include <pugixml.hpp>

#include "automaton.hpp"
#include "grammar.hpp"
#include "mexido/codec.hpp"
#include "names.hpp"
#include "text.hpp"
#include "values.hpp"
#include "xsd.hpp"

namespace mexido {
namespace {

using schema::automaton;
using schema::complex_type;
using schema::particle;
using schema::production;
using schema::qname;
using schema::type_ref;
using event = schema::production::event;

constexpr std::string_view xsi = name_table::xsi;
const qname xsi_type{std::string(xsi), "type"};
const qname xsi_nil{std::string(xsi), "nil"};

/// Types may contain themselves, and each level takes stack.
constexpr std::size_t max_depth = 256;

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

// --- grammars ----------------------------------------------------------------

/// What follows the declared events in the first state of an element: EE unless that is declared,
/// AT(xsi:type), AT(xsi:nil), AT(*), AT(*) untyped, SE(*) and CH untyped (EXI 8.5.4.4.1). That
/// takes 3 bits with and without the EE. Only the first three are used here.
constexpr unsigned undeclared_bits = detail::undeclared_bits;

/// How an element starts, as far as undeclared events are concerned.
struct first_state {
    std::size_t count;  // of declared events
    bool can_end;

    unsigned width() const { return schema::code_width(count + 1); }
    std::uint32_t type_code() const { return can_end ? 0 : 1; }
};

/// The grammar of an element that the schema does not know (EXI 8.4.3). It learns: what occurred
/// once gets a short code. The latest addition has code 0.
struct built_in {
    struct entry {
        event what;
        qname name{};
        friend bool operator==(const entry&, const entry&) = default;
    };
    struct state {
        std::vector<entry> known{};

        unsigned width() const { return schema::code_width(known.size() + 1); }
        std::optional<std::uint32_t> code(const entry& e) const {
            const auto at = std::ranges::find(known, e);
            if (at == known.end()) return std::nullopt;
            return static_cast<std::uint32_t>(known.end() - at - 1);
        }
    };
    state start{};                  // until the first content
    state content{{{event::end}}};  // after that

    /// The codes of what is not known yet: EE, AT(*), SE(*), CH, or later just SE(*), CH.
    static constexpr unsigned start_bits = 2;
    static constexpr unsigned content_bits = 1;
};

const std::string& reason(const particle& p) {
    static const std::string unknown = "it is not supported";
    return p.why.empty() ? unknown : p.why;
}

std::string expected(const automaton::state& s) {
    std::string out;
    for (const auto& p : s.productions) {
        if (!out.empty()) out += ", ";
        switch (p.what) {
            case event::attribute: out += "attribute " + p.of->name.local; break;
            case event::any_attribute: out += "other attributes"; break;
            case event::element: out += p.of->name.local; break;
            case event::any_element: out += "any element"; break;
            case event::end: out += "the end of the element"; break;
            case event::value:
            case event::text: out += "text"; break;
        }
    }
    return out;
}

/// The production that a name leads to. Declared names come before wildcards.
std::optional<std::size_t> find(const automaton::state& s, const complex_type& type, const qname& name,
                                bool is_attribute) {
    std::optional<std::size_t> any;
    for (std::size_t code = 0; code < s.productions.size(); ++code) {
        const auto& p = s.productions[code];
        if (p.what == (is_attribute ? event::attribute : event::element) && p.of->name == name) return code;
        if (p.what != (is_attribute ? event::any_attribute : event::any_element) || any) continue;
        const auto& allowed = is_attribute ? *type.any_attribute : *p.of->any;
        if (p.uri ? *p.uri == name.uri : allowed.matches(name.uri)) any = code;
    }
    return any;
}

bool accepts_empty(const particle& p) {
    return p.default_value || values::normalized(*p.type.simple, "").has_value();
}

bool has_fixed_value(const particle& p, std::string_view text) {
    if (!p.fixed) return true;
    const auto value = values::normalized(*p.type.simple, text);
    return value && value == values::normalized(*p.type.simple, *p.default_value);
}

bool is_derived(const type_ref& type, const type_ref& from) {
    if (from.complex) {
        if (from.complex == type.complex || (from.complex->name == qname{std::string(schema::xs), "anyType"})) return true;
        return type.complex && !from.complex->anonymous && std::ranges::contains(type.complex->bases, from.complex->name);
    }
    if (!type.simple) {  // it may still be a simple type with attributes
        if (type.complex->bases.empty()) return false;
        const auto& bases = type.complex->bases;
        return std::ranges::contains(bases, from.simple->name) ||
               (from.simple->bases.empty() && type.complex->content.items.size() == 1 &&
                type.complex->content.items[0].text);
    }
    if (from.simple->bases.empty() || *type.simple == *from.simple) return true;  // anySimpleType
    if (std::ranges::contains(type.simple->bases, from.simple->name)) return true;
    return from.simple->base == schema::kind::any_of &&
           std::ranges::any_of(from.simple->members, [&](const auto& m) { return is_derived(type, {.simple = m}); });
}

/// EXI does not check how often the items of an xs:all occur. Returns what is wrong.
std::string check_all(const automaton& g, const std::vector<std::size_t>& items) {
    for (const auto& c : g.all_items()) {
        const auto count = std::ranges::count_if(items, [&](std::size_t i) { return i >= c.first && i < c.last; });
        if (std::cmp_less(count, c.min) && !items.empty()) return std::format("'{}' is missing", c.name);
        if (std::cmp_less(count, c.min) && g.type().content.items[0].min > 0) return std::format("'{}' is missing", c.name);
        if (std::cmp_greater(count, c.max)) return std::format("too many '{}'", c.name);
    }
    return {};
}

}  // namespace

struct xml_codec::state {
    schema::schema_set schemas;
    schema::roots document;
    schema::roots fragment;
    name_table names;
    std::map<std::pair<const complex_type*, bool>, std::unique_ptr<automaton>> grammars{};
    std::map<qname, particle> elements[2]{};  // that start a document or a fragment

    state(const std::filesystem::path& file, std::vector<std::filesystem::path> search)
        : schemas(file, std::move(search), {}, true),
          document(document_roots(schemas)),
          fragment(fragment_roots(schemas)),
          names(schemas.names()) {}

    /// With `nil`, for an element that has xsi:nil="true".
    automaton& grammar_of(const complex_type& type, bool nil) {
        auto& g = grammars[{&type, nil}];
        if (!g) g = std::make_unique<automaton>(type, nil);
        return *g;
    }

    first_state first_of(const type_ref& type) {
        if (type.simple) return {1, false};
        const auto& s = grammar_of(*type.complex, false).at(0);
        return {s.productions.size(), s.find(event::end) != nullptr};
    }

    const schema::roots& roots(content what) const { return what == content::document ? document : fragment; }

    const particle& root(const qname& name, content what) {
        auto& known = elements[what == content::fragment];
        if (const auto found = known.find(name); found != known.end()) return found->second;
        return known.emplace(name, what == content::document ? schemas.element(name) : schemas.fragment_element(name))
            .first->second;
    }

    /// The declaration that a wildcard leads to, or null.
    const particle* global(const qname& name) {
        return schemas.globals().contains(name) ? &root(name, content::document) : nullptr;
    }
};

namespace {

// ============================================================================
// XML to EXI
// ============================================================================

class encoder {
public:
    encoder(xml_codec::state& codec, std::string_view source, std::span<std::uint8_t> out)
        : codec_(codec), source_(source), w_(out), names_(codec.names) {}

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
        declared(root, codec_.root(name, what));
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
    struct attribute_list {
        std::optional<std::string> type{};  // xsi:type
        std::optional<bool> nil{};          // xsi:nil
        std::vector<attribute> others{};    // in the order of EXI
    };

    /// The content of an element: text and elements in turn.
    struct piece {
        std::string text{};
        pugi::xml_node element{};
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

    attribute_list attributes(pugi::xml_node node) const {
        attribute_list out;
        for (const auto a : node.attributes()) {
            const std::string_view name = a.name();
            if (name == "xmlns" || name.starts_with("xmlns:")) continue;
            auto resolved = resolve(node, name, true);
            auto value = text(node, a.value());
            if (resolved == xsi_type) {
                out.type = trimmed(value);
            } else if (resolved == xsi_nil) {
                const auto word = trimmed(value);
                if (word != "true" && word != "false" && word != "1" && word != "0") {
                    fail(node, std::format("xsi:nil is '{}', which is not a boolean", shortened(value)));
                }
                out.nil = word == "true" || word == "1";
            } else if (resolved.uri == xsi) {
                if (resolved.local == "schemaLocation" || resolved.local == "noNamespaceSchemaLocation") continue;
                fail(node, std::format("unknown attribute xsi:{}", resolved.local));
            } else {
                out.others.push_back({std::move(resolved), std::move(value)});
            }
        }
        std::ranges::sort(out.others, {}, &attribute::name);
        const auto twice = std::ranges::adjacent_find(out.others, {}, &attribute::name);
        if (twice != out.others.end()) fail(node, std::format("two attributes '{}'", twice->name.local));
        return out;
    }

    /// White space between elements means nothing, and is left out.
    std::vector<piece> pieces(pugi::xml_node node) const {
        std::vector<piece> out(1);
        for (const auto child : node.children()) {
            if (child.type() == pugi::node_pcdata) {
                out.back().text += text(node, child.value());
            } else if (child.type() == pugi::node_cdata) {
                if (!is_xml_text(child.value())) fail(node, "invalid character");
                out.back().text += child.value();
            } else if (child.type() == pugi::node_element) {
                out.back().element = child;
                out.emplace_back();
            }
        }
        for (auto& p : out) {
            if (out.size() > 1 && is_blank(p.text)) p.text.clear();
        }
        return out;
    }

    /// The text of an element that must not contain others.
    std::string only_text(pugi::xml_node node) const {
        auto all = pieces(node);
        if (all.size() > 1) fail(all[0].element, std::format("'{}' only allows text", node.name()));
        return std::move(all[0].text);
    }

    void check_empty(pugi::xml_node node) const {
        const auto all = pieces(node);
        if (all.size() > 1 || !is_blank(all[0].text)) fail(node, "must be empty, because of xsi:nil");
    }

    void value(pugi::xml_node node, const particle& p, const std::string& raw) {
        try {
            values::write(w_, *p.type.simple, raw);
        } catch (const values::invalid_value& e) {
            const std::string_view why = e.what();
            fail(node, why.contains('\'') ? std::string(why) : std::format("'{}' is {}", shortened(raw), why));
        }
        if (!has_fixed_value(p, raw)) fail(node, std::format("must have the fixed value '{}'", *p.default_value));
    }

    // --- elements that the schema declares

    void declared(pugi::xml_node node, const particle& p) {
        if (!p.type) fail(node, reason(p));
        typed(node, p, p.type, attributes(node));
    }

    /// `type` is that of p, or the one that xsi:type has already changed it to.
    void typed(pugi::xml_node node, const particle& p, type_ref type, const attribute_list& a) {
        if (++depth_ > max_depth) fail(node, std::format("more than {} levels of elements", max_depth));
        check_supported(node, type);
        if (a.type) {
            undeclared(type, codec_.first_of(type).type_code());
            auto target = named_type(node, *a.type);
            if (!is_derived(target, type)) fail(node, std::format("the type '{}' is not derived from that of the schema", *a.type));
            type = std::move(target);
            check_supported(node, type);
        }
        if (type.complex && type.complex->abstract) {
            fail(node, std::format("the type '{}' is abstract, so xsi:type must name another", type.complex->name.local));
        }
        if (a.nil && !p.nillable) fail(node, "xsi:nil is only for elements that the schema declares as nillable");
        const bool nil = a.nil.value_or(false);  // "false" says nothing, and EXIficient drops it too
        if (nil) {
            undeclared(type, codec_.first_of(type).type_code() + 1);
            w_.bits(1, 1);
            check_empty(node);
        }
        if (type.complex) {
            structure(node, codec_.grammar_of(*type.complex, nil), a.others, nil);
        } else {
            if (!a.others.empty()) fail(node, std::format("unexpected attribute '{}'", a.others[0].name.local));
            if (nil) {
                w_.bits(0, 1);
            } else {
                simple(node, p, type);
            }
        }
        --depth_;
    }

    void check_supported(pugi::xml_node node, const type_ref& type) const {
        if (type.complex && !type.complex->why.empty()) fail(node, type.complex->why);
    }

    void undeclared(const type_ref& type, std::uint32_t code) {
        const auto first = codec_.first_of(type);
        w_.bits(static_cast<std::uint32_t>(first.count), first.width());
        w_.bits(code, undeclared_bits);
    }

    /// Writes the value of xsi:type.
    type_ref named_type(pugi::xml_node node, const std::string& text) {
        const auto name = resolve(node, text, false);
        auto out = codec_.schemas.find_type(name);
        if (!out) fail(node, std::format("xsi:type names the unknown type '{}'", shortened(text)));
        names_.write(w_, name);
        return out;
    }

    void simple(pugi::xml_node node, const particle& p, const type_ref& type) {
        auto as = p;
        as.type = type;
        const auto content = only_text(node);
        if (content.empty() && accepts_empty(as)) {  // Canonical EXI 4.3.1, as in codec.hpp
            w_.bits(1, 1);
            return w_.bits(detail::undeclared_end, undeclared_bits);
        }
        w_.bits(0, 1);
        value(node, as, content);
        w_.bits(0, 1);
    }

    void structure(pugi::xml_node node, automaton& g, const std::vector<attribute>& others, bool nil) {
        std::size_t at = 0;
        std::vector<std::size_t> items;  // the leaves that occurred
        const auto take = [&](std::size_t code) -> const production& {
            const auto& s = g.at(at);
            w_.bits(static_cast<std::uint32_t>(code), s.width());
            at = g.follow(at, code);
            return s.productions[code];
        };
        const auto code_of = [&](event what) -> std::optional<std::size_t> {
            const auto& s = g.at(at);
            const auto* p = s.find(what);
            if (p == nullptr) return std::nullopt;
            return static_cast<std::size_t>(p - s.productions.data());
        };

        for (const auto& a : others) {
            const auto code = find(g.at(at), g.type(), a.name, true);
            if (!code) {
                fail(node, std::format("unexpected attribute '{}', expected {}", a.name.local, expected(g.at(at))));
            }
            const auto& p = take(*code);
            if (p.what == event::attribute) {
                value(node, *p.of, a.value);
                continue;
            }
            p.uri ? names_.write_local(w_, a.name) : names_.write(w_, a.name);
            if (const auto known = codec_.schemas.find_attribute(a.name)) {
                value(node, *known, a.value);
            } else {
                values::write_string(w_, a.value);
            }
        }
        if (nil) {
            const auto code = code_of(event::end);
            if (!code) fail(node, std::format("expected {}", expected(g.at(at))));
            take(*code);
            return;
        }
        if (const auto code = code_of(event::value)) {
            const auto& of = *g.at(at).productions[*code].of;
            const auto content = only_text(node);
            if (content.empty() && accepts_empty(of)) {
                const auto& s = g.at(at);
                w_.bits(static_cast<std::uint32_t>(s.productions.size()), s.width());
                return w_.bits(detail::undeclared_end, undeclared_bits);
            }
            take(*code);
            value(node, of, content);
        } else {
            for (const auto& [content, child] : pieces(node)) {
                if (!content.empty() && (g.type().mixed || !is_blank(content))) {
                    const auto text_code = code_of(event::text);
                    if (!text_code) {
                        fail(node, g.type().mixed ? std::format("expected {}", expected(g.at(at)))
                                                  : std::format("unexpected text '{}'", shortened(trimmed(content))));
                    }
                    take(*text_code);
                    values::write_string(w_, content);
                }
                if (!child) break;
                const auto name = name_of(child);
                const auto next = find(g.at(at), g.type(), name, false);
                if (!next) {
                    fail(child, std::format("'{}' in the namespace '{}' is not allowed here, expected {}", name.local,
                                            name.uri, expected(g.at(at))));
                }
                const auto& p = take(*next);
                items.push_back(p.item);
                if (p.what == event::element) {
                    declared(child, *p.of);
                } else {
                    p.uri ? names_.write_local(w_, name) : names_.write(w_, name);
                    any(child, name);
                }
                if (!w_.ok()) return;
            }
            if (const auto wrong = check_all(g, items); !wrong.empty()) fail(node, wrong);
        }
        const auto end = code_of(event::end);
        if (!end) fail(node, std::format("expected {}", expected(g.at(at))));
        take(*end);
    }

    // --- elements that a wildcard lets through

    void any(pugi::xml_node node, const qname& name) {
        if (const auto* p = codec_.global(name)) return declared(node, *p);
        if (++depth_ > max_depth) fail(node, std::format("more than {} levels of elements", max_depth));
        auto& g = learned_[name];  // stays valid when others are added
        auto a = attributes(node);
        const auto attribute_event = [&](const qname& attribute_name) {
            const built_in::entry e{event::attribute, attribute_name};
            if (const auto code = g.start.code(e)) return w_.bits(*code, g.start.width());
            w_.bits(static_cast<std::uint32_t>(g.start.known.size()), g.start.width());
            w_.bits(1, built_in::start_bits);
            names_.write(w_, attribute_name);
            g.start.known.push_back(e);
        };
        if (a.type) {
            attribute_event(xsi_type);
            const auto type = named_type(node, *a.type);
            a.type.reset();
            typed(node, {.name = name, .type = type, .nillable = true}, type, a);
            --depth_;
            return;
        }
        if (a.nil) {
            attribute_event(xsi_nil);
            values::write_string(w_, *a.nil ? "true" : "false");
        }
        for (const auto& [attribute_name, content] : a.others) {
            attribute_event(attribute_name);
            values::write_string(w_, content);
        }
        bool started = false;  // the content
        const auto content_event = [&](built_in::entry e, std::uint32_t second) {
            auto& s = started ? g.content : g.start;
            const bool is_known = s.code(e).has_value();
            w_.bits(s.code(e).value_or(static_cast<std::uint32_t>(s.known.size())), s.width());
            if (!is_known) {
                w_.bits(started ? second - 2 : second, started ? built_in::content_bits : built_in::start_bits);
                if (e.what == event::element) names_.write(w_, e.name);
                s.known.push_back(std::move(e));
            }
            started = true;
        };
        for (const auto& [content, child] : pieces(node)) {
            if (!content.empty()) {
                content_event({event::text}, 3);
                values::write_string(w_, content);
            }
            if (!child) break;
            const auto child_name = name_of(child);
            content_event({event::element, child_name}, 2);
            any(child, child_name);
            if (!w_.ok()) return;
        }
        content_event({event::end}, 0);
        --depth_;
    }

    xml_codec::state& codec_;
    std::string_view source_;
    bit_writer w_;
    names names_;
    std::map<qname, built_in> learned_{};
    std::size_t depth_ = 0;
};

// ============================================================================
// EXI to XML
// ============================================================================

/// Thrown when a name without namespace must be written where there is a default namespace.
struct default_namespace_in_the_way {};

class decoder {
public:
    decoder(xml_codec::state& codec, std::span<const std::uint8_t> in, layout form, bool use_default)
        : codec_(codec), r_(in), names_(codec.names), pretty_(form == layout::pretty), use_default_(use_default) {}

    std::string run(content what) {
        const auto& roots = codec_.roots(what);
        if (r_.bits(8) != detail::header) r_.fail(errc::bad_header);
        const auto code = r_.bits(roots.width);
        check();
        const auto root = std::ranges::find(roots.codes, code, &std::pair<const qname, std::size_t>::second);
        if (root == roots.codes.end()) fail(to_string(errc::unknown_root));
        const auto& name = root->first;
        const auto& p = codec_.root(name, what);

        // The namespace declarations are only known afterwards; they go right after the first name.
        const auto default_uri = use_default_ ? name.uri : "";
        const auto tag = tag_of(name, default_uri);
        out_ = "<" + tag;
        const auto declarations = out_.size();
        enter(name.local);
        declared(p, tag, default_uri);
        leave();
        if (roots.end && r_.bits(roots.width) != *roots.end) r_.fail(errc::trailing_data);
        if (r_.ok() && r_.remaining() >= 8) r_.fail(errc::trailing_data);
        check();

        std::string added;
        const auto declare = [&](std::string_view attribute, std::string_view uri) {
            added += std::format(" {}=\"", attribute);
            append_escaped(added, uri, true);
            added += '"';
        };
        if (!default_uri.empty()) declare("xmlns", default_uri);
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
        if (!r_.ok()) fail(std::format("{} at bit {}", to_string(r_.error().code), r_.error().bit));
    }
    [[noreturn]] void fail(errc code) {
        r_.fail(code);
        check();
        std::unreachable();
    }

    void enter(const std::string& name) {
        path_.push_back(name);
        if (path_.size() > max_depth) fail(std::format("more than {} levels of elements", max_depth));
    }
    void leave() { path_.pop_back(); }

    // --- names

    const std::string& prefix_of(const std::string& uri) {
        static const std::string xml = "xml";
        if (uri == name_table::xml) return xml;
        const auto [at, added] = prefixes_.try_emplace(uri);
        if (!added) return at->second;
        const auto usable = [&](std::string_view prefix) {
            return prefix != "xml" && std::ranges::count(prefixes_ | std::views::values, prefix) == 0;
        };
        std::string prefix = uri == xsi && usable("xsi") ? "xsi" : "";
        for (const auto a : codec_.schemas.main().attributes()) {
            const std::string_view name = a.name();
            if (prefix.empty() && name.starts_with("xmlns:") && uri == a.value() && usable(name.substr(6))) {
                prefix = name.substr(6);
            }
        }
        for (int i = 1; prefix.empty(); ++i) {
            if (const auto candidate = std::format("ns{}", i); usable(candidate)) prefix = candidate;
        }
        return at->second = prefix;
    }

    std::string tag_of(const qname& name, const std::string& inherited) {
        return name.uri == inherited || name.uri.empty() ? name.local : prefix_of(name.uri) + ":" + name.local;
    }

    /// Of an element or attribute that a wildcard let through, or a type.
    qname read_name(const std::string* uri) {
        auto name = uri ? names_.read_local(r_, *uri) : names_.read(r_);
        check();
        if (!is_xml_name(name.local) || !is_xml_text(name.uri) || name.uri == "http://www.w3.org/2000/xmlns/") {
            fail("a name contains a character that XML does not allow");
        }
        return name;
    }

    // --- output

    using attribute_list = std::vector<std::pair<qname, std::string>>;

    void put_attribute(std::string_view name, std::string_view value) {
        out_ += std::format(" {}=\"", name);
        append_escaped(out_, value, true);
        out_ += '"';
    }

    /// In a fixed order, because EXI has more than one way to write them.
    void put_attributes(attribute_list& all) {
        std::ranges::sort(all);
        for (std::size_t i = 0; i < all.size(); ++i) {
            const auto& [name, value] = all[i];
            if (i > 0 && all[i - 1].first == name) fail(std::format("two attributes '{}'", name.local));
            put_attribute(name.uri.empty() ? name.local : prefix_of(name.uri) + ":" + name.local, value);
        }
    }

    void put_type(const qname& name, const std::string& inherited) {
        if (name.uri.empty() && !inherited.empty()) throw default_namespace_in_the_way{};
        put_attribute(prefix_of(std::string(xsi)) + ":type", tag_of(name, inherited));
    }
    void put_nil(bool nil) { put_attribute(prefix_of(std::string(xsi)) + ":nil", nil ? "true" : "false"); }

    /// Collects the content of one element. White space next to elements means nothing, and the
    /// encoder would drop it.
    struct content_writer {
        decoder& d;
        const std::string& tag;
        const std::string& inherited;
        bool indent;
        std::string text{};
        bool open = true;  // the start tag
        bool has_elements = false;

        void close_tag() {
            if (std::exchange(open, false)) d.out_ += '>';
        }
        void flush(bool keep_blank) {
            if (!text.empty() && (keep_blank || !is_blank(text))) {
                close_tag();
                append_escaped(d.out_, text, false);
            }
            text.clear();
        }
        void new_line(std::size_t depth) const {
            if (indent) d.out_ += '\n' + std::string(depth * 2, ' ');
        }
        /// Writes "<name" and calls `inside` for the rest.
        void element(const qname& name, auto inside) {
            flush(false);
            close_tag();
            has_elements = true;
            new_line(d.path_.size());
            const auto child_tag = d.tag_of(name, inherited);
            const bool undeclare = name.uri.empty() && !inherited.empty();
            d.out_ += '<' + child_tag + (undeclare ? " xmlns=\"\"" : "");
            d.enter(name.local);
            inside(child_tag, undeclare ? std::string() : inherited);
            d.leave();
        }
        void end() {
            flush(!has_elements);
            if (has_elements) new_line(d.path_.size() - 1);
            d.out_ += open ? "/>" : std::format("</{}>", tag);
        }
    };

    std::string value(const particle& p) {
        std::string out;
        try {
            out = values::read(r_, *p.type.simple);
        } catch (const values::invalid_value& e) {
            fail(std::format("a value is {}", e.what()));
        }
        check();
        if (!has_fixed_value(p, out)) fail(std::format("must have the fixed value '{}'", *p.default_value));
        return out;
    }

    std::string string() {
        auto out = values::read_string(r_);
        check();
        if (!is_xml_text(out)) fail("a string contains a character that XML does not allow");
        return out;
    }

    // --- elements that the schema declares. All of these write what follows "<name".

    void declared(const particle& p, const std::string& tag, const std::string& inherited) {
        if (!p.type) fail(reason(p));
        typed(p, p.type, tag, inherited);
    }

    void typed(const particle& p, type_ref type, const std::string& tag, const std::string& inherited) {
        if (type.complex && !type.complex->why.empty()) fail(type.complex->why);
        // Look for the events that change the grammar: xsi:type, then xsi:nil.
        bool has_type = std::exchange(after_type_, false), has_nil = false, nil = false;
        for (;;) {
            const auto first = codec_.first_of(type);
            const auto code = r_.bits(first.width());
            check();
            if (code > first.count) fail(errc::invalid_event_code);
            std::uint32_t second = 0;
            if (code == first.count) {
                second = r_.bits(undeclared_bits);
                check();
                if (second == first.type_code() && !has_type && !has_nil) {
                    has_type = true;
                    const auto name = read_name(nullptr);
                    auto target = codec_.schemas.find_type(name);
                    if (!target) fail(std::format("xsi:type names the unknown type '{}'", name.local));
                    if (!is_derived(target, type)) fail(std::format("the type '{}' is not derived from that of the schema", name.local));
                    type = std::move(target);
                    if (type.complex && !type.complex->why.empty()) fail(type.complex->why);
                    put_type(name, inherited);
                    continue;
                }
                if (second == first.type_code() + 1 && !has_nil && p.nillable) {
                    has_nil = true;
                    nil = r_.bits(1) != 0;
                    check();
                    if (!nil) continue;
                    put_nil(true);
                    if (type.complex) break;
                    if (r_.bits(1) != 0) r_.fail(errc::undeclared_content);
                    check();
                    out_ += "/>";
                    return;
                }
            }
            if (type.complex && type.complex->abstract) fail(errc::invalid_content);
            if (type.simple) return simple(p, type, code != 0, second, tag);
            return structure(codec_.grammar_of(*type.complex, false), code, second, tag, inherited);
        }
        if (type.complex->abstract) fail(errc::invalid_content);
        auto& g = codec_.grammar_of(*type.complex, true);
        const auto code = r_.bits(g.at(0).width());
        structure(g, code, 1, tag, inherited);
    }

    void simple(const particle& p, const type_ref& type, bool is_undeclared, std::uint32_t second,
                const std::string& tag) {
        auto as = p;
        as.type = type;
        std::string text;
        if (is_undeclared) {
            if (second != detail::undeclared_end || !accepts_empty(as)) fail(errc::undeclared_content);
        } else {
            text = value(as);
            if (text.empty() && !accepts_empty(as)) fail(errc::undeclared_content);
            if (r_.bits(1) != 0) fail(errc::undeclared_content);
        }
        check();
        out_ += text.empty() ? "" : ">";
        append_escaped(out_, text, false);
        out_ += text.empty() ? "/>" : std::format("</{}>", tag);
    }

    /// The first event code has already been read. `second` follows it if it is undeclared.
    void structure(automaton& g, std::uint32_t code, std::uint32_t second, const std::string& tag,
                   const std::string& inherited) {
        const bool pretty_outside = pretty_;
        pretty_ = pretty_ && !g.type().mixed;
        content_writer out{*this, tag, inherited, pretty_};
        attribute_list found;
        bool in_attributes = true;
        std::vector<std::size_t> items;
        for (std::size_t at = 0;;) {
            check();
            const auto& s = g.at(at);
            if (code > s.productions.size()) fail(errc::invalid_event_code);
            if (code == s.productions.size()) {
                const auto* text = s.find(event::value);
                if (!text || second != detail::undeclared_end || !accepts_empty(*text->of)) fail(errc::undeclared_content);
                put_attributes(found);
                break;
            }
            const auto& p = s.productions[code];
            at = g.follow(at, code);
            if (p.what != event::attribute && p.what != event::any_attribute && std::exchange(in_attributes, false)) {
                put_attributes(found);
            }
            switch (p.what) {
                case event::attribute: found.emplace_back(p.of->name, value(*p.of)); break;
                case event::any_attribute: {
                    auto name = read_name(p.uri);
                    const bool is_declared = std::ranges::contains(g.type().attributes, name, &particle::name);
                    if (is_declared || !g.type().any_attribute->matches(name.uri) || name.uri == xsi || name == qname{"", "xmlns"}) {
                        fail(errc::invalid_content);
                    }
                    const auto known = codec_.schemas.find_attribute(name);
                    auto content = known ? value(*known) : string();
                    found.emplace_back(std::move(name), std::move(content));
                    break;
                }
                case event::value: out.text = value(*p.of); break;
                case event::text: out.text += string(); break;
                case event::element:
                    items.push_back(p.item);
                    out.element(p.of->name, [&](const std::string& child, const std::string& uri) { declared(*p.of, child, uri); });
                    break;
                case event::any_element: {
                    const auto name = read_name(p.uri);
                    if (!p.of->any->matches(name.uri) || find(s, g.type(), name, false) != code) fail(errc::invalid_content);
                    items.push_back(p.item);
                    out.element(name, [&](const std::string& child, const std::string& uri) { any(name, child, uri); });
                    break;
                }
                case event::end: break;
            }
            if (p.what == event::end) break;
            const auto& next = g.at(at);
            code = r_.bits(next.width());
            if (code == next.productions.size() && next.find(event::value)) second = r_.bits(undeclared_bits);
        }
        if (const auto wrong = check_all(g, items); !wrong.empty()) fail(wrong);
        out.end();
        pretty_ = pretty_outside;
    }

    // --- elements that a wildcard let through

    void any(const qname& name, const std::string& tag, const std::string& inherited) {
        if (const auto* p = codec_.global(name)) return declared(*p, tag, inherited);
        auto& g = learned_[name];
        const bool pretty_outside = std::exchange(pretty_, false);
        content_writer out{*this, tag, inherited, false};
        attribute_list found;
        std::optional<bool> nil;
        bool started = false;
        for (;;) {
            auto& s = started ? g.content : g.start;
            const std::size_t code = r_.bits(s.width());
            check();
            if (code > s.known.size()) fail(errc::invalid_event_code);
            built_in::entry e{event::end};
            if (code < s.known.size()) {
                e = s.known[s.known.size() - 1 - code];
            } else {
                constexpr event kinds[]{event::end, event::attribute, event::element, event::text};
                e.what = kinds[started ? 2 + r_.bits(built_in::content_bits) : r_.bits(built_in::start_bits)];
                check();
                if (e.what == event::attribute || e.what == event::element) e.name = read_name(nullptr);
                if (s.code(e)) fail(errc::invalid_content);  // has a shorter code
                s.known.push_back(e);
            }
            if (e.what == event::attribute) {
                if (e.name == xsi_type) {
                    if (!found.empty() || nil) fail(errc::invalid_content);
                    const auto type_name = read_name(nullptr);
                    const auto type = codec_.schemas.find_type(type_name);
                    if (!type) fail(std::format("xsi:type names the unknown type '{}'", type_name.local));
                    put_type(type_name, inherited);
                    pretty_ = pretty_outside;
                    return after_type({.name = name, .type = type, .nillable = true}, tag, inherited);
                }
                auto content = string();
                if (e.name == xsi_nil) {
                    if (nil || !found.empty() || (content != "true" && content != "false")) fail(errc::invalid_content);
                    nil = content == "true";
                    put_nil(*nil);
                    continue;
                }
                if (e.name.uri == xsi || e.name == qname{"", "xmlns"}) fail(errc::invalid_content);
                found.emplace_back(e.name, std::move(content));
                continue;
            }
            if (!std::exchange(started, true)) put_attributes(found);
            if (e.what == event::end) break;
            if (e.what == event::text) {
                out.text += string();
            } else {
                out.element(e.name, [&](const std::string& child, const std::string& uri) { any(e.name, child, uri); });
            }
        }
        out.end();
        pretty_ = pretty_outside;
    }

    /// Like typed(), but xsi:type has already been there.
    void after_type(const particle& p, const std::string& tag, const std::string& inherited) {
        after_type_ = true;
        typed(p, p.type, tag, inherited);
    }

    xml_codec::state& codec_;
    bit_reader r_;
    names names_;
    std::map<qname, built_in> learned_{};
    bool pretty_;
    bool use_default_;
    bool after_type_ = false;
    std::string out_;
    std::map<std::string, std::string> prefixes_;  // by namespace
    std::vector<std::string> path_;
};

}  // namespace

xml_codec::xml_codec(const std::filesystem::path& schema, std::vector<std::filesystem::path> search)
    : state_(std::make_unique<state>(schema, std::move(search))) {}
xml_codec::~xml_codec() = default;
xml_codec::xml_codec(xml_codec&&) noexcept = default;
xml_codec& xml_codec::operator=(xml_codec&&) noexcept = default;

/// A part of the schema that is not supported only matters to documents that use it, and is only
/// noticed then.
static auto of_the_document(auto run) {
    try {
        return run();
    } catch (const schema_error& e) {
        throw document_error(e.what());
    }
}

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
        const auto size = of_the_document([&] { return encoder(*state_, xml, out).run(root, what); });
        if (size) {
            out.resize(*size);
            return out;
        }
    }
}

std::string xml_codec::decode(std::span<const std::uint8_t> exi, content what, layout form) {
    return of_the_document([&] {
        try {
            return decoder(*state_, exi, form, true).run(what);
        } catch (const default_namespace_in_the_way&) {
            return decoder(*state_, exi, form, false).run(what);
        }
    });
}

}  // namespace mexido
