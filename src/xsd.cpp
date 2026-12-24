#include "xsd.hpp"

#include <algorithm>
#include <format>
#include <functional>
#include <utility>

namespace mexido::schema {
namespace {

constexpr std::string_view xs = "http://www.w3.org/2001/XMLSchema";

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

pugi::xml_node only_child(pugi::xml_node node, std::string_view expected, const qname& name) {
    const auto all = children(node);
    if (all.size() != 1) fail("{}: <{}> needs one child", name.local, tag(node));
    if (tag(all[0]) != expected) refuse("{}: unsupported <{}>", name.local, tag(all[0]));
    return all[0];
}

/// The target namespace of the schema that a node is in.
std::string target_of(pugi::xml_node node) {
    while (tag(node) != "schema") node = node.parent();
    return node.attribute("targetNamespace").value();
}

bool is_opaque(const particle& p) {
    return p.what == particle::form::element ? !p.type : std::ranges::all_of(p.items, is_opaque);
}

void make_opaque(particle& p, const std::string& why) {
    for (auto& item : p.items) make_opaque(item, why);
    if (p.type) p.why = why;
    p.type = {};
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

std::optional<simple_type> built_in(std::string_view name) {
    const auto integer = [](int bits, bool is_signed) {
        const wide size = wide{1} << (is_signed ? bits - 1 : bits);
        return simple_type{.base = kind::integer, .lo = is_signed ? -size : 0, .hi = size - 1};
    };
    if (name == "byte") return integer(8, true);
    if (name == "short") return integer(16, true);
    if (name == "int") return integer(32, true);
    if (name == "long") return integer(64, true);
    if (name == "unsignedByte") return integer(8, false);
    if (name == "unsignedShort") return integer(16, false);
    if (name == "unsignedInt") return integer(32, false);
    if (name == "unsignedLong") return integer(64, false);
    if (name == "string" || name == "ID") return simple_type{.base = kind::string};
    if (name == "anyURI") return simple_type{.base = kind::uri};
    if (name == "boolean") return simple_type{.base = kind::boolean};
    if (name == "integer") return simple_type{.base = kind::big_integer};
    if (name == "hexBinary") return simple_type{.base = kind::hex};
    if (name == "base64Binary") return simple_type{.base = kind::base64};
    return std::nullopt;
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

bool operator==(const type_ref& a, const type_ref& b) {
    if (!a.simple != !b.simple || !a.complex != !b.complex) return false;
    if (a.simple) return a.simple == b.simple || *a.simple == *b.simple;
    if (a.complex) return a.complex == b.complex || *a.complex == *b.complex;
    return true;
}

bool operator==(const particle& a, const particle& b) {
    return a.what == b.what && a.min == b.min && a.max == b.max && a.name == b.name && a.type == b.type &&
           a.attribute == b.attribute && a.text == b.text && a.items == b.items;
}

bool operator==(const complex_type& a, const complex_type& b) {
    return a.name == b.name && a.content == b.content && a.attributes == b.attributes && a.abstract == b.abstract &&
           a.mixed == b.mixed;
}

// --- loading -----------------------------------------------------------------

schema_set::schema_set(const std::filesystem::path& main, std::vector<std::filesystem::path> search,
                       std::set<qname> opaque, bool lenient)
    : opaque_(std::move(opaque)), lenient_(lenient), search_(std::move(search)) {
    target_namespace_ = load(main);
    for (const auto& [name, node] : elements_) {
        if (node.attribute("substitutionGroup")) {
            substitutes_[resolve_attribute(node, "substitutionGroup")].push_back(name);
        }
    }
}

std::string schema_set::load(const std::filesystem::path& path) {
    loaded_.insert(std::filesystem::weakly_canonical(path));
    auto& document = *documents_.emplace_back(std::make_unique<pugi::xml_document>());
    if (const auto result = document.load_file(path.c_str()); !result) {
        fail("{}: {} (at byte {})", path.string(), result.description(), result.offset);
    }
    const auto root = document.document_element();
    if (tag(root) != "schema") fail("{}: not an XML schema", path.string());
    const std::string ns = root.attribute("targetNamespace").value();
    qualified_attributes_[ns] = std::string_view(root.attribute("attributeFormDefault").value()) == "qualified";
    qualified_elements_[ns] = std::string_view(root.attribute("elementFormDefault").value()) == "qualified";

    const std::function<void(pugi::xml_node)> collect = [&](pugi::xml_node node) {
        if (tag(node) == "element" && node.attribute("name")) {
            declared_[declared_name(node, ns)].push_back(node);
        }
        for (const auto child : node.children()) collect(child);
    };
    collect(root);

    for (const auto node : children(root)) {
        const auto what = tag(node);
        if (what == "import") {
            const auto file = find(path, node.attribute("schemaLocation").value());
            if (!loaded_.contains(std::filesystem::weakly_canonical(file))) load(file);
        } else if (what == "element" || what == "complexType" || what == "simpleType") {
            const qname name{ns, node.attribute("name").value()};
            if (!(what == "element" ? elements_ : type_nodes_).emplace(name, node).second) {
                fail("{}: '{}' is defined twice", path.string(), name.local);
            }
        } else {
            fail("{}: unsupported top-level <{}>", path.string(), what);
        }
    }
    return ns;
}

std::filesystem::path schema_set::find(const std::filesystem::path& importer, const std::string& location) const {
    if (location.empty()) fail("{}: import without schemaLocation", importer.string());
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

/// Only global elements are always in the target namespace.
qname schema_set::declared_name(pugi::xml_node node, const std::string& ns) const {
    const std::string_view form = node.attribute("form").value();
    const bool qualified = tag(node.parent()) == "schema" || (form.empty() ? qualified_elements_.at(ns) : form == "qualified");
    return {qualified ? ns : "", node.attribute("name").value()};
}

particle schema_set::element(const qname& name) { return declaration(global_element(name), name.uri); }

particle schema_set::fragment_element(const qname& name) {
    const auto found = declared_.find(name);
    if (found == declared_.end()) fail("{}: no such element", name.local);
    const auto& nodes = found->second;
    const auto same_type = [&](pugi::xml_node other) {
        const bool named = nodes[0].attribute("type") && other.attribute("type");
        return other == nodes[0] || (named && resolve_attribute(nodes[0], "type") == resolve_attribute(other, "type"));
    };
    if (!std::ranges::all_of(nodes, same_type)) {  // EXI 8.5.3 would need a relaxed grammar
        refuse("{}: declared with several types", name.local);
    }
    auto out = declaration(nodes[0], target_of(nodes[0]));
    out.min = out.max = 1;
    return out;
}

/// An element particle. A substitution group head stands for all of its members.
particle schema_set::reference(pugi::xml_node node, const std::string& ns) {
    if (!node.attribute("ref")) return declaration(node, ns);
    const auto head = resolve_attribute(node, "ref");
    if (!substitutes_.contains(head)) return declaration(node, ns);
    if (max_occurs(node, head) != 1) refuse("{}: repeated substitution groups are not supported", head.local);

    std::set<qname> members;  // in the order of EXI 8.5.4.1.6
    const std::function<void(const qname&)> collect = [&](const qname& member) {
        if (!members.insert(member).second) return;
        if (const auto more = substitutes_.find(member); more != substitutes_.end()) {
            std::ranges::for_each(more->second, collect);
        }
    };
    collect(head);

    particle out{.what = particle::form::choice, .min = min_occurs(node, head)};
    for (const auto& member : members) {
        const auto target = global_element(member);
        bool abstract = is_true(target.attribute("abstract"));
        if (!abstract && target.attribute("type")) {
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
    if (opaque_.contains(name)) return out;
    try {
        out.type = declared_type(by_reference ? global_element(name) : node, name, by_reference ? name.uri : ns);
    } catch (const unsupported_error& e) {
        if (!lenient_) throw;
        out.why = e.what();
    }
    return out;
}

type_ref schema_set::declared_type(pugi::xml_node node, const qname& name, const std::string& ns) {
    if (is_true(node.attribute("abstract"))) refuse("{}: abstract element without substitutes", name.local);
    if (node.attribute("nillable") || node.attribute("default") || node.attribute("fixed")) {
        refuse("{}: nillable/default/fixed are not supported", name.local);
    }
    if (node.attribute("type")) {
        auto out = type(resolve_attribute(node, "type"));
        if (out.complex && out.complex->abstract) {
            refuse("{}: elements of an abstract type need xsi:type", name.local);
        }
        return out;
    }
    auto inside = children(node);
    std::erase_if(inside, [](pugi::xml_node n) { return tag(n) != "complexType" && tag(n) != "simpleType"; });
    if (inside.size() != 1) refuse("{}: element without a type", name.local);
    return define(inside[0], {ns, name.local});
}

// --- types -------------------------------------------------------------------

type_ref schema_set::type(const qname& name) {
    if (name.uri == xs) {
        const auto found = built_in(name.local);
        if (!found) refuse("unsupported built-in type xs:{}", name.local);
        return {.simple = std::make_shared<const simple_type>(*found)};
    }
    if (const auto known = types_.find(name); known != types_.end()) return known->second;
    const auto node = type_nodes_.find(name);
    if (node == type_nodes_.end()) fail("{}: no such type in '{}'", name.local, name.uri);
    if (!in_progress_.insert(name).second) refuse("{}: recursive types are not supported", name.local);
    type_ref out;
    try {
        out = define(node->second, name);
    } catch (...) {
        in_progress_.erase(name);
        throw;
    }
    in_progress_.erase(name);
    return types_.emplace(name, std::move(out)).first->second;
}

type_ref schema_set::define(pugi::xml_node node, const qname& name) {
    if (tag(node) == "simpleType") return {.simple = std::make_shared<const simple_type>(simple(node, name))};
    auto out = std::make_shared<complex_type>();
    out->name = name;
    out->content = complex_content(node, name, out->attributes);
    std::ranges::stable_sort(out->attributes, {}, &particle::name);  // EXI 8.5.4.1.3.2
    out->abstract = is_true(node.attribute("abstract"));
    out->mixed = is_true(node.attribute("mixed"));
    return {.complex = std::move(out)};
}

const simple_type& schema_set::simple_base(const type_ref& base, const qname& name) const {
    if (!base.simple) fail("{}: derives from a type that is not simple", name.local);
    return *base.simple;
}

simple_type schema_set::simple(pugi::xml_node node, const qname& name) {
    const auto restriction = only_child(node, "restriction", name);
    if (!restriction.attribute("base")) fail("{}: restriction without a base", name.local);
    const auto base = type(resolve_attribute(restriction, "base"));
    simple_type out = simple_base(base, name);
    if (out.base == kind::big_integer) refuse("{}: restrictions of xs:integer are not supported", name.local);
    out.name = name;
    std::vector<std::string> values;
    for (const auto facet : children(restriction)) {
        const auto what = tag(facet);
        const std::string_view value = facet.attribute("value").value();
        if (what == "enumeration") {
            values.emplace_back(value);
        } else if (what == "minInclusive" && out.base == kind::integer) {
            out.lo = number(value, name);
        } else if (what == "maxInclusive" && out.base == kind::integer) {
            out.hi = number(value, name);
        } else if (what == "minLength") {
            out.min_length = count(value, name);
        } else if (what == "maxLength") {
            out.max_length = count(value, name);
        } else if (what == "length") {
            out.min_length = out.max_length = count(value, name);
        } else {
            // e.g. xs:pattern would switch EXI to a restricted character set
            refuse("{}: unsupported facet {}", name.local, what);
        }
    }
    if (!values.empty()) {
        if (out.base != kind::string) refuse("{}: only string enumerations are supported", name.local);
        out.values = std::move(values);
    }
    if (out.lo > out.hi || out.min_length > out.max_length) fail("{}: allows no value at all", name.local);
    return out;
}

particle schema_set::complex_content(pugi::xml_node node, const qname& name, std::vector<particle>& attributes) {
    particle out{.what = particle::form::sequence};
    for (const auto child : children(node)) {
        const auto what = tag(child);
        if (what == "sequence" || what == "choice") {
            out.items.push_back(group(child, name));
        } else if (what == "complexContent") {
            const auto extension = only_child(child, "extension", name);
            const auto base = type(resolve_attribute(extension, "base"));
            if (!base.complex) fail("{}: complexContent extends a simple type", name.local);
            if (base.complex->mixed || node.attribute("mixed") || child.attribute("mixed")) {
                refuse("{}: extended mixed content is not supported", name.local);
            }
            out.items.push_back(base.complex->content);
            attributes.append_range(base.complex->attributes);
            out.items.push_back(complex_content(extension, name, attributes));
        } else if (what == "simpleContent") {
            const auto extension = only_child(child, "extension", name);
            const auto base = type(resolve_attribute(extension, "base"));
            if (!base.simple) refuse("{}: extends another simpleContent", name.local);
            // Empty text would be written as a missing event, which the engine cannot express.
            auto text = *base.simple;
            text.min_length = std::max(text.min_length, 1u);
            out.items.push_back({.name = {"", "value"},
                                 .type = {.simple = std::make_shared<const simple_type>(std::move(text))},
                                 .text = true});
            if (!complex_content(extension, name, attributes).items.empty()) {
                refuse("{}: elements in simpleContent", name.local);
            }
        } else if (what == "attribute") {
            attributes.push_back(attribute(child, name));
        } else {
            refuse("{}: unsupported <{}>", name.local, what);
        }
    }
    return out;
}

particle schema_set::attribute(pugi::xml_node node, const qname& owner) {
    for (const auto a : node.attributes()) {
        const std::string_view key = a.name();
        if (key != "name" && key != "type" && key != "use") {
            refuse("{}: unsupported attribute declaration ({})", owner.local, key);
        }
    }
    const std::string_view use = node.attribute("use").as_string("optional");
    if (!node.attribute("name") || !node.attribute("type") || (use != "optional" && use != "required")) {
        refuse("{}: unsupported attribute declaration", owner.local);
    }
    const std::string name = node.attribute("name").value();
    auto t = type(resolve_attribute(node, "type"));
    if (!t.simple) fail("{}: attribute {} needs a simple type", owner.local, name);
    return {.min = use == "required" ? 1u : 0u,
            .name = {qualified_attributes_[owner.uri] ? owner.uri : "", name},
            .type = std::move(t),
            .attribute = true};
}

particle schema_set::group(pugi::xml_node node, const qname& name) {
    particle out{.what = tag(node) == "choice" ? particle::form::choice : particle::form::sequence,
                 .min = min_occurs(node, name)};
    for (const auto child : children(node)) {
        const auto what = tag(child);
        if (what == "element") {
            out.items.push_back(reference(child, name.uri));
        } else if (what == "sequence" || what == "choice") {
            out.items.push_back(group(child, name));
        } else if (what == "any") {
            const std::string_view ns = child.attribute("namespace").as_string("##any");
            if (ns != "##any" && ns != "##other") refuse("{}: unsupported wildcard", name.local);
            out.items.push_back({.min = min_occurs(child, name), .max = max_occurs(child, name), .name = wildcard,
                                 .why = name.local + ": wildcards are not supported"});
        } else {
            refuse("{}: unsupported <{}>", name.local, what);
        }
    }
    // Repeating changes the grammar only after the first item, which cannot be passed when
    // nothing in the group can be read or written.
    if (max_occurs(node, name) != 1 && !is_opaque(out)) {
        const auto why = name.local + ": repeated groups are not supported";
        if (!lenient_) throw unsupported_error(why);
        make_opaque(out, why);
    }
    return out;
}

}  // namespace mexido::schema
