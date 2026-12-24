#pragma once

// Loads XSD files into a small resolved model.
//
// Anything that is not understood throws unsupported_error, so that a schema never silently
// produces wrong bytes.

#include <compare>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <pugixml.hpp>

#include "mexido/xml.hpp"

namespace mexido::schema {

using mexido::schema_error;

/// A valid schema, as far as we know, but not one that we understand.
struct unsupported_error : schema_error {
    using schema_error::schema_error;
};

/// Holds every xs:long and every xs:unsignedLong.
__extension__ using wide = __int128;
std::string to_string(wide value);

inline constexpr std::uint32_t unbounded = 0xffffffff;

struct qname {
    std::string uri;
    std::string local;

    friend bool operator==(const qname&, const qname&) = default;
    /// EXI sorts by local name first.
    friend std::strong_ordering operator<=>(const qname& a, const qname& b) {
        const auto by_local = a.local <=> b.local;
        return by_local != 0 ? by_local : a.uri <=> b.uri;
    }
};

inline const qname wildcard{"", "*"};

/// The namespace that a prefix stands for at this node, or null.
std::optional<std::string_view> lookup(pugi::xml_node node, std::string_view prefix);

enum class kind : std::uint8_t { string, uri, boolean, integer, big_integer, hex, base64 };

struct simple_type {
    kind base{};
    qname name{};  // empty for built-in types
    wide lo = 0;
    wide hi = 0;
    std::uint32_t min_length = 0;
    std::uint32_t max_length = unbounded;
    std::vector<std::string> values{};  // of an enumeration

    friend bool operator==(const simple_type&, const simple_type&) = default;
};

struct complex_type;

/// At most one is set. Neither: the element has an event code, but cannot be read or written.
struct type_ref {
    std::shared_ptr<const simple_type> simple{};
    std::shared_ptr<const complex_type> complex{};

    explicit operator bool() const { return simple || complex; }
};

struct particle {
    enum class form : std::uint8_t { element, sequence, choice };

    form what = form::element;
    std::uint32_t min = 1;
    std::uint32_t max = 1;

    // An element.
    qname name{};
    type_ref type{};
    bool attribute = false;  // an attribute is a leaf before the content
    bool text = false;       // the character content of an element that also has attributes
    std::string why{};       // without a type: the reason. Not part of comparisons

    // A group.
    std::vector<particle> items{};
};

struct complex_type {
    qname name;
    particle content;
    std::vector<particle> attributes;
    bool abstract = false;
    bool mixed = false;  // text may appear between the elements; it cannot be read or written
};

/// Compare by structure, because every schema set has its own copy of a shared type.
bool operator==(const type_ref& a, const type_ref& b);
bool operator==(const particle& a, const particle& b);
bool operator==(const complex_type& a, const complex_type& b);

/// All schemas reachable from one main XSD: exactly what EXI builds grammars from.
class schema_set {
public:
    /// Imports are looked for next to the importing file, then by file name in `search`.
    /// Elements in `opaque` keep their event code but have no content model.
    /// If `lenient`, so do elements whose declaration is not supported.
    schema_set(const std::filesystem::path& main, std::vector<std::filesystem::path> search, std::set<qname> opaque,
               bool lenient = false);

    const std::string& target_namespace() const { return target_namespace_; }

    /// The root of the main schema.
    pugi::xml_node main() const { return documents_.front()->document_element(); }

    /// Every global element, in the order of their event codes.
    const std::map<qname, pugi::xml_node>& globals() const { return elements_; }

    /// Every named element, at any depth.
    const std::map<qname, std::vector<pugi::xml_node>>& declared() const { return declared_; }

    particle element(const qname& name);

    /// An element that may start a fragment, wherever the schema declares it.
    particle fragment_element(const qname& name);

private:
    std::string load(const std::filesystem::path& path);
    std::filesystem::path find(const std::filesystem::path& importer, const std::string& location) const;

    pugi::xml_node global_element(const qname& name) const;
    particle reference(pugi::xml_node node, const std::string& ns);
    particle declaration(pugi::xml_node node, const std::string& ns);
    type_ref declared_type(pugi::xml_node node, const qname& name, const std::string& ns);
    qname declared_name(pugi::xml_node node, const std::string& ns) const;
    type_ref type(const qname& name);
    type_ref define(pugi::xml_node node, const qname& name);
    simple_type simple(pugi::xml_node node, const qname& name);
    const simple_type& simple_base(const type_ref& base, const qname& name) const;
    particle complex_content(pugi::xml_node node, const qname& name, std::vector<particle>& attributes);
    particle attribute(pugi::xml_node node, const qname& owner);
    particle group(pugi::xml_node node, const qname& name);

    std::set<qname> opaque_;
    bool lenient_;
    std::vector<std::filesystem::path> search_;
    std::string target_namespace_;
    std::vector<std::unique_ptr<pugi::xml_document>> documents_;  // the nodes below live in them
    std::set<std::filesystem::path> loaded_;
    std::map<qname, pugi::xml_node> elements_;
    std::map<qname, pugi::xml_node> type_nodes_;
    std::map<qname, std::vector<pugi::xml_node>> declared_;
    std::map<qname, std::vector<qname>> substitutes_;  // head -> direct members
    std::map<std::string, bool> qualified_attributes_;
    std::map<std::string, bool> qualified_elements_;
    std::map<qname, type_ref> types_;
    std::set<qname> in_progress_;
};

}  // namespace mexido::schema
