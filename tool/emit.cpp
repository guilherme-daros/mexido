#include "emit.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <utility>

#include "codec/codec_state.hpp"

namespace mexido::generator {
namespace {

using schema::kind;
using schema::particle;
using schema::qname;
using schema::schema_error;
using schema::wide;

constexpr auto keywords = std::to_array<std::string_view>(
    {"alignas",   "alignof",   "and",      "asm",      "auto",      "bool",     "break",    "case",     "catch",
     "char",      "class",     "const",    "continue", "default",   "delete",   "do",       "double",   "else",
     "enum",      "explicit",  "export",   "extern",   "false",     "float",    "for",      "friend",   "goto",
     "if",        "inline",    "int",      "long",     "mutable",   "namespace", "new",     "not",      "nullptr",
     "operator",  "or",        "private",  "protected", "public",   "register", "return",   "short",    "signed",
     "sizeof",    "static",    "struct",   "switch",   "template",  "this",     "throw",    "true",     "try",
     "typedef",   "union",     "unsigned", "using",    "virtual",   "void",     "volatile", "while",    "xor"});

constexpr bool is_lower(char c) { return c >= 'a' && c <= 'z'; }
constexpr bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }
constexpr char to_lower(char c) { return is_upper(c) ? static_cast<char>(c - 'A' + 'a') : c; }
constexpr char to_upper(char c) { return is_lower(c) ? static_cast<char>(c - 'a' + 'A') : c; }

std::string identifier(std::string text) {
    for (char& c : text) {
        const bool ascii = static_cast<unsigned char>(c) < 0x80;
        if (ascii && !is_lower(c) && !is_upper(c) && !is_digit(c)) c = '_';
    }
    if (text.empty() || is_digit(text[0])) text.insert(0, "_");
    if (std::ranges::contains(keywords, text)) text += '_';
    return text;
}

/// EVSEStatusCode -> evse_status_code
std::string snake(std::string_view name) {
    std::string out;
    const auto add = [&](char c) {
        if (c != '_' || !out.ends_with('_')) out += to_lower(c);
    };
    for (std::size_t i = 0; i < name.size(); ++i) {
        if (i > 0 && is_upper(name[i])) {
            const char before = name[i - 1];
            const bool word_follows = i + 1 < name.size() && is_lower(name[i + 1]);
            if (is_lower(before) || is_digit(before) || (is_upper(before) && word_follows)) add('_');
        }
        add(name[i]);
    }
    return identifier(out);
}

std::string type_name(const qname& name) {
    std::string out = name.local;
    if (out.size() > 4 && out.ends_with("Type")) out.resize(out.size() - 4);
    if (!out.empty()) out[0] = to_upper(out[0]);
    return identifier(out);
}

/// A C++ string literal.
std::string literal(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (static_cast<unsigned char>(c) < 0x20) {
            out += std::format("\\{:03o}", static_cast<int>(c));
            continue;
        }
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + '"';
}

/// The contents of a char16_t literal.
std::string characters(const std::vector<std::uint32_t>& all) {
    std::string out;
    for (const auto c : all) {
        const bool plain = c >= 0x20 && c < 0x7f && c != '"' && c != '\\';
        out += plain ? std::string(1, static_cast<char>(c)) : c < 0x80 ? std::format("\\{:03o}", c) : std::format("\\u{:04x}", c);
    }
    return out;
}

std::string join(const std::vector<std::string>& parts, std::string_view separator) {
    std::string out;
    for (const auto& part : parts) {
        if (&part != &parts.front()) out += separator;
        out += part;
    }
    return out;
}

template <class T>
bool has_duplicates(std::vector<T> items) {
    std::ranges::sort(items);
    return std::ranges::adjacent_find(items) != items.end();
}

std::string limit(std::uint32_t value, std::string_view prefix = "mexido::") {
    return value == schema::unbounded ? std::format("{}unbounded", prefix) : std::to_string(value);
}

std::vector<std::string> path_of(std::string_view cpp_namespace) {
    std::vector<std::string> out;
    for (const auto part : std::views::split(cpp_namespace, std::string_view("::"))) {
        out.emplace_back(part.begin(), part.end());
    }
    return out;
}

std::string without_extension(const std::string& header) { return header.substr(0, header.rfind('.')); }

/// True when no path from the first state to the end avoids this element.
bool always_present(const schema::grammar& g, int element) {
    std::set<std::size_t> seen;
    std::vector<std::size_t> todo{0};
    while (!todo.empty()) {
        const auto s = todo.back();
        todo.pop_back();
        if (!seen.insert(s).second) continue;
        for (const int symbol : g.states[s]) {
            if (symbol == schema::end_symbol) return false;
            if (symbol == element || symbol == schema::text_symbol) continue;
            const auto& o = g.occurrences[static_cast<std::size_t>(symbol)];
            todo.insert(todo.end(), {o.again, o.more, o.done});
        }
    }
    return true;
}

}  // namespace

emitter::emitter(std::vector<unit> units, exi_options options) : units_(std::move(units)), options_(std::move(options)) {
    check_options(options_);
    for (const auto& u : units_) bodies_[u.uri];
}

// --- naming ------------------------------------------------------------------

const unit& emitter::unit_of(const qname& name) const {
    const auto found = std::ranges::find(units_, name.uri, &unit::uri);
    if (found == units_.end()) {
        throw schema_error(std::format("{}: no C++ namespace configured for '{}'", name.local, name.uri));
    }
    return *found;
}

/// The shortest name of a type as seen from the namespace that uses it.
std::string emitter::reference(const qname& name, const std::string& user) {
    const auto& target = unit_of(name);
    if (name.uri != user) bodies_.at(user).includes.insert(target.header);
    const auto path = path_of(target.cpp_namespace);
    const auto from = path_of(unit_of({user, name.local}).cpp_namespace);
    std::string out;
    for (auto rest = std::ranges::mismatch(path, from).in1; rest != path.end(); ++rest) out += *rest + "::";
    return out + type_name(name);
}

std::string emitter::full_name(const qname& name) const {
    return std::format("{}::{}", unit_of(name).cpp_namespace, type_name(name));
}

void emitter::claim(const qname& name) {
    auto& names = bodies_.at(unit_of(name).uri).names;
    if (names.emplace(type_name(name), name).first->second != name) {
        throw schema_error(std::format("two types map to the C++ name {}", type_name(name)));
    }
}

// --- types -------------------------------------------------------------------

emitter::value emitter::describe(const schema::type_ref& type, const std::string& user) {
    if (type.complex) {
        const auto& t = *type.complex;
        if (structure(t)) return {reference(t.name, user), "mexido::structure"};
        forward(t, user);
        return {reference(t.name, user), "mexido::nested", true};
    }
    return describe_simple(representations_.instead_of(*type.simple).value_or(*type.simple), user);
}

/// Of a type that is written as itself. The items of a list may not be.
emitter::value emitter::describe_simple(const schema::simple_type& t, const std::string& user) {
    if (t.is_enumeration()) {
        enumeration(t);
        return {reference(t.name, user),
                std::format("mexido::enumeration<{}, {}>", t.values.size(), schema::code_width(t.values.size()))};
    }
    switch (t.base) {
        case kind::boolean: return {"bool", t.has_pattern ? "mexido::patterned_boolean" : "mexido::boolean"};
        case kind::string:
            if (!t.characters.empty()) {
                return {"std::string_view", std::format("mexido::restricted_string<{}, {}, u\"{}\">", t.min_length,
                                                        limit(t.max_length), characters(t.characters))};
            }
            [[fallthrough]];
        case kind::uri:
        case kind::any_of:
            return {"std::string_view", std::format("mexido::string<{}, {}>", t.min_length, limit(t.max_length))};
        case kind::hex:
        case kind::base64: {
            const bool fixed = t.min_length == t.max_length;
            return {fixed ? std::format("std::array<std::uint8_t, {}>", t.min_length) : "mexido::bytes",
                    std::format("mexido::binary<mexido::text::{}, {}, {}>", t.base == kind::hex ? "hex" : "base64",
                                t.min_length, limit(t.max_length))};
        }
        case kind::decimal: return {"mexido::decimal", "mexido::decimal_number"};
        case kind::floating: return {"mexido::floating", "mexido::floating_number"};
        case kind::date_time: {
            constexpr std::string_view forms[]{"date_time", "date", "time", "year", "year_month", "month", "month_day", "day"};
            return {"mexido::date_time",
                    std::format("mexido::date_value<mexido::date_form::{}>", forms[static_cast<std::size_t>(t.form)])};
        }
        case kind::list: {
            const auto item = describe({.simple = t.members[0]}, user);
            return {std::format("std::span<const {}>", item.type),
                    std::format("mexido::items<{}, {}, {}>", item.codec, t.min_length, limit(t.max_length))};
        }
        case kind::integer: return describe_integer(t);
    }
    std::unreachable();
}

emitter::value emitter::describe_integer(const schema::simple_type& t) const {
    if (t.lo == schema::lowest && t.hi == schema::highest) return {"mexido::big_integer", "mexido::unbounded_integer"};
    if (t.hi == schema::highest && (t.lo == 0 || t.lo == 1)) {
        return {"mexido::big_integer", std::format("mexido::unbounded_uinteger<{}>", schema::to_string(t.lo))};
    }
    const bool is_signed = t.lo < 0;
    int bits = 8;
    const auto lowest = [&] { return is_signed ? -(wide{1} << (bits - 1)) : wide{0}; };
    const auto highest = [&] { return (wide{1} << (is_signed ? bits - 1 : bits)) - 1; };
    while (bits <= 64 && (t.lo < lowest() || t.hi > highest())) bits *= 2;
    if (bits > 64) throw schema_error(t.name.local + ": has a limit, but does not fit into 64 bits");
    const auto cpp = std::format("std::{}int{}_t", is_signed ? "" : "u", bits);

    if (const auto width = schema::offset_bits(t)) {
        return {cpp, std::format("mexido::ranged<{}, {}, {}>", schema::to_string(t.lo), schema::to_string(t.hi), *width)};
    }
    const auto limits = std::format("std::numeric_limits<{}>", cpp);
    const auto lo = is_signed && t.lo == lowest() ? limits + "::min()" : schema::to_string(t.lo);
    const auto hi = t.hi == highest() ? limits + "::max()" : schema::to_string(t.hi);
    return {cpp, std::format("mexido::{}<{}, {}>", is_signed ? "integer" : "uinteger", lo, hi)};
}

/// EXI 8.5.4.4.2: in strict EXI, xsi:type only has a code where it can name another type.
bool emitter::is_replaceable(const schema::type_ref& type) {
    if (!options_.strict) return false;
    const bool out = (type.simple && type.simple->base == kind::any_of) || schemas_->has_named_subtypes(type);
    if (!type.complex) return out;
    const auto [known, added] = replaceable_.emplace(type.complex->name, out);
    if (!added && known->second != out) {
        throw schema_error(type.complex->name.local + ": only one of two schema sets derives a type from it, "
                                                      "which gives it two grammars in strict EXI");
    }
    return out;
}

/// The bits of an event code. Without strict, there is one more for what the schema does not declare.
unsigned emitter::width(const schema::grammar::state& s) const {
    return options_.strict ? schema::code_width(s.size()) : schema::grammar::width(s);
}

/// Wraps the type of an element that may have xsi:nil.
emitter::value emitter::nillable(value v, const schema::type_ref& type) {
    std::size_t attributes = 0;
    if (type.complex) {
        const auto& name = type.complex->name.local;
        if (v.recursive) throw schema_error(name + ": contains itself and is nillable, which is not supported");
        attributes = type.complex->attributes.size();
        if (std::ranges::any_of(type.complex->attributes, [](const particle& a) { return a.min > 0; })) {
            throw schema_error(name + ": is nillable but has required attributes, which is not supported");
        }
    }
    auto cpp = std::format("mexido::nillable<{}>", v.type);
    if (!options_.strict) return {std::move(cpp), std::format("mexido::or_nil<{}, {}>", v.codec, attributes)};
    return {std::move(cpp), std::format("mexido::strict_or_nil<{}, {}, {}>", v.codec, attributes, is_replaceable(type))};
}

void emitter::enumeration(const schema::simple_type& t) {
    if (const auto [known, added] = enumerations_.emplace(t.name, t); !added) {
        if (known->second != t) throw schema_error(t.name.local + ": differs between two schema sets");
        return;
    }
    claim(t.name);
    const auto name = type_name(t.name);
    std::vector<std::string> members;
    for (const auto& v : t.values) members.push_back(identifier(v));
    if (has_duplicates(members)) throw schema_error(name + ": enumeration values clash in C++");
    if (members.size() > 256) throw schema_error(name + ": more than 256 enumeration values");

    std::string text = std::format("enum class {} : std::uint8_t {{\n", name);
    for (const auto& m : members) text += std::format("    {},\n", m);
    text += std::format("}};\n\nconstexpr std::string_view to_string({} v) {{\n", name);
    text += std::format("    constexpr std::array<std::string_view, {}> names{{\n", members.size());
    for (const auto& v : t.values) text += std::format("        {},\n", literal(v));
    text +=
        "    };\n"
        "    const auto i = static_cast<std::size_t>(v);\n"
        "    return i < names.size() ? names[i] : \"?\";\n"
        "}";
    bodies_.at(t.name.uri).types.push_back(std::move(text));
}

/// Declares a type before it is complete.
void emitter::forward(const schema::complex_type& type, const std::string& user) {
    if (type.name.uri != user) {
        throw schema_error(type.name.local + ": contains itself by way of another namespace, which is not supported");
    }
    if (forward_.insert(&type).second) bodies_.at(user).types.push_back(std::format("struct {};", type_name(type.name)));
}

/// Returns false if the type is still being written, because it contains itself.
bool emitter::structure(const schema::complex_type& type) {
    const auto& xml_name = type.name;
    if (const auto known = structures_.find(xml_name); known != structures_.end()) {
        // Schema sets share types. Extra substitution group members would change them.
        if (known->second != &type && *known->second != type) {
            throw schema_error(xml_name.local + ": differs between two schema sets, or two types have this name");
        }
        is_replaceable({.complex = &type});
        return !open_.contains(known->second);
    }
    claim(xml_name);
    structures_.emplace(xml_name, &type);
    open_.insert(&type);
    const auto g = schema::build(type);
    std::vector<std::string> members, declarations, fields, names;
    std::map<int, std::size_t> numbers;  // element -> field
    const bool in_any_order = !type.content.items.empty() && type.content.items[0].what == particle::form::all;
    for (int index = 0; const auto& e : g.elements) {
        const int element = index++;
        if (!e.type) continue;  // opaque: keeps its event code, but has no C++ member
        const auto of_text = [&] {
            auto text = representations_.instead_of(*e.type.simple).value_or(*e.type.simple);
            // Empty text would be written as a missing event, which the engine cannot express.
            if (!options_.strict && !text.is_enumeration()) text.min_length = std::max(text.min_length, 1u);
            return describe_simple(text, xml_name.uri);
        };
        auto v = e.text ? of_text() : describe(e.type, xml_name.uri);
        if (e.nillable) v = nillable(std::move(v), e.type);
        auto& [cpp, codec, recursive] = v;
        const bool is_direct = options_.strict && e.type.simple && !e.nillable;
        if (e.attribute || e.text || (is_direct && !is_replaceable(e.type))) {
            codec = std::format("mexido::direct<{}>", codec);
        } else if (is_direct) {
            codec = std::format("mexido::replaceable<{}>", codec);
        }
        auto member = snake(e.name.local);
        if (e.text && std::ranges::contains(members, member)) member = "text_" + member;
        std::string_view shape = "mexido::required";
        std::string comment;
        if (e.max > 1) {
            shape = "mexido::list";
            cpp = std::format("std::span<const {}>", cpp);
        } else if (recursive) {
            shape = "mexido::pointer";
            cpp = std::format("const {}*", cpp);
        } else if (!always_present(g, element)) {
            shape = "mexido::optional";
            cpp = std::format("std::optional<{}>", cpp);
            if (in_any_order && !e.attribute && e.min > 0) comment = "required, but this is not checked";
        }
        if (e.default_value) comment = std::format("{}: {}", e.fixed ? "always" : "if absent", literal(*e.default_value));
        numbers[element] = fields.size();
        declarations.push_back(std::format("    {} {}{{}};{}{}\n", cpp, member, comment.empty() ? "" : "  // ", comment));
        fields.push_back(std::format("mexido::field<&{}::{}, {}, {}>", full_name(xml_name), member, shape, codec));
        names.push_back(literal(e.name.local));
        members.push_back(std::move(member));
    }
    if (has_duplicates(members)) throw schema_error(xml_name.local + ": two members have the same C++ name");
    auto& b = bodies_.at(xml_name.uri);
    b.types.push_back(std::format("struct {} {{\n{}}};", type_name(xml_name), join(declarations, "")));
    b.grammars.push_back(table(g, fields, names, numbers));
    dump_grammar(g);
    open_.erase(&type);
    return true;
}

std::string emitter::table(const schema::grammar& g, const std::vector<std::string>& fields,
                           const std::vector<std::string>& names, const std::map<int, std::size_t>& numbers) {
    std::vector<std::string> symbols, states, occurrences;
    const std::size_t most_fields = std::numeric_limits<std::int16_t>::max();
    const std::size_t most_states = std::numeric_limits<std::uint16_t>::max();
    if (fields.size() > most_fields || g.states.size() >= most_states) {
        throw schema_error(std::format("{}: has too many elements and attributes for a class", g.type->name.local));
    }
    bool is_wide = false;
    for (const auto& s : g.states) {
        is_wide = is_wide || s.size() > std::numeric_limits<std::uint8_t>::max() ||
                  symbols.size() > std::numeric_limits<std::uint16_t>::max();
        states.push_back(std::format("{{{}, {}, {}}}", width(s), s.size(), symbols.size()));
        for (const int symbol : s) {
            const auto number = numbers.find(symbol);
            symbols.push_back(symbol == schema::end_symbol ? "mexido::end_element"
                              : number != numbers.end()    ? std::to_string(number->second)
                                                           : "mexido::opaque_element");
        }
    }
    for (const int element : numbers | std::views::keys) {
        const auto& o = g.occurrences[static_cast<std::size_t>(element)];
        occurrences.push_back(std::format("{{{}, {}, {}, {}, {}}}", o.min, limit(o.max), o.again, o.more, o.done));
    }
    std::string channels;
    if (is_grouped()) {
        std::vector<std::string> all;
        for (const int element : numbers | std::views::keys) {
            const auto& e = g.elements[static_cast<std::size_t>(element)];
            all.push_back(e.text ? "mexido::own_channel" : std::to_string(channel(e.name)));
        }
        channels = std::format("    static constexpr std::array<std::uint16_t, {}> channels{{{{{}}}}};\n", all.size(), join(all, ", "));
    }
    std::string first;
    if (options_.strict) {
        // The first state may need a code for xsi:type or xsi:nil. Others can be equal to it, and do not.
        const auto& s = g.states[0];
        std::size_t wider = 0;
        if (schema::grammar::width(s) != width(s)) {
            wider = states.size();
            states.push_back(std::format("{{{}, {}, 0}}", schema::grammar::width(s), s.size()));
        }
        first = std::format("    static constexpr std::uint16_t first = {}, first_if_nillable = {};\n",
                            is_replaceable({.complex = g.type}) ? wider : 0, wider);
    }
    const auto array = [](std::string_view type, std::string_view name, const std::vector<std::string>& items) {
        return std::format("    static constexpr std::array<{}, {}> {}{{{{{}}}}};\n", type, items.size(), name,
                           join(items, ", "));
    };
    std::string out = std::format("template <>\nstruct mexido::grammar<{}> {{\n", full_name(g.type->name));
    out += std::format("    using fields = mexido::field_list<{}{}>;\n", fields.empty() ? "" : "\n        ",
                       join(fields, ",\n        "));
    out += array("std::string_view", "names", names);
    out += array("mexido::occurs", "occurrences", occurrences);
    out += array(is_wide ? "mexido::wide_state" : "mexido::state", "states", states);
    out += array("std::int16_t", "symbols", symbols);
    return out + channels + first + "};";
}

std::size_t emitter::channel(const qname& name) {
    const auto number = channels_.try_emplace(name, channels_.size()).first->second;
    if (number >= 0xffff) throw schema_error("too many elements and attributes for compression");
    return number;
}

void emitter::dump_grammar(const schema::grammar& g) {
    auto out = std::back_inserter(dump_);
    std::format_to(out, "{}  <{}>\n", type_name(g.type->name), g.type->name.uri);
    for (std::size_t i = 0; i < g.states.size(); ++i) {
        const auto& s = g.states[i];
        std::format_to(out, "  state {} ({} bits)\n", i, width(s));
        for (std::size_t code = 0; code < s.size(); ++code) {
            if (s[code] < 0) {
                std::format_to(out, "    {}  {}\n", code, s[code] == schema::end_symbol ? "EE" : "CH  (opaque)");
                continue;
            }
            const auto& o = g.occurrences[static_cast<std::size_t>(s[code])];
            const auto& e = g.elements[static_cast<std::size_t>(s[code])];
            const auto go = e.max > 1 ? std::format("x{}..{} -> {}/{}/{}", o.min, limit(o.max, ""), o.again, o.more,
                                                    o.done)
                                      : std::format("-> {}", o.done);
            const auto event = e.text ? "CH" : std::format("{}({})", e.attribute ? "AT" : "SE", e.name.local);
            std::format_to(out, "    {}  {} {}{}\n", code, event, go, e.type ? "" : "  (opaque)");
        }
        if (!options_.strict) std::format_to(out, "    {}  undeclared\n", s.size());
    }
    dump_ += '\n';
}

// --- roots -------------------------------------------------------------------

void emitter::add(schema::schema_set& schemas, const std::vector<std::string>& messages,
                  const std::vector<std::string>& fragments) {
    schemas_ = &schemas;
    representations_ = {options_.representations, schemas, false};
    for (const auto& [type, as] : options_.representations) {
        if (schemas.find_type({type.uri, type.local}).simple) represented_.insert({type.uri, type.local});
    }
    const auto& uri = unit_of({schemas.target_namespace(), "schema"}).uri;
    auto& b = bodies_.at(uri);
    std::vector<particle> elements;
    if (!messages.empty()) {
        for (const auto& name : messages) elements.push_back(schemas.element({uri, name}));
        b.messages = add_roots(uri, "schema", document_roots(schemas), elements);
    }
    elements.clear();
    if (!fragments.empty()) {
        for (const auto& name : fragments) elements.push_back(schemas.fragment_element({uri, name}));
        b.fragments = add_roots(uri, "fragment", fragment_roots(schemas), elements);
    }
}

/// Declares what a stream can start with. Returns the C++ types.
std::vector<std::string> emitter::add_roots(const std::string& uri, std::string_view name, const schema::roots& roots,
                                            const std::vector<particle>& elements) {
    std::vector<std::string> types, codes, names;
    for (const auto& e : elements) {
        if (!e.type.complex) throw schema_error(e.name.local + ": a message must have a complex type");
        if (options_.strict && e.nillable) throw schema_error(e.name.local + ": a nillable message is not supported in strict EXI");
        structure(*e.type.complex);
        types.push_back(reference(e.type.complex->name, uri));
        codes.push_back(std::to_string(roots.codes.at(e.name)));
        names.push_back(literal(e.name.local));
    }
    if (has_duplicates(types)) throw schema_error(uri + ": two messages share one type");

    constexpr std::string_view separator = ",\n        ";
    std::string text = roots.end ? "/// Elements encoded on their own, for signatures.\n" : "/// Complete messages.\n";
    text += std::format("struct {} {{\n", name);
    text += std::format("    static constexpr std::string_view uri = {};\n", literal(uri));
    text += std::format("    using message = std::variant<\n        {}>;\n", join(types, separator));
    text += std::format("    static constexpr unsigned root_bits = {};\n", roots.width);
    text += std::format("    static constexpr std::array<std::uint16_t, {}> root_codes{{{{\n        {}}}}};\n",
                        codes.size(), join(codes, ", "));
    text += std::format("    static constexpr std::array<std::string_view, {}> root_names{{{{\n        {}}}}};\n",
                        names.size(), join(names, separator));
    if (roots.end) text += std::format("    static constexpr std::uint16_t end_code = {};\n", *roots.end);
    if (options_.in_header || options_.cookie) {
        const auto start = header_of(*schemas_, options_, roots.end ? content::fragment : content::document);
        std::vector<std::string> bytes;
        for (const auto byte : start.bytes) bytes.push_back(std::format("0x{:02x}", byte));
        text += std::format("    static constexpr std::array<std::uint8_t, {}> header{{{{{}}}}};\n", bytes.size(), join(bytes, ", "));
        text += std::format("    static constexpr std::size_t header_bits = {};\n", start.bits);
    }
    if (is_grouped()) {
        std::vector<std::string> channels;
        for (const auto& e : elements) channels.push_back(std::to_string(channel(e.name)));
        text += std::format("    static constexpr std::array<std::uint16_t, {}> root_channels{{{{{}}}}};\n", channels.size(), join(channels, ", "));
        text += std::format("    static constexpr bool is_compressed = {};\n", options_.compression);
    }
    if (options_.byte_aligned) text += "    static constexpr bool byte_aligned = true;\n";
    bodies_.at(uri).types.push_back(text + "};");

    auto out = std::back_inserter(dump_);
    std::format_to(out, "{} <{}> ({} bits, {} elements)\n", name, uri, roots.width, roots.codes.size());
    for (std::size_t i = 0; i < codes.size(); ++i) {
        std::format_to(out, "    {}  SE({})\n", codes[i], elements[i].name.local);
    }
    dump_ += '\n';

    for (auto& t : types) t.erase(0, t.rfind(':') + 1);  // 0 when there is no colon
    return types;
}

// --- files -------------------------------------------------------------------

std::vector<emitter::function> emitter::encoders(const body& b) const {
    std::vector<function> out;
    const auto add = [&](const std::vector<std::string>& types, std::string_view suffix, std::string_view schema) {
        for (const auto& t : types) {
            out.push_back({std::format("std::expected<std::size_t, mexido::failure> encode{}(const {}& message, "
                                       "std::span<std::uint8_t> out{})",
                                       suffix, t, is_grouped() ? ", mexido::arena& work" : ""),
                           std::string(schema)});
        }
    };
    add(b.messages, "", "schema");
    add(b.fragments, "_fragment", "fragment");
    return out;
}

std::vector<emitter::function> emitter::decoders(const body& b) {
    std::vector<function> out;
    const auto add = [&](const std::vector<std::string>& types, std::string_view suffix, std::string_view schema) {
        if (types.empty()) return;
        out.push_back({std::format("std::expected<{}::message, mexido::failure> decode{}(\n"
                                   "    std::span<const std::uint8_t> in, mexido::arena& memory)",
                                   schema, suffix),
                       std::string(schema)});
    };
    add(b.messages, "", "schema");
    add(b.fragments, "_fragment", "fragment");
    return out;
}

std::string emitter::declarations(const body& b) const {
    std::string out = "/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.\n";
    if (is_grouped()) out += "/// `work` is only used meanwhile. See mexido/engine/compressed.hpp for how much that takes.\n";
    if (!b.fragments.empty()) out += "/// A fragment is the form in which an element is hashed for a signature.\n";
    for (const auto& f : encoders(b)) out += f.signature + ";\n";
    out += "\n/// Strings, binary values and lists in the result point into `memory`.";
    for (const auto& f : decoders(b)) out += "\n" + f.signature + ";";
    return out;
}

std::map<std::string, std::string> emitter::files() const {
    for (const auto& [type, as] : options_.representations) {
        if (represented_.contains({type.uri, type.local})) continue;
        throw schema_error(std::format("no schema has the simple type '{}' in the namespace '{}'", type.local, type.uri));
    }
    std::map<std::string, std::string> out;
    for (const auto& u : units_) {
        const auto& b = bodies_.at(u.uri);
        if (b.types.empty()) continue;
        const auto banner = std::format(
            "// Written by `mexido generate`. Do not edit.\n// XML namespace: {}\n", u.uri);
        const auto stem = without_extension(u.header);
        const auto grammar_header = stem + "_grammar.hpp";
        const auto include = [](std::string_view name) { return std::format("#include \"{}\"\n", name); };
        const bool roots = !b.messages.empty() || !b.fragments.empty();

        auto types = b.types;
        if (roots) types.push_back(declarations(b));
        auto& header = out["include/" + u.header];
        header = banner + "#pragma once\n\n";
        if (roots) {
            header += "#include <expected>\n#include <variant>\n\n";
            header += include("mexido/engine/arena.hpp") + include("mexido/engine/error.hpp");
        }
        header += include("mexido/engine/types.hpp");
        for (const auto& other : b.includes) header += include(other);
        header += std::format("\nnamespace {} {{\n\n{}\n\n}}  // namespace {}\n",
                              u.cpp_namespace, join(types, "\n\n"), u.cpp_namespace);

        auto& tables = out["include/" + grammar_header];
        tables = banner + "#pragma once\n\n" + include("mexido/engine/grammar.hpp") + include(u.header);
        for (const auto& other : b.includes) tables += include(without_extension(other) + "_grammar.hpp");
        tables += "\n" + join(b.grammars, "\n\n") + "\n";

        if (!roots) continue;
        const auto source = [&](std::string_view verb, const std::vector<function>& functions, std::string_view args) {
            auto& text = out[std::format("src/{}_{}.cpp", stem, verb)];
            text = banner + include(is_grouped() ? "mexido/engine/compressed.hpp" : "mexido/engine/codec.hpp") + include(grammar_header);
            text += std::format("\nnamespace {} {{\n", u.cpp_namespace);
            for (const auto& f : functions) {
                text += std::format("\n{} {{\n    return mexido::{}<{}>({});\n}}\n", f.signature, verb, f.schema, args);
            }
            text += std::format("\n}}  // namespace {}\n", u.cpp_namespace);
        };
        source("encode", encoders(b), is_grouped() ? "message, out, work" : "message, out");
        source("decode", decoders(b), "in, memory");
    }
    return out;
}

}  // namespace mexido::generator
