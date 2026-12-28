#include "codec/codec_state.hpp"

#include <format>

namespace mexido {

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
                                bool is_attribute, bool validates) {
    std::optional<std::size_t> any;
    for (std::size_t code = 0; code < s.productions.size(); ++code) {
        const auto& p = s.productions[code];
        if (p.what == (is_attribute ? event::attribute : event::element) && p.of->name == name) return code;
        if (p.what != (is_attribute ? event::any_attribute : event::any_element) || any) continue;
        const auto& allowed = is_attribute ? *type.any_attribute : *p.of->any;
        if (p.uri ? *p.uri == name.uri : !validates || allowed.matches(name.uri)) any = code;
    }
    return any;
}

bool accepts_empty(const particle& p, const schema::simple_type& type) {
    return p.default_value || p.may_have_default || values::normalized(type, "").has_value();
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

automaton& xml_codec::state::grammar_of(const type_ref& type, bool nil) {
    // The grammar of a simple type is that of an element with nothing but a value, whichever it is.
    static const complex_type just_a_value = [] {
        complex_type out{};
        out.content.items.push_back({.name = {"", "value"}, .text = true});
        return out;
    }();
    const auto* const of = type.simple ? &just_a_value : type.complex;
    auto& g = grammars[{of, nil}];
    if (!g) g = std::make_unique<automaton>(*of, nil);
    return *g;
}

const particle& xml_codec::state::root(const qname& name, content what) {
    auto& known = elements[what == content::fragment];
    if (const auto found = known.find(name); found != known.end()) return found->second;
    return known.emplace(name, what == content::document ? schemas.element(name) : schemas.fragment_element(name))
        .first->second;
}

std::string doctype::to_xml() const {
    const auto quoted = [](std::string_view id) {
        const char quote = id.contains('"') ? '\'' : '"';
        return std::format(" {}{}{}", quote, id, quote);
    };
    std::string out = "<!DOCTYPE " + name;
    if (!public_id.empty()) out += " PUBLIC" + quoted(public_id);
    if (public_id.empty() && !system_id.empty()) out += " SYSTEM";
    if (!public_id.empty() || !system_id.empty()) out += quoted(system_id);
    if (!text.empty()) out += std::format(" [{}]", text);
    return out + ">";
}

std::optional<doctype> read_doctype(std::string_view text) {
    if (!is_xml_text(text)) return std::nullopt;
    doctype out;
    const auto skip_space = [&] { text.remove_prefix(std::min(text.find_first_not_of(white_space), text.size())); };
    const auto literal = [&](std::string& to) {
        skip_space();
        if (text.empty() || (text[0] != '"' && text[0] != '\'')) return false;
        const auto end = text.find(text[0], 1);
        if (end == text.npos) return false;
        to = text.substr(1, end - 1);
        text.remove_prefix(end + 1);
        return true;
    };
    skip_space();
    const auto end = std::min(text.find_first_of(" \t\r\n["), text.size());
    out.name = text.substr(0, end);
    text.remove_prefix(end);
    const auto colon = std::min(out.name.find(':'), out.name.size());
    const std::string_view name = out.name;
    if (colon < name.size() ? !is_xml_name(name.substr(0, colon)) || !is_xml_name(name.substr(colon + 1))
                            : !is_xml_name(name)) {
        return std::nullopt;
    }
    skip_space();
    if (text.starts_with("PUBLIC")) {
        text.remove_prefix(6);
        if (!literal(out.public_id) || !literal(out.system_id)) return std::nullopt;
    } else if (text.starts_with("SYSTEM")) {
        text.remove_prefix(6);
        if (!literal(out.system_id)) return std::nullopt;
    }
    skip_space();
    if (text.starts_with('[')) {
        const auto last = text.rfind(']');
        if (last == text.npos || !is_blank(text.substr(last + 1))) return std::nullopt;
        out.text = text.substr(1, last - 1);
    } else if (!text.empty()) {
        return std::nullopt;
    }
    return out;
}

}  // namespace mexido
