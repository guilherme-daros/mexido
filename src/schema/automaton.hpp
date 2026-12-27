#pragma once

// The EXI grammar of a type (EXI 1.0, section 8.5.4), for the codec that reads schemas at run time.
//
// EXI describes a particle with maxOccurs="5" as five copies. Here a state is a set of places in
// the content model, each with the number of occurrences so far, and states are only made when a
// document gets there. That covers every nesting of repeated groups without the copies.
//
// Generated classes use the tables of schema/grammar.hpp instead, which are smaller but cannot express
// repeated groups. Both must give the same event codes.

#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "schema/xsd.hpp"

namespace mexido::schema {

/// One event that a state allows.
struct production {
    enum class event : std::uint8_t {
        attribute,      // AT(qname)
        any_attribute,  // AT(uri:*) or AT(*)
        element,        // SE(qname)
        any_element,    // SE(uri:*) or SE(*)
        end,            // EE
        value,          // CH with the type of the element
        text,           // CH between elements
    };

    event what;
    const particle* of = nullptr;        // attribute, element, any_element, value
    const std::string* uri = nullptr;    // the namespace of a wildcard, if it stands for just one
    std::size_t item = 0;                // which leaf of the content model
};

class automaton {
public:
    struct state {
        /// In the order of the event codes. One more code starts the undeclared productions.
        std::vector<production> productions{};
        std::vector<std::size_t> next{};
        bool in_content = true;  // no required attribute is missing

                const production* find(production::event what) const;
    };

    /// With `empty`, the grammar of an element with xsi:nil="true": only the attributes.
    automaton(const complex_type& type, bool empty);

    const complex_type& type() const { return type_; }
    const state& at(std::size_t index) const { return *states_[index]; }
    /// The state after production number `code`.
    std::size_t follow(std::size_t index, std::size_t code);
    /// The state when there are no more attributes. The same as the first if the type has none.
    std::size_t content_start() { return type_.any_declared ? states_.size() - 1 : state_of(content_start_); }
    /// Whether the content is a single value.
    bool has_value() const { return nodes_.size() == 2 && nodes_[1].of->text; }

    /// The items of an xs:all, which EXI does not count: the leaves of each.
    struct counted {
        std::string name;
        std::uint32_t min;
        std::uint32_t max;
        std::size_t first;
        std::size_t last;
    };
    const std::vector<counted>& all_items() const { return all_; }

private:
    using counts = std::vector<std::uint32_t>;  // one per group around a leaf, and one for itself

    struct node {
        const particle* of;
        std::size_t parent;
        std::size_t position;  // among the items of the parent
        std::uint32_t min;
        std::uint32_t max;
        bool nullable;  // one occurrence may be empty
        std::vector<std::size_t> items{};

        bool can_be_skipped() const { return nullable || min == 0; }
    };
    struct place {
        std::size_t leaf;
        counts seen;
        friend auto operator<=>(const place&, const place&) = default;
    };
    struct places {
        std::size_t attribute;  // the next attribute, or `none` once the content has started
        std::set<place> content;
        bool can_end;
        friend auto operator<=>(const places&, const places&) = default;
    };

    void add_everything(bool empty);
    std::size_t add(const particle& p, std::size_t parent, std::size_t position);
    void enter(std::size_t n, counts& seen, places& out) const;
    void start(std::size_t n, counts& seen, places& out) const;
    void leave(std::size_t n, counts seen, places& out) const;
    std::size_t state_of(places where);
    places after(const places& where, const production& p) const;

    const complex_type& type_;
    std::vector<node> nodes_;
    std::vector<counted> all_;
    places content_start_{};
    std::map<places, std::size_t> known_;
    std::vector<const places*> where_;
    std::vector<std::unique_ptr<state>> states_;
};

}  // namespace mexido::schema
