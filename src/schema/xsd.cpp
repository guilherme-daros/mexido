#include "schema/xsd.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <functional>
#include <iterator>
#include <ranges>
#include <tuple>
#include <utility>

namespace mexido::schema {
namespace {

template <class... Args>
[[noreturn]] void fail(std::format_string<Args...> text, Args&&... args) {
    throw schema_error(std::format(text, std::forward<Args>(args)...));
}

template <class... Args>
[[noreturn]] void refuse(std::format_string<Args...> text, Args&&... args) {
    throw unsupported_error(std::format(text, std::forward<Args>(args)...));
}

qname resolve(pugi::xml_node node, std::string_view text) {
    const auto colon = text.rfind(':');
    const auto prefix = colon == text.npos ? std::string_view{} : text.substr(0, colon);
    const auto local = colon == text.npos ? text : text.substr(colon + 1);
    const auto uri = lookup(node, prefix);
    if (!uri && !prefix.empty()) fail("unknown prefix in '{}'", text);
    return {std::string(uri.value_or("")), std::string(local)};
}

qname resolve_attribute(pugi::xml_node node, const char* attribute) {
    return resolve(node, std::string_view(node.attribute(attribute).value()));
}

/// The name of an XSD construct, or empty for anything else.
std::string_view tag(pugi::xml_node node) {
    if (node.type() != pugi::node_element) return {};
    const std::string_view name = node.name();
    const auto colon = name.find(':');
    const auto prefix = colon == name.npos ? std::string_view{} : name.substr(0, colon);
    if (lookup(node, prefix) != xs) return name;  // will be reported as unsupported
    return colon == name.npos ? name : name.substr(colon + 1);
}

std::vector<pugi::xml_node> children(pugi::xml_node node) {
    std::vector<pugi::xml_node> out;
    for (const auto child : node.children()) {
        if (const auto t = tag(child); !t.empty() && t != "annotation") out.push_back(child);
    }
    return out;
}

/// Not found on disk: xml.xsd is usually imported by its address on the web.
constexpr std::string_view xml_namespace = "http://www.w3.org/XML/1998/namespace";
constexpr std::string_view xml_schema = R"(<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema"
    targetNamespace="http://www.w3.org/XML/1998/namespace">
  <xs:attribute name="lang"><xs:simpleType><xs:union memberTypes="xs:language">
    <xs:simpleType><xs:restriction base="xs:string"><xs:enumeration value=""/></xs:restriction></xs:simpleType>
  </xs:union></xs:simpleType></xs:attribute>
  <xs:attribute name="space"><xs:simpleType><xs:restriction base="xs:NCName">
    <xs:enumeration value="default"/><xs:enumeration value="preserve"/>
  </xs:restriction></xs:simpleType></xs:attribute>
  <xs:attribute name="base" type="xs:anyURI"/>
  <xs:attribute name="id" type="xs:ID"/>
  <xs:attributeGroup name="specialAttrs" xmlns:xml="http://www.w3.org/XML/1998/namespace">
    <xs:attribute ref="xml:base"/><xs:attribute ref="xml:lang"/><xs:attribute ref="xml:space"/><xs:attribute ref="xml:id"/>
  </xs:attributeGroup>
</xs:schema>)";

/// The target namespace of the schema that a node is in.
std::string target_of(pugi::xml_node node) {
    while (tag(node) != "schema") node = node.parent();
    return node.attribute("targetNamespace").value();
}

bool is_true(pugi::xml_attribute a) {
    const std::string_view v = a.value();
    return v == "true" || v == "1";
}

wide number(std::string_view text, const qname& where) {
    auto digits = text;
    const bool negative = digits.starts_with('-');
    if (negative || digits.starts_with('+')) digits.remove_prefix(1);
    if (digits.empty() || digits.size() > 37) fail("{}: '{}' is not a supported number", where.local, text);
    wide out = 0;
    for (const char c : digits) {
        if (c < '0' || c > '9') fail("{}: '{}' is not a whole number", where.local, text);
        out = out * 10 + (c - '0');
    }
    return negative ? -out : out;
}

std::uint32_t count(std::string_view text, const qname& where) {
    const wide n = number(text, where);
    if (n < 0 || n >= unbounded) fail("{}: '{}' is out of range", where.local, text);
    return static_cast<std::uint32_t>(n);
}

std::uint32_t min_occurs(pugi::xml_node node, const qname& where) {
    return count(node.attribute("minOccurs").as_string("1"), where);
}

std::uint32_t max_occurs(pugi::xml_node node, const qname& where) {
    const std::string_view text = node.attribute("maxOccurs").as_string("1");
    return text == "unbounded" ? unbounded : count(text, where);
}

/// The built-in types and what each is derived from.
constexpr std::pair<std::string_view, std::string_view> hierarchy[]{
    {"anySimpleType", ""},
    {"string", "anySimpleType"}, {"normalizedString", "string"}, {"token", "normalizedString"},
    {"language", "token"}, {"NMTOKEN", "token"}, {"Name", "token"}, {"NCName", "Name"},
    {"ID", "NCName"}, {"IDREF", "NCName"}, {"ENTITY", "NCName"},
    {"NMTOKENS", "anySimpleType"}, {"IDREFS", "anySimpleType"}, {"ENTITIES", "anySimpleType"},
    {"QName", "anySimpleType"}, {"NOTATION", "anySimpleType"},
    {"duration", "anySimpleType"}, {"anyURI", "anySimpleType"}, {"boolean", "anySimpleType"},
    {"hexBinary", "anySimpleType"}, {"base64Binary", "anySimpleType"},
    {"float", "anySimpleType"}, {"double", "anySimpleType"},
    {"dateTime", "anySimpleType"}, {"date", "anySimpleType"}, {"time", "anySimpleType"},
    {"gYear", "anySimpleType"}, {"gYearMonth", "anySimpleType"}, {"gMonth", "anySimpleType"},
    {"gMonthDay", "anySimpleType"}, {"gDay", "anySimpleType"},
    {"decimal", "anySimpleType"}, {"integer", "decimal"}, {"long", "integer"}, {"int", "long"}, {"short", "int"},
    {"byte", "short"}, {"nonNegativeInteger", "integer"}, {"positiveInteger", "nonNegativeInteger"},
    {"unsignedLong", "nonNegativeInteger"}, {"unsignedInt", "unsignedLong"}, {"unsignedShort", "unsignedInt"},
    {"unsignedByte", "unsignedShort"}, {"nonPositiveInteger", "integer"}, {"negativeInteger", "nonPositiveInteger"}};

std::vector<qname> built_in_bases(std::string_view name) {
    std::vector<qname> out;
    for (;;) {
        const auto* found = std::ranges::find(hierarchy, name, &std::pair<std::string_view, std::string_view>::first);
        if (found == std::end(hierarchy) || found->second.empty()) return out;
        name = found->second;
        out.push_back({std::string(xs), std::string(name)});
    }
}

std::optional<simple_type> built_in(std::string_view name) {
    const auto bases = built_in_bases(name);
    if (bases.empty() && name != "anySimpleType") return std::nullopt;
    const auto is_a = [&](std::string_view other) {
        return name == other || std::ranges::contains(bases, other, &qname::local);
    };
    simple_type out{.base = kind::string, .name = {std::string(xs), std::string(name)}, .is_named = true, .bases = bases};
    out.qualified = name == "QName" || name == "NOTATION";
    if (is_a("integer")) {
        out.base = kind::integer;
        constexpr std::pair<std::string_view, int> sizes[]{
            {"byte", 7}, {"short", 15}, {"int", 31}, {"long", 63},
            {"unsignedByte", 8}, {"unsignedShort", 16}, {"unsignedInt", 32}, {"unsignedLong", 64}};
        for (const auto& [type, bits] : sizes) {
            if (type == name) out.hi = (wide{1} << bits) - 1;
        }
        if (is_a("long")) out.lo = -out.hi - 1;
        if (is_a("nonNegativeInteger")) out.lo = name == "positiveInteger" ? 1 : 0;
        if (is_a("nonPositiveInteger")) out.hi = name == "negativeInteger" ? -1 : 0;
    } else if (name == "decimal") {
        out.base = kind::decimal;
    } else if (name == "float" || name == "double") {
        out.base = kind::floating;
    } else if (name == "anyURI") {
        out.base = kind::uri;
    } else if (name == "boolean") {
        out.base = kind::boolean;
    } else if (name == "hexBinary") {
        out.base = kind::hex;
    } else if (name == "base64Binary") {
        out.base = kind::base64;
    } else if (name == "NMTOKENS" || name == "IDREFS" || name == "ENTITIES") {
        out.base = kind::list;
        out.min_length = 1;
        const auto item = name == "NMTOKENS" ? "NMTOKEN" : name == "IDREFS" ? "IDREF" : "ENTITY";
        out.members.push_back(std::make_shared<const simple_type>(simple_type{
            .base = kind::string, .name = {std::string(xs), item}, .is_named = true, .bases = built_in_bases(item)}));
    }
    constexpr std::pair<std::string_view, date_form> dates[]{
        {"dateTime", date_form::date_time}, {"date", date_form::date}, {"time", date_form::time},
        {"gYear", date_form::year}, {"gYearMonth", date_form::year_month}, {"gMonth", date_form::month},
        {"gMonthDay", date_form::month_day}, {"gDay", date_form::day}};
    for (const auto& [type, form] : dates) {
        if (type != name) continue;
        out.base = kind::date_time;
        out.form = form;
    }
    return out;
}

/// Splits at white space.
std::vector<std::string> words(std::string_view text) {
    std::vector<std::string> out(1);
    for (const char c : text) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            out.back() += c;
        } else if (!out.back().empty()) {
            out.emplace_back();
        }
    }
    if (out.back().empty()) out.pop_back();
    return out;
}

/// What a wildcard says, in the schema of `ns`.
namespaces constraint(pugi::xml_node node, const std::string& ns) {
    const std::string_view text = node.attribute("namespace").as_string("##any");
    if (text == "##any") return {};
    if (text == "##other") return {namespaces::form::other, {ns}};
    namespaces out{namespaces::form::listed, {}};
    for (const auto& word : words(text)) {
        const auto uri = word == "##targetNamespace" ? ns : word == "##local" ? "" : word;
        if (!std::ranges::contains(out.uris, uri)) out.uris.push_back(uri);
    }
    return out;
}

using form = namespaces::form;

/// Of the wildcards of several attribute groups.
namespaces both(const namespaces& a, const namespaces& b) {
    if (a.what == form::any || a == b) return b;
    if (b.what == form::any) return a;
    if (a.what == form::other && b.what == form::other) {  // neither matches names without namespace
        if (a.uris[0].empty() || b.uris[0].empty()) return a.uris[0].empty() ? b : a;
        fail("wildcards are combined in a way that XSD cannot express");
    }
    const auto& listed = a.what == form::listed ? a : b;
    const auto& other = a.what == form::listed ? b : a;
    namespaces out{form::listed, {}};
    for (const auto& uri : listed.uris) {
        if (other.matches(uri)) out.uris.push_back(uri);
    }
    return out;
}

/// Of a type and the one it extends.
namespaces either(const namespaces& a, const namespaces& b) {
    if (a.what == form::any || b.what == form::any) return {};
    if (a == b) return a;
    if (a.what == form::listed && b.what == form::listed) {
        auto out = a;
        std::ranges::copy_if(b.uris, std::back_inserter(out.uris),
                             [&](const auto& uri) { return !std::ranges::contains(a.uris, uri); });
        return out;
    }
    const namespaces any_namespace{form::other, {""}};  // but not without
    if (a.what == form::other && b.what == form::other) return any_namespace;
    const auto& listed = a.what == form::listed ? a : b;
    const auto& other = a.what == form::listed ? b : a;
    const bool has_none = std::ranges::contains(listed.uris, "");
    const bool has_excluded = std::ranges::contains(listed.uris, other.uris[0]);
    if (has_none && has_excluded) return {};
    if (has_none) fail("wildcards are combined in a way that XSD cannot express");
    return has_excluded ? any_namespace : other;
}

}  // namespace

std::optional<std::string_view> lookup(pugi::xml_node node, std::string_view prefix) {
    if (prefix == "xml") return "http://www.w3.org/XML/1998/namespace";
    const std::string name = prefix.empty() ? "xmlns" : std::format("xmlns:{}", prefix);
    for (; node; node = node.parent()) {
        if (const auto a = node.attribute(name.c_str())) return a.value();
    }
    return std::nullopt;
}

std::string to_string(wide value) {
    if (value == 0) return "0";
    const bool negative = value < 0;
    std::string out;
    for (; value != 0; value /= 10) {
        const int digit = static_cast<int>(value % 10);
        out += static_cast<char>('0' + (negative ? -digit : digit));
    }
    if (negative) out += '-';
    std::ranges::reverse(out);
    return out;
}

bool operator==(const simple_type& a, const simple_type& b) {
    const auto parts = [](const simple_type& t) {
        return std::tie(t.base, t.name, t.form, t.lo, t.hi, t.lower, t.upper, t.total_digits, t.fraction_digits,
                        t.min_length, t.max_length, t.values, t.has_pattern, t.characters);
    };
    return parts(a) == parts(b) &&
           std::ranges::equal(a.members, b.members, [](const auto& x, const auto& y) { return *x == *y; });
}

bool operator==(const type_ref& a, const type_ref& b) {
    if (!a.simple != !b.simple || !a.complex != !b.complex) return false;
    if (a.simple) return a.simple == b.simple || *a.simple == *b.simple;
    if (a.complex) return a.complex == b.complex || *a.complex == *b.complex;
    return true;
}

bool operator==(const particle& a, const particle& b) {
    const auto parts = [](const particle& p) {
        return std::tie(p.what, p.min, p.max, p.name, p.type, p.attribute, p.text, p.nillable, p.default_value, p.fixed,
                        p.any, p.items);
    };
    return parts(a) == parts(b);
}

bool operator==(const complex_type& a, const complex_type& b) {
    // Types may contain themselves: a comparison that is already going on decides elsewhere.
    static thread_local std::set<std::pair<const complex_type*, const complex_type*>> comparing;
    const std::pair key(&a, &b);
    if (!comparing.insert(key).second) return true;
    const auto parts = [](const complex_type& t) {
        return std::tie(t.name, t.content, t.attributes, t.any_attribute, t.abstract, t.mixed);
    };
    const bool same = parts(a) == parts(b);
    comparing.erase(key);
    return same;
}

bool namespaces::matches(std::string_view uri) const {
    switch (what) {
        case form::any: return true;
        case form::other: return !uri.empty() && uri != uris[0];
        case form::listed: return std::ranges::contains(uris, uri);
    }
    return false;
}

// --- loading -----------------------------------------------------------------

schema_set::schema_set(const std::filesystem::path& main, std::vector<std::filesystem::path> search,
                       std::set<qname> opaque, bool lenient)
    : opaque_(std::move(opaque)), lenient_(lenient), search_(std::move(search)) {
    target_namespace_ = load(main, nullptr);
    for (const auto& [name, node] : elements_) {
        if (node.attribute("substitutionGroup")) {
            substitutes_[resolve_attribute(node, "substitutionGroup")].push_back(name);
        }
    }
}

schema_set::schema_set() : lenient_(true) { documents_.push_back(std::make_unique<pugi::xml_document>()); }

schema_set::schema_set(std::string_view text) : lenient_(true) {
    auto document = std::make_unique<pugi::xml_document>();
    document->load_buffer(text.data(), text.size());
    target_namespace_ = load(std::move(document), {}, nullptr);
}

/// `including` is the target namespace of the schema that includes this one. Returns its own.
std::string schema_set::load(const std::filesystem::path& path, const std::string* including) {
    auto document = std::make_unique<pugi::xml_document>();
    const auto result = path.empty() ? document->load_buffer(xml_schema.data(), xml_schema.size())
                                     : document->load_file(path.c_str());
    if (!result) fail("{}: {} (at byte {})", path.string(), result.description(), result.offset);
    return load(std::move(document), path, including);
}

std::string schema_set::load(std::unique_ptr<pugi::xml_document> owned, const std::filesystem::path& path,
                             const std::string* including) {
    auto& document = *documents_.emplace_back(std::move(owned));
    auto root = document.document_element();
    if (tag(root) != "schema") fail("{}: not an XML schema", path.string());
    if (including && !root.attribute("targetNamespace") && !including->empty()) {
        // It takes the namespace of the other one, also in its references without prefix.
        root.append_attribute("targetNamespace") = including->c_str();
        if (!root.attribute("xmlns")) root.append_attribute("xmlns") = including->c_str();
    }
    const std::string ns = root.attribute("targetNamespace").value();
    if (including && ns != *including) fail("{}: included, but for another namespace", path.string());
    if (!path.empty()) loaded_.emplace(std::filesystem::weakly_canonical(path), ns);

    names_[ns];
    const auto is_replaced = [&](pugi::xml_node node) {
        return replaced_.contains({std::string(tag(node)), {ns, node.attribute("name").value()}});
    };
    for (const auto node : children(root)) {
        if (tag(node) == "redefine") {
            for (const auto child : children(node)) {
                if (!is_replaced(child)) collect_names(child, ns);
            }
        } else if (!is_replaced(node)) {
            collect_names(node, ns);
        }
    }

    for (const auto node : children(root)) {
        const auto what = tag(node);
        const qname name{ns, node.attribute("name").value()};
        const auto add = [&](auto& known) {
            if (name.local.empty()) fail("{}: <{}> without a name", path.string(), what);
            if (!known.emplace(name, node).second) fail("{}: '{}' is defined twice", path.string(), name.local);
        };
        if (what == "import" || what == "include" || what == "redefine") {
            const std::string location = node.attribute("schemaLocation").value();
            const bool include = what != "import";
            const std::string_view other = node.attribute("namespace").value();
            if (location.empty()) {
                if (include) fail("{}: {} without schemaLocation", path.string(), what);
                continue;  // only announces the namespace; whatever is missing is reported when used
            }
            if (other == xml_namespace && !include) {
                if (!names_.contains(std::string(xml_namespace))) load({}, nullptr);
                continue;
            }
            // What this one replaces, unless something further out already does.
            std::vector<std::pair<std::string, qname>> replaced;
            if (what == "redefine") {
                for (const auto child : children(node)) {
                    if (is_replaced(child) || !replaces(child, ns)) continue;
                    replaced.emplace_back(tag(child), qname{ns, child.attribute("name").value()});
                }
            }
            replaced_.insert(replaced.begin(), replaced.end());
            const auto file = find(path, location);
            const std::string expected(include ? std::string_view(ns) : other);
            if (!loaded_.contains({std::filesystem::weakly_canonical(file), expected})) {
                const auto found = load(file, include ? &ns : nullptr);
                if (found != expected) fail("{}: {} is for the namespace '{}'", path.string(), location, found);
            }
            for (const auto& gone : replaced) replaced_.erase(gone);
            if (what == "redefine") redefine(node, ns);
        } else if (is_replaced(node)) {
            continue;
        } else if (what == "element") {
            add(elements_);
        } else if (what == "complexType" || what == "simpleType") {
            add(type_nodes_);
        } else if (what == "attribute") {
            add(attributes_);
        } else if (what == "group") {
            add(groups_);
        } else if (what == "attributeGroup") {
            add(attribute_groups_);
        } else if (what != "notation") {
            fail("{}: unsupported top-level <{}>", path.string(), what);
        }
    }
    return ns;
}

/// Whether a group in a <redefine> does without the original.
bool schema_set::replaces(pugi::xml_node group, const std::string& ns) const {
    const auto what = tag(group);
    if (what != "group" && what != "attributeGroup") return false;
    const qname name{ns, group.attribute("name").value()};
    const auto refers = [&](auto& self, pugi::xml_node in) -> bool {
        return std::ranges::any_of(children(in), [&](pugi::xml_node n) {
            return (tag(n) == what && n.attribute("ref") && resolve_attribute(n, "ref") == name) || self(self, n);
        });
    };
    return !refers(refers, group);
}

/// The original gets another name, which only the new definition knows.
void schema_set::redefine(pugi::xml_node redefinition, const std::string& ns) {
    for (auto node : children(redefinition)) {
        const std::string what(tag(node));
        const qname name{ns, node.attribute("name").value()};
        auto& all = what == "group" ? groups_ : what == "attributeGroup" ? attribute_groups_ : type_nodes_;
        if (what != "group" && what != "attributeGroup" && what != "simpleType" && what != "complexType") {
            fail("<redefine> cannot contain <{}>", what);
        }
        if (replaced_.contains({what, name})) continue;
        if (replaces(node, ns)) {
            all.insert_or_assign(name, node);
            continue;
        }
        const auto found = all.find(name);
        if (found == all.end()) fail("{}: redefined, but not defined", name.local);
        const std::string hidden = std::format("{}.{}", name.local, ++redefinitions_);
        auto original = found->second;
        if (all.contains({ns, hidden})) fail("{}: defined twice", hidden);
        all.insert_or_assign({ns, hidden}, original);
        found->second = node;
        if (what == "simpleType" || what == "complexType") original.append_attribute("mexido-hidden") = "true";
        const auto rename = [&](auto& self, pugi::xml_node in) -> void {
            for (auto child : children(in)) {
                const char* const reference = tag(child) == what ? "ref" : "base";
                if (auto a = child.attribute(reference); a && resolve_attribute(child, reference) == name) {
                    const std::string_view old = a.value();
                    a = std::format("{}{}", old.substr(0, old.size() - name.local.size()), hidden).c_str();
                }
                self(self, child);
            }
        };
        rename(rename, node);
    }
}

/// For the event codes of fragments and the name tables.
void schema_set::collect_names(pugi::xml_node node, const std::string& ns) {
    const auto what = tag(node);
    if (node.attribute("name")) {
        if (what == "element" || what == "attribute") {
            const auto name = declared_name(node, ns);
            (what == "element" ? declared_ : declared_attributes_)[name].push_back(node);
            names_[name.uri].insert(name.local);
            for (const auto child : children(node)) {
                if (tag(child) == "complexType" || tag(child) == "simpleType") ++anonymous_[{ns, name.local}];
            }
        } else if (what == "complexType" || what == "simpleType") {
            names_[ns].insert(node.attribute("name").value());
        }
    }
    if (what == "any" || what == "anyAttribute") {
        const auto c = constraint(node, ns);
        if (c.what == namespaces::form::listed) {
            for (const auto& uri : c.uris) names_[uri];
        }
    }
    for (const auto child : children(node)) collect_names(child, ns);
}

std::filesystem::path schema_set::find(const std::filesystem::path& importer, const std::string& location) const {
    if (const auto near = importer.parent_path() / location; std::filesystem::is_regular_file(near)) return near;
    for (const auto& directory : search_) {
        const auto file = directory / std::filesystem::path(location).filename();
        if (std::filesystem::is_regular_file(file)) return file;
    }
    fail("{}: cannot find imported schema {}", importer.string(), location);
}

// --- elements ----------------------------------------------------------------

pugi::xml_node schema_set::global_element(const qname& name) const {
    const auto found = elements_.find(name);
    if (found == elements_.end()) fail("{}: no such global element in '{}'", name.local, name.uri);
    return found->second;
}

/// Of an element or attribute. Only global ones are always in the target namespace.
qname schema_set::declared_name(pugi::xml_node node, const std::string& ns) const {
    std::string_view form = node.attribute("form").value();
    if (tag(node.parent()) == "schema") form = "qualified";
    if (form.empty()) {
        auto root = node;
        while (tag(root) != "schema") root = root.parent();
        form = root.attribute(tag(node) == "attribute" ? "attributeFormDefault" : "elementFormDefault").value();
    }
    return {form == "qualified" ? ns : "", node.attribute("name").value()};
}

particle schema_set::element(const qname& name) {
    auto out = declaration(global_element(name), name.uri);
    complete_all();
    return out;
}

particle schema_set::fragment_element(const qname& name) {
    const auto found = declared_.find(name);
    if (found == declared_.end()) fail("{}: no such element", name.local);
    const auto& nodes = found->second;
    const auto is_nillable = [](pugi::xml_node node) { return is_true(node.attribute("nillable")); };
    if (!have_same_type(nodes) || std::ranges::count_if(nodes, is_nillable) % std::ssize(nodes) != 0) {
        if (!lenient_) refuse("{}: declared with several types", name.local);
        return {.name = name, .type = {.complex = fragment_type()}, .nillable = true};
    }
    auto out = declaration(nodes[0], target_of(nodes[0]));
    complete_all();
    const auto same_value = [&](pugi::xml_node other) {
        return std::ranges::all_of(std::array{"default", "fixed"}, [&](const char* what) {
            const auto a = nodes[0].attribute(what), b = other.attribute(what);
            return !a == !b && std::string_view(a.value()) == b.value();
        });
    };
    if (!std::ranges::all_of(nodes, same_value)) {  // nobody knows which of them applies
        out.default_value.reset();
        out.fixed = false;
        out.may_have_default = true;
    }
    out.min = out.max = 1;
    return out;
}

/// Of an element or attribute. Null for a type without name.
std::optional<qname> schema_set::type_name(pugi::xml_node declaration) const {
    declaration = typed_declaration(declaration);
    if (declaration.attribute("type")) return resolve_attribute(declaration, "type");
    for (const auto child : children(declaration)) {
        if (tag(child) == "complexType" || tag(child) == "simpleType") return std::nullopt;
    }
    if (tag(declaration) == "attribute") return qname{std::string(xs), "anySimpleType"};
    return qname{std::string(xs), "anyType"};
}

/// An element without type has that of the element it can stand for.
pugi::xml_node schema_set::typed_declaration(pugi::xml_node node) const {
    std::set<pugi::xml_node> seen;
    const auto has_type = [](pugi::xml_node n) {
        return n.attribute("type") || std::ranges::any_of(children(n), [](pugi::xml_node child) {
            return tag(child) == "complexType" || tag(child) == "simpleType";
        });
    };
    while (!has_type(node) && node.attribute("substitutionGroup")) {
        if (!seen.insert(node).second) fail("{}: stands for itself", node.attribute("name").value());
        node = global_element(resolve_attribute(node, "substitutionGroup"));
    }
    return node;
}

bool schema_set::have_same_type(const std::vector<pugi::xml_node>& declarations) const {
    if (declarations.size() == 1) return true;
    const auto first = type_name(declarations[0]);
    return first && std::ranges::all_of(declarations, [&](pugi::xml_node node) { return type_name(node) == first; });
}

/// EXI 8.5.3: for elements that are declared with several types.
const complex_type* schema_set::fragment_type() {
    if (fragment_type_) return fragment_type_.get();
    auto out = std::make_unique<complex_type>();
    out->name = {"", "fragment"};
    out->mixed = out->any_declared = true;
    out->any_attribute = namespaces{};
    for (const auto& [name, nodes] : declared_attributes_) {
        particle a{.min = 0, .name = name, .attribute = true};
        const bool is_typed = have_same_type(nodes);
        if (is_typed) a.type.simple = simple_child(nodes[0], "type", {target_of(nodes[0]), name.local});
        if (!a.type) a.type = type({std::string(xs), is_typed ? "anySimpleType" : "string"});
        out->attributes.push_back(std::move(a));
    }
    for (const auto& name : declared_ | std::views::keys) out->content.items.push_back({.name = name});
    out->content.items.push_back({.name = wildcard, .any = namespaces{}});
    done_.insert(out.get());
    fragment_type_ = std::move(out);
    return fragment_type_.get();
}

/// An element particle. A substitution group head stands for all of its members.
particle schema_set::reference(pugi::xml_node node, const std::string& ns) {
    if (!node.attribute("ref")) return declaration(node, ns);
    const auto head = resolve_attribute(node, "ref");
    if (!substitutes_.contains(head)) return declaration(node, ns);

    std::set<qname> members;  // in the order of EXI 8.5.4.1.6
    const std::function<void(const qname&)> collect = [&](const qname& member) {
        if (!members.insert(member).second) return;
        if (const auto more = substitutes_.find(member); more != substitutes_.end()) {
            std::ranges::for_each(more->second, collect);
        }
    };
    collect(head);

    particle out{.what = particle::form::choice, .min = min_occurs(node, head), .max = max_occurs(node, head)};
    for (const auto& member : members) {
        const auto target = global_element(member);
        bool abstract = is_true(target.attribute("abstract"));
        if (lenient_) abstract = false;
        if (!lenient_ && !abstract && target.attribute("type")) {  // generated classes have no xsi:type
            const auto t = type(resolve_attribute(target, "type"));
            abstract = t.complex && t.complex->abstract;
        }
        // An abstract member counts for the event codes, but no valid document contains it.
        out.items.push_back(abstract ? particle{.name = member, .why = member.local + ": is abstract"}
                                     : declaration(target, member.uri));
    }
    return out;
}

particle schema_set::declaration(pugi::xml_node node, const std::string& ns) {
    const bool by_reference = static_cast<bool>(node.attribute("ref"));
    const auto name = by_reference ? resolve_attribute(node, "ref") : declared_name(node, ns);
    particle out{.min = min_occurs(node, name), .max = max_occurs(node, name), .name = name};
    if (by_reference) node = global_element(name);
    out.nillable = is_true(node.attribute("nillable"));
    out.abstract = is_true(node.attribute("abstract"));
    out.fixed = static_cast<bool>(node.attribute("fixed"));
    if (const auto a = node.attribute(out.fixed ? "fixed" : "default")) out.default_value = a.value();
    if (opaque_.contains(name)) return out;
    try {
        out.type = declared_type(node, name, by_reference ? name.uri : ns);
    } catch (const unsupported_error& e) {
        if (!lenient_) throw;
        out.why = e.what();
    }
    return out;
}

type_ref schema_set::declared_type(pugi::xml_node node, const qname& name, const std::string& ns) {
    if (!lenient_ && is_true(node.attribute("abstract"))) refuse("{}: is abstract", name.local);
    if (node.attribute("type")) {
        auto out = type(resolve_attribute(node, "type"));
        if (out.complex && out.complex->abstract && !lenient_) {
            refuse("{}: elements of an abstract type need xsi:type", name.local);
        }
        return out;
    }
    for (const auto child : children(node)) {
        if (tag(child) == "complexType" || tag(child) == "simpleType") return define(child, {ns, name.local});
    }
    if (const auto head = typed_declaration(node); head != node) {
        const auto uri = target_of(head);
        return declared_type(head, {uri, head.attribute("name").value()}, uri);
    }
    return {.complex = any_type()};
}

// --- types -------------------------------------------------------------------

type_ref schema_set::find_type(const qname& name) {
    if (!type_nodes_.contains(name) && (name.uri != xs || (name.local != "anyType" && !built_in(name.local)))) return {};
    if (const auto node = type_nodes_.find(name); node != type_nodes_.end() && node->second.attribute("mexido-hidden")) return {};
    auto out = type(name);
    complete_all();
    return out;
}

type_ref schema_set::type(const qname& name) {
    if (name.uri == xs && (built_in(name.local) || name.local == "anyType" || !type_nodes_.contains(name))) {
        if (name.local == "anyType") return {.complex = any_type()};
        if (!lenient_ && (name.local == "QName" || name.local == "NOTATION")) {
            refuse("xs:{} needs the prefixes of the document, which message classes do not have", name.local);
        }
        auto& known = built_in_[name.local];
        if (!known) {
            const auto found = built_in(name.local);
            if (!found) refuse("unsupported built-in type xs:{}", name.local);
            known = std::make_shared<const simple_type>(*found);
        }
        return {.simple = known};
    }
    const auto node = type_nodes_.find(name);
    if (node == type_nodes_.end()) fail("{}: no such type in '{}'", name.local, name.uri);
    return define(node->second, name);
}

type_ref schema_set::define(pugi::xml_node node, qname name) {
    if (const auto known = types_.find(node); known != types_.end()) return known->second;
    if (!node.attribute("name") && tag(node.parent().parent()) != "schema") {
        // A type without name is called like its element, unless others would be too.
        const auto same = anonymous_.find(name);
        if (type_nodes_.contains(name) || (same != anonymous_.end() && same->second > 1)) {
            auto outer = node.parent().parent();
            while (!outer.attribute("name")) outer = outer.parent();
            auto first = name.local;
            if (first[0] >= 'a' && first[0] <= 'z') first[0] = static_cast<char>(first[0] - 'a' + 'A');
            name.local = std::string(outer.attribute("name").value()) + first;
        }
    }
    type_ref out;
    if (tag(node) == "simpleType") {
        if (!in_progress_.insert(node).second) fail("{}: is derived from itself", name.local);
        try {
            auto made = simple(node, name);
            made.is_named = node.attribute("name") && !node.attribute("mexido-hidden");
            out.simple = std::make_shared<const simple_type>(std::move(made));
        } catch (...) {
            in_progress_.erase(node);
            throw;
        }
        in_progress_.erase(node);
    } else {
        auto made = std::make_unique<complex_type>();
        made->name = name;
        made->anonymous = !node.attribute("name") || node.attribute("mexido-hidden");
        made->abstract = is_true(node.attribute("abstract"));
        out.complex = made.get();
        incomplete_.push_back(made.get());
        complex_[out.complex] = {std::move(made), node};
    }
    return types_.emplace(node, std::move(out)).first->second;
}

const complex_type* schema_set::any_type() {
    if (!any_type_) {
        any_type_ = std::make_unique<complex_type>();
        any_type_->name = {std::string(xs), "anyType"};
        any_type_->mixed = true;
        any_type_->any_attribute = namespaces{};
        any_type_->content.items.push_back({.min = 0, .max = unbounded, .name = wildcard, .any = namespaces{}});
        done_.insert(any_type_.get());
    }
    return any_type_.get();
}

void schema_set::complete_all() {
    while (!incomplete_.empty()) {
        auto& next = *incomplete_.back();
        incomplete_.pop_back();
        complete(next);
    }
}

void schema_set::complete(complex_type& t) {
    if (done_.contains(&t)) return;
    const auto node = complex_.at(&t).second;
    if (!in_progress_.insert(node).second) fail("{}: is derived from itself", t.name.local);
    try {
        t.mixed = is_true(node.attribute("mixed"));
        complex_content(node, t);
        std::ranges::stable_sort(t.attributes, {}, &particle::name);  // EXI 8.5.4.1.3.2
        if (const auto twice = std::ranges::adjacent_find(t.attributes, {}, &particle::name); twice != t.attributes.end()) {
            fail("{}: two attributes '{}'", t.name.local, twice->name.local);
        }
    } catch (const schema_error& e) {  // not supported or broken, which only matters where it is used
        if (!lenient_) throw;
        t.why = e.what();
    }
    in_progress_.erase(node);
    done_.insert(&t);
}

const complex_type& schema_set::complete_base(const type_ref& base, const qname& name) {
    if (!base.complex) fail("{}: complexContent derives from a simple type", name.local);
    if (!done_.contains(base.complex)) complete(*complex_.at(base.complex).first);
    if (!base.complex->why.empty()) refuse("{}", base.complex->why);
    return *base.complex;
}

/// The simple type that an attribute names, or else the <simpleType> inside. Null if there is none.
std::shared_ptr<const simple_type> schema_set::simple_child(pugi::xml_node node, const char* attribute,
                                                            const qname& name) {
    type_ref out;
    if (node.attribute(attribute)) {
        out = type(resolve_attribute(node, attribute));
    } else {
        for (const auto child : children(node)) {
            if (tag(child) == "simpleType") out = define(child, name);
        }
        if (!out) return nullptr;
    }
    if (!out.simple) fail("{}: derives from a type that is not simple", name.local);
    return out.simple;
}

simple_type schema_set::simple(pugi::xml_node node, const qname& name) {
    const auto all = children(node);
    if (all.size() != 1) fail("{}: <simpleType> needs one child", name.local);
    const auto how = all[0];
    const qname any{std::string(xs), "anySimpleType"};
    if (tag(how) == "list") {
        const auto item = simple_child(how, "itemType", name);
        if (!item) fail("{}: list without item type", name.local);
        return {.base = kind::list, .name = name, .bases = {any}, .members = {item}};
    }
    if (tag(how) == "union") {
        simple_type out{.base = kind::any_of, .name = name, .bases = {any}};
        for (const auto& member : words(how.attribute("memberTypes").value())) {
            const auto t = type(resolve(how, member));
            if (!t.simple) fail("{}: union with a type that is not simple", name.local);
            out.members.push_back(t.simple);
        }
        for (const auto child : children(how)) {
            if (tag(child) != "simpleType") refuse("{}: unsupported <{}>", name.local, tag(child));
            out.members.push_back(define(child, name).simple);
        }
        if (out.members.empty()) fail("{}: empty union", name.local);
        return out;
    }
    if (tag(how) != "restriction") refuse("{}: unsupported <{}>", name.local, tag(how));
    const auto base = simple_child(how, "base", name);
    if (!base) fail("{}: restriction without a base", name.local);
    return restricted(*base, how, name);
}

/// Applies facets.
simple_type schema_set::restricted(simple_type out, pugi::xml_node restriction, const qname& name) {
    if (std::exchange(out.is_named, false)) out.bases.insert(out.bases.begin(), out.name);
    out.name = name;
    std::vector<std::string> values, patterns;
    for (const auto facet : children(restriction)) {
        const auto what = tag(facet);
        const std::string_view value = facet.attribute("value").value();
        const bool is_min = what.starts_with("min"), inclusive = what.ends_with("Inclusive");
        if (what == "enumeration") {
            values.emplace_back(value);
        } else if (what == "pattern") {
            patterns.emplace_back(value);
        } else if (inclusive || what.ends_with("Exclusive")) {
            const auto trimmed = words(value);
            if (trimmed.size() != 1) fail("{}: {} without a value", name.local, what);
            if (out.base == kind::integer) {
                const wide limit = number(trimmed[0], name);
                (is_min ? out.lo : out.hi) = inclusive ? limit : is_min ? limit + 1 : limit - 1;
            } else {
                (is_min ? out.lower : out.upper) = bound{trimmed[0], inclusive};
            }
        } else if (what == "minLength") {
            out.min_length = count(value, name);
        } else if (what == "maxLength") {
            out.max_length = count(value, name);
        } else if (what == "length") {
            out.min_length = out.max_length = count(value, name);
        } else if (what == "totalDigits") {
            out.total_digits = count(value, name);
        } else if (what == "fractionDigits") {
            out.fraction_digits = count(value, name);
        } else if (what != "whiteSpace" && what != "simpleType" && what != "attribute" && what != "attributeGroup" &&
                   what != "anyAttribute") {
            refuse("{}: unsupported facet {}", name.local, what);
        }
    }
    if (!values.empty()) out.values = std::move(values);
    if (!patterns.empty()) {
        out.has_pattern = true;
        out.characters = out.base == kind::string && !out.qualified ? characters_of(patterns) : std::vector<std::uint32_t>{};
    }
    if (out.lo > out.hi || out.min_length > out.max_length) fail("{}: allows no value at all", name.local);
    return out;
}

// --- complex types -----------------------------------------------------------

/// What is directly inside <complexType>, or inside the <extension> or <restriction> of one.
void schema_set::complex_content(pugi::xml_node node, complex_type& out) {
    for (const auto child : children(node)) {
        const auto what = tag(child);
        if (what == "sequence" || what == "choice" || what == "all" || what == "group") {
            out.content.items.push_back(group(child, out.name));
        } else if (what == "complexContent" || what == "simpleContent") {
            derived_content(child, out);
        } else if (what != "attribute" && what != "attributeGroup" && what != "anyAttribute") {
            refuse("{}: unsupported <{}>", out.name.local, what);
        }
    }
    attributes(node, out);
}

void schema_set::derived_content(pugi::xml_node content, complex_type& out) {
    const auto& name = out.name;
    const auto all = children(content);
    if (all.size() != 1) fail("{}: <{}> needs one child", name.local, tag(content));
    const auto node = all[0];
    const bool extends = tag(node) == "extension";
    if (!extends && tag(node) != "restriction") refuse("{}: unsupported <{}>", name.local, tag(node));
    const auto base_name = resolve_attribute(node, "base");
    const auto base = type(base_name);
    out.bases = {base_name};

    if (tag(content) == "simpleContent") {
        particle text{.name = {"", "value"}, .text = true};
        if (base.simple) {
            if (!extends) fail("{}: restricts a simple type", name.local);
            text.type = base;
            out.bases.append_range(base.simple->bases);
        } else {
            const auto& from = complete_base(base, name);
            out.bases.append_range(from.bases);
            if (from.content.items.size() == 1 && from.content.items[0].text) {
                text = from.content.items[0];
            } else if (extends || !from.mixed) {
                fail("{}: simpleContent derives from a type without text", name.local);
            }
            out.attributes = from.attributes;
            out.any_attribute = from.any_attribute;
            if (!extends) {
                const qname value_name{name.uri, name.local + "Value"};
                const auto own = simple_child(node, "", value_name);
                if (!own && !text.type) fail("{}: simpleContent without a type", name.local);
                text.type.simple = std::make_shared<const simple_type>(
                    restricted(own ? *own : *text.type.simple, node, value_name));
            }
        }
        out.content.items.push_back(std::move(text));
        attributes(node, out);
        return;
    }

    out.mixed = out.mixed || is_true(content.attribute("mixed"));
    if (base.complex && base.complex == any_type_.get() && !extends) return complex_content(node, out);
    const auto& from = complete_base(base, name);
    out.bases.append_range(from.bases);
    out.attributes = from.attributes;
    if (extends) {
        out.mixed = out.mixed || from.mixed;
        out.any_attribute = from.any_attribute;
        out.content.items.push_back(from.content);
        particle whole = std::exchange(out.content, {.what = particle::form::sequence});
        complex_content(node, out);
        whole.items.push_back(std::move(out.content));
        out.content = std::move(whole);
    } else {
        complex_content(node, out);
    }
}

/// Adds the attributes below `node`. They replace inherited ones.
void schema_set::attributes(pugi::xml_node node, complex_type& out) {
    std::optional<namespaces> any;
    const auto also = [&](const namespaces& more) { any = any ? both(*any, more) : more; };
    const std::function<void(pugi::xml_node, const std::string&)> add = [&](pugi::xml_node from, const std::string& ns) {
        for (const auto child : children(from)) {
            const auto what = tag(child);
            if (what == "attribute") {
                const auto name = child.attribute("ref") ? resolve_attribute(child, "ref") : declared_name(child, ns);
                std::erase_if(out.attributes, [&](const particle& a) { return a.name == name; });
                if (auto a = attribute(child, ns)) out.attributes.push_back(*std::move(a));
            } else if (what == "anyAttribute") {
                also(constraint(child, ns));
            } else if (what == "attributeGroup") {
                const auto name = resolve_attribute(child, "ref");
                const auto found = attribute_groups_.find(name);
                if (found == attribute_groups_.end()) fail("{}: no such attribute group", name.local);
                if (!in_progress_.insert(found->second).second) fail("{}: contains itself", name.local);
                add(found->second, name.uri);
                in_progress_.erase(found->second);
            }
        }
    };
    add(node, target_of(node));
    if (any) out.any_attribute = out.any_attribute ? either(*out.any_attribute, *any) : *any;
    // Those of attributes are sorted, those of elements are not (EXI 8.5.4.3).
    if (out.any_attribute && out.any_attribute->what == form::listed) std::ranges::sort(out.any_attribute->uris);
}

/// Null for one that is prohibited.
std::optional<particle> schema_set::attribute(pugi::xml_node node, const std::string& ns) {
    const std::string_view use = node.attribute("use").as_string("optional");
    if (use == "prohibited") return std::nullopt;
    const auto name = node.attribute("ref") ? resolve_attribute(node, "ref") : declared_name(node, ns);
    particle out{.name = name, .attribute = true};
    if (node.attribute("ref")) {
        out = global_attribute(name);
    } else {
        out.type.simple = simple_child(node, "type", {ns, name.local});
        if (!out.type.simple) out.type = type({std::string(xs), "anySimpleType"});
    }
    out.min = use == "required" ? 1 : 0;
    if (node.attribute("fixed") || node.attribute("default")) {
        out.fixed = static_cast<bool>(node.attribute("fixed"));
        out.default_value = node.attribute(out.fixed ? "fixed" : "default").value();
    }
    return out;
}

particle schema_set::global_attribute(const qname& name) {
    const auto found = attributes_.find(name);
    if (found == attributes_.end()) fail("{}: no such global attribute in '{}'", name.local, name.uri);
    return attribute(found->second, name.uri).value();
}

std::optional<particle> schema_set::find_attribute(const qname& name) {
    if (!attributes_.contains(name)) return std::nullopt;
    return global_attribute(name);
}

bool schema_set::has_named_subtypes(const type_ref& type) {
    if (!with_subtypes_) {
        with_subtypes_.emplace();
        for (const auto& [derived, base] : hierarchy) with_subtypes_->insert({std::string(xs), std::string(base)});
        for (const auto& [name, node] : type_nodes_) {
            for (auto rest = children(node); !rest.empty();) {
                const auto at = rest.back();
                rest.pop_back();
                const auto what = tag(at);
                if (what == "complexContent" || what == "simpleContent") {
                    rest.append_range(children(at));
                } else if ((what == "restriction" || what == "extension") && at.attribute("base")) {
                    with_subtypes_->insert(resolve_attribute(at, "base"));
                }
            }
        }
    }
    if (type.simple) return with_subtypes_->contains(type.simple->name);
    return !type.complex->anonymous &&
           (with_subtypes_->contains(type.complex->name) || type.complex->name == qname{std::string(xs), "anyType"});
}

particle schema_set::group(pugi::xml_node node, const qname& name) {
    const auto what = tag(node);
    if (what == "group") return named_group(node, name);
    const auto ns = target_of(node);
    particle out{.what = what == "choice" ? particle::form::choice
                         : what == "all"  ? particle::form::all
                                          : particle::form::sequence,
                 .min = min_occurs(node, name),
                 .max = max_occurs(node, name)};
    for (const auto child : children(node)) {
        const auto inner = tag(child);
        if (inner == "element") {
            out.items.push_back(reference(child, ns));
        } else if (inner == "sequence" || inner == "choice" || inner == "group") {
            out.items.push_back(group(child, name));
        } else if (inner == "any") {
            out.items.push_back({.min = min_occurs(child, name), .max = max_occurs(child, name), .name = wildcard,
                                 .any = constraint(child, ns)});
        } else {
            refuse("{}: unsupported <{}>", name.local, inner);
        }
    }
    return out;
}

particle schema_set::named_group(pugi::xml_node node, const qname& user) {
    const auto name = resolve_attribute(node, "ref");
    const auto found = groups_.find(name);
    if (found == groups_.end()) fail("{}: no such group in '{}'", name.local, name.uri);
    if (!in_progress_.insert(found->second).second) fail("{}: contains itself", name.local);
    const auto inside = children(found->second);
    if (inside.size() != 1) fail("{}: <group> needs one child", name.local);
    auto out = group(inside[0], user);
    in_progress_.erase(found->second);
    out.min = min_occurs(node, name);
    out.max = max_occurs(node, name);
    return out;
}

}  // namespace mexido::schema
