#pragma once

// What the encoder and the decoder of XML documents share: the grammars and their event codes.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <pugixml.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "mexido/xml/codec.hpp"
#include "schema/automaton.hpp"
#include "schema/grammar.hpp"
#include "schema/xsd.hpp"
#include "values/names.hpp"
#include "values/strings.hpp"
#include "values/values.hpp"

#include "codec/entities.hpp"

namespace mexido {

using schema::automaton;
using schema::complex_type;
using schema::particle;
using schema::production;
using schema::qname;
using schema::type_ref;
using event = schema::production::event;

inline constexpr std::string_view xsi = name_table::xsi;
inline const qname xsi_type{std::string(xsi), "type"};
inline const qname xsi_nil{std::string(xsi), "nil"};
inline const qname xml_space{name_table::xml, "space"};

/// These only say where a schema is, and are left out.
inline bool is_schema_location(const qname& name) {
    return name.uri == xsi && (name.local == "schemaLocation" || name.local == "noNamespaceSchemaLocation");
}
inline bool is_boolean(std::string_view text) {
    const auto word = trimmed(text);
    return word == "true" || word == "false" || word == "1" || word == "0";
}

/// Types may contain themselves, and each level takes stack.
inline constexpr std::size_t max_depth = 256;

// --- event codes -------------------------------------------------------------

/// Events that EXI allows besides those of the schema. They share one code of the first level, and
/// differ in the second.
enum class other : std::uint8_t {
    end,
    type,  // xsi:type
    nil,   // xsi:nil
    attribute,
    untyped_attribute,  // with a value that is not of its type. The third level says which one
    declaration,        // of a namespace
    self_contained,
    element,
    text,
    entity,  // a reference to one
    doctype,
    note,  // a comment or a processing instruction, which differ in the third level
};

/// The events of the second level of a state, in the order of their codes.
class other_events {
public:
    void add(other what) { events_[count_++] = what; }
    bool empty() const { return count_ == 0; }
    unsigned width() const { return schema::code_width(count_); }
    std::optional<std::uint32_t> code(other what) const {
        const auto* const at = std::find(events_.begin(), events_.begin() + count_, what);
        if (at == events_.begin() + count_) return std::nullopt;
        return static_cast<std::uint32_t>(at - events_.begin());
    }
    std::optional<other> at(std::size_t code) const {
        return code < count_ ? std::optional(events_[code]) : std::nullopt;
    }

private:
    std::array<other, 11> events_{};
    std::size_t count_ = 0;
};

/// Whether documents may differ from the schema in every way. Without `validate`, strict EXI only
/// allows what its shorter event codes can express.
inline bool allows_deviations(const exi_options& o) { return !o.strict && !o.validate; }

inline bool has_notes(const exi_options& o) { return o.comments || o.processing_instructions; }

/// Where in an element.
enum class place : std::uint8_t {
    first,    // the first state of the grammar
    before,   // the content
    content,  // after the first part of it
};

/// EXI 8.5.4.4. The last two only matter to strict EXI.
inline other_events undeclared(const exi_options& o, place where, bool can_end, bool has_subtypes, bool nillable) {
    other_events out;
    if (o.strict) {
        if (where == place::first && has_subtypes) out.add(other::type);
        if (where == place::first && nillable) out.add(other::nil);
        return out;
    }
    if (!can_end) out.add(other::end);
    if (where == place::first) {
        out.add(other::type);
        out.add(other::nil);
    }
    if (where != place::content) {
        out.add(other::attribute);
        out.add(other::untyped_attribute);
    }
    if (where == place::first && o.prefixes) out.add(other::declaration);
    if (where == place::first && o.self_contained) out.add(other::self_contained);
    out.add(other::element);
    out.add(other::text);
    if (o.dtd) out.add(other::entity);
    if (has_notes(o)) out.add(other::note);
    return out;
}

/// Before and after the root element (EXI 8.4 and 8.5).
inline other_events outside(const exi_options& o, bool may_have_doctype) {
    other_events out;
    if (o.dtd && may_have_doctype) out.add(other::doctype);
    if (has_notes(o)) out.add(other::note);
    return out;
}

/// The grammar of an element that the schema does not know (EXI 8.4.3). It learns: what occurred
/// once gets a short code. The latest addition has code 0.
struct built_in {
    struct entry {
        event what;
        qname name{};
        friend bool operator==(const entry&, const entry&) = default;
        friend auto operator<=>(const entry&, const entry&) = default;
    };
    class state {
    public:
        std::size_t size() const { return known_.size(); }
        const entry& at(std::size_t code) const { return known_[size() - 1 - code]; }
        std::optional<std::size_t> code(const entry& e) const {
            const auto at = numbers_.find(e);
            if (at == numbers_.end()) return std::nullopt;
            return size() - 1 - at->second;
        }
        void add(entry e) {
            numbers_.emplace(e, size());
            known_.push_back(std::move(e));
        }

    private:
        std::vector<entry> known_{};
        std::map<entry, std::size_t> numbers_{};
    };
    state start{};    // until the first content
    state content{};  // after that

    built_in() { content.add({event::end}); }

    /// What may be new.
    static other_events events(const exi_options& o, bool started) {
        other_events out;
        if (!started) {
            out.add(other::end);
            out.add(other::attribute);
            if (o.prefixes) out.add(other::declaration);
            if (o.self_contained) out.add(other::self_contained);
        }
        out.add(other::element);
        out.add(other::text);
        if (o.dtd) out.add(other::entity);
        if (has_notes(o)) out.add(other::note);
        return out;
    }
};

// --- the schema --------------------------------------------------------------

std::string expected(const automaton::state& s);

/// The production that a name leads to. Declared names come before wildcards. For EXI, a wildcard
/// for other namespaces lets everything through, unless `validates`.
std::optional<std::size_t> find(const automaton::state& s, const complex_type& type, const qname& name,
                                bool is_attribute, bool validates);

inline std::optional<std::size_t> code_of(const automaton::state& s, event what) {
    const auto* const p = s.find(what);
    if (p == nullptr) return std::nullopt;
    return static_cast<std::size_t>(p - s.productions.data());
}

/// The codes of the third level for attributes with an untyped value: one for each attribute that is
/// declared here, in the same order as in the first level, and one for all others.
inline std::size_t untyped_attributes(const automaton::state& s) {
    return 1 + static_cast<std::size_t>(std::ranges::count(s.productions, event::attribute, &production::what));
}

/// The types of values. Without `validate`, they do not have the limits that make no difference to EXI.
class value_types {
public:
    using type = std::shared_ptr<const schema::simple_type>;

    explicit value_types(const exi_options& options) : relaxed_(!options.validate) {}

    type of(const particle& p) {
        if (!relaxed_ || p.type.simple->is_enumeration()) return p.type.simple;
        auto& found = known_[p.type.simple];
        if (!found) found = std::make_shared<const schema::simple_type>(values::without_limits(*p.type.simple));
        return found;
    }

private:
    bool relaxed_;
    std::map<type, type> known_{};
};

const std::string& reason(const particle& p);
bool accepts_empty(const particle& p, const schema::simple_type& type);
bool has_fixed_value(const particle& p, std::string_view text);
bool is_derived(const type_ref& type, const type_ref& from);

/// EXI does not check how often the items of an xs:all occur. Returns what is wrong.
std::string check_all(const automaton& g, const std::vector<std::size_t>& items);

/// The type of elements that a fragment can contain, but that are declared with several types.
inline bool is_relaxed(const type_ref& type) { return type.complex && type.complex->any_declared; }
constexpr std::string_view not_validated = "is declared with several types, so it cannot be validated on its own";

struct xml_codec::state {
    exi_options options{};
    bool informed;  // by a schema, if only by the one of XML Schema itself
    schema::schema_set schemas{};
    schema::roots document{};
    schema::roots fragment{};
    name_table names{};
    std::map<std::pair<const complex_type*, bool>, std::unique_ptr<automaton>> grammars{};
    std::map<qname, particle> elements[2]{};  // that start a document or a fragment
    // For headers that ask for something else.
    std::unique_ptr<state> header_codec{};
    std::unique_ptr<state> with_types{};
    std::unique_ptr<state> with_nothing{};

    explicit state(schema::schema_set all)
        : informed(true),
          schemas(std::move(all)),
          document(document_roots(schemas)),
          fragment(fragment_roots(schemas)),
          names(schemas.names()) {}
    /// Without any schema.
    state() : informed(false) {}

    /// With `nil`, for an element that has xsi:nil="true".
    automaton& grammar_of(const type_ref& type, bool nil);

    const schema::roots& roots(content what) const { return what == content::document ? document : fragment; }
    const particle& root(const qname& name, content what);

    /// A self-contained element. Its type is that of a fragment, so that it can be read without knowing
    /// where it was, but `here`, how it is declared at its place, can have another default value.
    const particle& contained(const qname& name, const particle* here) {
        const auto& general = root(name, content::fragment);
        return here && general.type && !is_relaxed(general.type) ? *here : general;
    }

    /// The element that an event of the grammar of `parent` starts.
    const particle& element_of(const production& p, const complex_type& parent) {
        return parent.any_declared ? root(p.of->name, content::fragment) : *p.of;
    }

    /// The declaration that a wildcard leads to, or null.
    const particle* global(const qname& name) {
        return schemas.globals().contains(name) ? &root(name, content::document) : nullptr;
    }
};

/// The event codes of the elements that a document or fragment starts with: one of each known
/// element, one for all others, and in a fragment that of its end.
class root_codes {
public:
    root_codes(const xml_codec::state& codec, content what)
        : roots_(codec.roots(what)), what_(what), learns_(what == content::fragment && !codec.informed) {}

    content what() const { return what_; }
    std::size_t count() const { return is_finished_ ? 1 : unknown() + (what_ == content::fragment ? 2 : 1); }
    std::size_t unknown() const { return roots_.codes.size() + learned_.size(); }
    std::optional<std::size_t> code(const qname& name) const {
        if (const auto known = roots_.codes.find(name); known != roots_.codes.end()) return known->second;
        const auto known = learned_.find(name);
        if (known == learned_.end()) return std::nullopt;
        return learned_.size() - 1 - known->second;
    }
    std::optional<qname> name(std::size_t code) const {
        for (const auto& [name, number] : roots_.codes) {
            if (number == code) return name;
        }
        if (code < learned_.size()) return names_[learned_.size() - 1 - code];
        return std::nullopt;
    }
    /// Only without a schema (EXI 8.4.2). The latest one has code 0.
    void learn(const qname& name) {
        if (learns_ && learned_.emplace(name, learned_.size()).second) names_.push_back(name);
    }
    /// After the root element of a document.
    void finish() { is_finished_ = true; }

private:
    const schema::roots& roots_;
    content what_;
    bool learns_;
    bool is_finished_ = false;
    std::map<qname, std::size_t> learned_{};
    std::vector<qname> names_{};
};

/// Two elements in one: what a grammar may be left for in its first state (EXI 8.5.4.4.2).
struct exits {
    bool has_subtypes = false;
    bool nillable = false;
};

inline other_events undeclared(const exi_options& o, const automaton& g, std::size_t at, bool started, exits e) {
    const auto where = started ? place::content : at == 0 ? place::first : place::before;
    return undeclared(o, where, g.at(at).find(event::end) != nullptr, e.has_subtypes, e.nillable);
}

inline exits exits_of(xml_codec::state& codec, const exi_options& o, const type_ref& type, const particle& p) {
    if (!o.strict) return {};
    if (type.complex && type.complex->any_declared) return {true, true};  // EXI 8.5.4.4.2
    const bool is_union = type.simple && type.simple->base == schema::kind::any_of;
    return {is_union || codec.schemas.has_named_subtypes(type), p.nillable};
}

// --- text that XML restricts -------------------------------------------------

inline bool is_comment(std::string_view text) {
    return is_xml_text(text) && !text.contains("--") && !text.ends_with('-') && !text.contains('\r');
}

/// A processing instruction.
inline bool is_instruction(std::string_view target, std::string_view text) {
    const auto is = [&](std::size_t i, char c) { return (target[i] | 0x20) == c; };
    if (target.size() == 3 && is(0, 'x') && is(1, 'm') && is(2, 'l')) return false;
    return is_xml_name(target) && is_xml_text(text) && !text.contains("?>") && !text.contains('\r') &&
           (text.empty() || !white_space.contains(text[0]));
}

struct doctype {
    std::string name{};
    std::string public_id{};
    std::string system_id{};
    std::string text{};  // what is between [ and ]

    std::string to_xml() const;
    friend bool operator==(const doctype&, const doctype&) = default;
};

/// What follows "<!DOCTYPE". Null if malformed.
std::optional<doctype> read_doctype(std::string_view text);

inline bool is_known_entity(std::string_view name) {
    constexpr std::string_view known[]{"lt", "gt", "amp", "quot", "apos"};
    return std::ranges::contains(known, name);
}

// --- both directions ---------------------------------------------------------

/// Throws schema_error if they contradict each other, or say something impossible.
void check_options(const exi_options& options);

/// What comes before the body, without padding: the cookie, and the options if they are to be there.
struct stream_header {
    std::vector<std::uint8_t> bytes{};  // the last one may have fewer bits, on the right
    std::size_t bits = 0;
};
stream_header header_of(const schema::schema_set& schemas, const exi_options& options, content what);

/// Whether values are grouped by channel.
inline bool has_channels(const exi_options& o) { return o.compression || o.pre_compression; }
inline bool is_aligned(const exi_options& o) { return o.byte_aligned || has_channels(o); }

/// Appends the body of a stream. Failures of `w` are left for the caller. Throws document_error.
/// Leaves compressing to the caller too: `stream_ends` gets the size of `w` at the end of each part
/// to compress.
void encode_body(xml_codec::state& codec, const exi_options& options, const source_text& source,
                 const pugi::xml_document& document, content what, bit_writer& w,
                 std::vector<std::size_t>& stream_ends);

/// Reads the body of a stream. Throws document_error. `found` gets the self-contained elements, with
/// the number of bytes from their first one to the end of `r` as `begin`.
std::string decode_body(xml_codec::state& codec, const exi_options& options, content what, layout form, bit_reader& r,
                        std::vector<self_contained_element>* found = nullptr);

/// The same for a self-contained element, where `r` begins.
std::string decode_self_contained(xml_codec::state& codec, const exi_options& options, layout form, bit_reader& r);

}  // namespace mexido
