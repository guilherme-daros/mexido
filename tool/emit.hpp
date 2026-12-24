#pragma once

// Writes the C++ code. Each XML namespace becomes
//
// - a header with plain structs, enums and the encode/decode declarations, for users;
// - a *_grammar.hpp header with the constexpr grammar tables, for the engine;
// - if it has messages, two sources that instantiate the engine, so users never compile it.

#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "grammar.hpp"
#include "xsd.hpp"

namespace mexido::generator {

/// One generated header, holding the types of one XML namespace.
struct unit {
    std::string uri;
    std::string cpp_namespace;
    std::string header;
};

class emitter {
public:
    explicit emitter(std::vector<unit> units);

    /// Adds what is wanted from one schema set: complete documents, and elements that are encoded
    /// on their own. The names are elements of its target namespace.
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
    void enumeration(const schema::simple_type& type);
    void structure(const std::shared_ptr<const schema::complex_type>& type);
    std::string table(const schema::grammar& g, const std::vector<std::string>& fields,
                      const std::vector<std::string>& names, const std::map<int, std::size_t>& numbers) const;
    void dump_grammar(const schema::grammar& g);
    std::vector<std::string> add_roots(const std::string& uri, std::string_view name, const schema::roots& roots,
                                       const std::vector<schema::particle>& elements);

    static std::vector<function> encoders(const body& b);
    static std::vector<function> decoders(const body& b);
    static std::string declarations(const body& b);

    std::vector<unit> units_;
    std::map<std::string, body> bodies_;  // by XML namespace
    std::map<schema::qname, schema::simple_type> enumerations_;
    std::map<schema::qname, std::shared_ptr<const schema::complex_type>> structures_;
    std::string dump_;
};

}  // namespace mexido::generator
