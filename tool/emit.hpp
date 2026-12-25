#pragma once

// Writes the C++ code. Each XML namespace becomes
//
// - a header with plain structs, enums and the encode/decode declarations, for users;
// - a *_grammar.hpp header with the constexpr grammar tables, for the engine;
// - if it has messages, two sources that instantiate the engine, so users never compile it.

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "mexido/xml/codec.hpp"
#include "schema/grammar.hpp"
#include "schema/xsd.hpp"
#include "values/representations.hpp"

namespace mexido::generator {

/// One generated header, holding the types of one XML namespace.
struct unit {
    std::string uri;
    std::string cpp_namespace;
    std::string header;
};

class emitter {
public:
    /// Of the options, message classes know strict, byte_aligned, compression, pre_compression,
    /// representations and those about the header.
    emitter(std::vector<unit> units, exi_options options);

    /// Adds what is wanted from one schema set: complete documents, and elements that are encoded
    /// on their own. The names are elements of its target namespace. `schemas` must outlive this.
    void add(schema::schema_set& schemas, const std::vector<std::string>& messages,
             const std::vector<std::string>& fragments);

    /// File name -> contents.
    std::map<std::string, std::string> files() const;

    /// The grammars as text, for debugging.
    const std::string& dump() const { return dump_; }

private:
    struct body {
        std::vector<std::string> types{};
        std::vector<std::string> grammars{};
        std::set<std::string> includes{};
        std::map<std::string, schema::qname> names{};
        std::vector<std::string> messages{};
        std::vector<std::string> fragments{};
    };
    struct value {
        std::string type;
        std::string codec;
        bool recursive = false;
    };
    struct function {
        std::string signature;
        std::string schema;
    };

    const unit& unit_of(const schema::qname& name) const;
    std::string reference(const schema::qname& name, const std::string& user);
    std::string full_name(const schema::qname& name) const;
    void claim(const schema::qname& name);

    value describe(const schema::type_ref& type, const std::string& user);
    value describe_simple(const schema::simple_type& type, const std::string& user);
    value describe_integer(const schema::simple_type& type) const;
    value nillable(value v, const schema::type_ref& type);
    bool is_replaceable(const schema::type_ref& type);
    void enumeration(const schema::simple_type& type);
    bool structure(const schema::complex_type& type);
    void forward(const schema::complex_type& type, const std::string& user);
    std::string table(const schema::grammar& g, const std::vector<std::string>& fields,
                      const std::vector<std::string>& names, const std::map<int, std::size_t>& numbers);
    void dump_grammar(const schema::grammar& g);
    std::vector<std::string> add_roots(const std::string& uri, std::string_view name, const schema::roots& roots,
                                       const std::vector<schema::particle>& elements);
    unsigned width(const schema::grammar::state& s) const;
    bool is_grouped() const { return options_.compression || options_.pre_compression; }
    std::size_t channel(const schema::qname& name);

    std::vector<function> encoders(const body& b) const;
    static std::vector<function> decoders(const body& b);
    std::string declarations(const body& b) const;

    std::vector<unit> units_;
    exi_options options_;
    schema::schema_set* schemas_ = nullptr;     // those being added
    representations representations_{};          // of the types in them
    std::set<schema::qname> represented_;        // types of the options that a schema has
    std::map<schema::qname, bool> replaceable_;  // strict EXI: whether xsi:type could change the type
    std::map<schema::qname, std::size_t> channels_;  // numbers for what has values, if they are grouped
    std::map<std::string, body> bodies_;  // by XML namespace
    std::map<schema::qname, schema::simple_type> enumerations_;
    std::map<schema::qname, const schema::complex_type*> structures_;
    std::set<const schema::complex_type*> open_;    // being written: whatever they contain comes first
    std::set<const schema::complex_type*> forward_;  // already declared, because they contain themselves
    std::string dump_;
};

}  // namespace mexido::generator
