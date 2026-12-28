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

#include "mexido/xml/codec.hpp"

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

/// The name of particles that stand for any element.
inline const qname wildcard{"", "*"};
inline constexpr std::string_view xs = "http://www.w3.org/2001/XMLSchema";

/// The namespace that a prefix stands for at this node, or null.
std::optional<std::string_view> lookup(pugi::xml_node node, std::string_view prefix);

enum class kind : std::uint8_t { string, uri, boolean, integer, decimal, floating, date_time, hex, base64, list, any_of };

/// Which parts a kind::date_time has.
enum class date_form : std::uint8_t { date_time, date, time, year, year_month, month, month_day, day };

/// The bounds of integers without limit. Larger than what a schema may say.
inline constexpr wide highest = [] {
    wide n = 1;
    for (int i = 0; i < 37; ++i) n *= 10;
    return n;
}();
inline constexpr wide lowest = -highest;

struct bound {
    std::string value{};
    bool inclusive = true;

    friend bool operator==(const bound&, const bound&) = default;
};

struct simple_type {
    kind base{};
    qname name{};
    bool is_named = false;       // by the schema. Others are called after their element
    std::vector<qname> bases{};  // named types that this one is derived from, nearest first
    date_form form{};
    wide lo = lowest;  // of an integer
    wide hi = highest;
    std::optional<bound> lower{};  // of a decimal or floating point number
    std::optional<bound> upper{};
    std::uint32_t total_digits = unbounded;
    std::uint32_t fraction_digits = unbounded;
    std::uint32_t min_length = 0;
    std::uint32_t max_length = unbounded;
    std::vector<std::string> values{};  // of an enumeration
    bool has_pattern = false;
    bool qualified = false;  // xs:QName or xs:NOTATION: a string that means nothing without the prefixes
    std::vector<std::uint32_t> characters{};                      // EXI 7.1.10.1; empty: any
    std::vector<std::shared_ptr<const simple_type>> members{};  // of a union, or the item of a list

    /// EXI ignores the enumeration values of lists, unions and qualified names (7.2).
    bool is_enumeration() const {
        return !values.empty() && base != kind::list && base != kind::any_of && !qualified;
    }
};
bool operator==(const simple_type& a, const simple_type& b);

struct complex_type;

/// At most one is set. Neither: the element has an event code, but cannot be read or written.
struct type_ref {
    std::shared_ptr<const simple_type> simple{};
    const complex_type* complex = nullptr;  // belongs to the schema_set; types may contain themselves

    explicit operator bool() const { return simple || complex; }
};

/// What a wildcard matches.
struct namespaces {
    enum class form : std::uint8_t { any, other, listed };

    form what = form::any;
    std::vector<std::string> uris{};  // other: the one that does not match; listed: in the order of the schema

    bool matches(std::string_view uri) const;
    friend bool operator==(const namespaces&, const namespaces&) = default;
};

struct particle {
    /// `all` lets its items come in any order, which EXI treats as a repeated choice.
    enum class form : std::uint8_t { element, sequence, choice, all };

    form what = form::element;
    std::uint32_t min = 1;
    std::uint32_t max = 1;

    // An element.
    qname name{};
    type_ref type{};
    bool attribute = false;  // an attribute is a leaf before the content
    bool text = false;       // the character content of an element that also has attributes
    bool nillable = false;
    bool abstract = false;  // an element that no valid document contains
    std::optional<std::string> default_value{};  // also when it is fixed
    bool fixed = false;
    bool may_have_default = false;  // of several declarations of an element, only some have this default value
    std::optional<namespaces> any{};  // a wildcard, named `wildcard`
    std::string why{};                // without a type: the reason. Not part of comparisons

    // A group.
    std::vector<particle> items{};
};

struct complex_type {
    qname name;
    std::vector<qname> bases{};
    bool anonymous = false;
    bool abstract = false;
    bool mixed = false;  // text may appear between the elements
    particle content{.what = particle::form::sequence};
    std::vector<particle> attributes{};
    std::optional<namespaces> any_attribute{};
    bool any_declared = false;  // every attribute and element of the schema, in any order (EXI 8.5.3)
    std::string why{};  // not empty: the reason that this type cannot be used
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

    /// Only the types of XML Schema.
    schema_set();
    /// The text of a schema, for one that is part of this library.
    explicit schema_set(std::string_view text);

    const std::string& target_namespace() const { return target_namespace_; }

    /// The root of the main schema.
    pugi::xml_node main() const { return documents_.front()->document_element(); }

    /// Every global element, in the order of their event codes.
    const std::map<qname, pugi::xml_node>& globals() const { return elements_; }

    /// Every named element, at any depth.
    const std::map<qname, std::vector<pugi::xml_node>>& declared() const { return declared_; }

    /// The local names of all elements, attributes and types by namespace, which start the name
    /// tables of EXI. Includes the namespaces that only wildcards mention.
    const std::map<std::string, std::set<std::string>>& names() const { return names_; }

    particle element(const qname& name);

    /// An element that may start a fragment, wherever the schema declares it. If that is at several
    /// places with different types, its type is fragment_type().
    particle fragment_element(const qname& name);

    /// A global type or attribute, if there is one.
    type_ref find_type(const qname& name);
    std::optional<particle> find_attribute(const qname& name);

    /// Whether a type with a name of its own is derived directly from this one.
    bool has_named_subtypes(const type_ref& type);

private:
    std::string load(const std::filesystem::path& path, const std::string* including);
    std::string load(std::unique_ptr<pugi::xml_document> document, const std::filesystem::path& path,
                     const std::string* including);
    std::filesystem::path find(const std::filesystem::path& importer, const std::string& location) const;
    bool replaces(pugi::xml_node group, const std::string& ns) const;
    void collect_names(pugi::xml_node node, const std::string& ns);

    pugi::xml_node global_element(const qname& name) const;
    void redefine(pugi::xml_node node, const std::string& ns);
    const complex_type* fragment_type();
    std::optional<qname> type_name(pugi::xml_node declaration) const;
    pugi::xml_node typed_declaration(pugi::xml_node node) const;
    bool have_same_type(const std::vector<pugi::xml_node>& declarations) const;
    particle reference(pugi::xml_node node, const std::string& ns);
    particle declaration(pugi::xml_node node, const std::string& ns);
    type_ref declared_type(pugi::xml_node node, const qname& name, const std::string& ns);
    qname declared_name(pugi::xml_node node, const std::string& ns) const;
    type_ref type(const qname& name);
    type_ref define(pugi::xml_node node, qname name);
    simple_type simple(pugi::xml_node node, const qname& name);
    std::shared_ptr<const simple_type> simple_child(pugi::xml_node node, const char* attribute, const qname& name);
    simple_type restricted(simple_type base, pugi::xml_node restriction, const qname& name);
    const complex_type* any_type();
    void complete(complex_type& type);
    void complete_all();
    const complex_type& complete_base(const type_ref& base, const qname& name);
    void complex_content(pugi::xml_node node, complex_type& out);
    void derived_content(pugi::xml_node node, complex_type& out);
    void attributes(pugi::xml_node node, complex_type& out);
    std::optional<particle> attribute(pugi::xml_node node, const std::string& ns);
    particle global_attribute(const qname& name);
    particle group(pugi::xml_node node, const qname& name);
    particle named_group(pugi::xml_node node, const qname& name);

    std::set<qname> opaque_;
    bool lenient_;
    std::vector<std::filesystem::path> search_;
    std::string target_namespace_;
    std::vector<std::unique_ptr<pugi::xml_document>> documents_;  // the nodes below live in them
    std::set<std::pair<std::filesystem::path, std::string>> loaded_;
    std::map<qname, pugi::xml_node> elements_;
    std::map<qname, pugi::xml_node> type_nodes_;
    std::map<qname, pugi::xml_node> attributes_;
    std::map<qname, pugi::xml_node> groups_;
    std::map<qname, pugi::xml_node> attribute_groups_;
    std::map<qname, std::vector<pugi::xml_node>> declared_;
    std::map<qname, std::vector<pugi::xml_node>> declared_attributes_;
    std::set<std::pair<std::string, qname>> replaced_;  // groups that a <redefine> does not use any more
    int redefinitions_ = 0;
    std::map<std::string, std::set<std::string>> names_;
    std::map<qname, int> anonymous_;  // how many types without name would be named after this
    std::map<qname, std::vector<qname>> substitutes_;  // head -> direct members

    // Complex types are registered first and filled in later, because they may contain themselves
    // or types derived from them.
    std::map<pugi::xml_node, type_ref> types_;
    std::map<const complex_type*, std::pair<std::unique_ptr<complex_type>, pugi::xml_node>> complex_;
    std::vector<complex_type*> incomplete_;
    std::set<const complex_type*> done_;
    std::set<pugi::xml_node> in_progress_;
    std::map<std::string, std::shared_ptr<const simple_type>> built_in_;  // that were used
    std::unique_ptr<complex_type> any_type_;
    std::unique_ptr<complex_type> fragment_type_;
    std::optional<std::set<qname>> with_subtypes_{};
};

/// The characters that a string with these patterns may contain (EXI appendix E). Empty when EXI
/// does not restrict them.
std::vector<std::uint32_t> characters_of(const std::vector<std::string>& patterns);

}  // namespace mexido::schema
