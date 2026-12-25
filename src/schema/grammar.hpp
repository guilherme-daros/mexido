#pragma once

// Turns content models into EXI grammars (EXI 1.0, section 8.5.4), as tables for generated classes.
// automaton.hpp does the same for documents of any schema.
//
// A grammar is a set of states. Each state lists its first-level productions in event code
// order. In non-strict EXI every state also reserves one more first-level code, which
// introduces the "undeclared" second-level productions.
//
// Occurrence limits are kept as counters rather than expanded into one state per occurrence:
// EXI only distinguishes "below minOccurs", "may repeat" and "exhausted".
//
// Attributes are treated as elements that precede the content. That gives the event codes of
// EXI 8.5.4.1.3.2, which places the attribute uses before the content model.
//
// Wildcards and mixed text take up event codes, in the order of EXI 8.5.4.3, but are not
// followed any further: the codec rejects them. Repeated groups are refused.

#include <bit>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "schema/xsd.hpp"

namespace mexido::schema {

// Symbols are element indices, or one of these.
inline constexpr int end_symbol = -1;
inline constexpr int text_symbol = -2;  // character data between elements

/// Bits needed for an n-bit integer that can take `count` values.
constexpr unsigned code_width(std::uint64_t count) { return static_cast<unsigned>(std::bit_width(count - 1)); }

/// EXI 7.1.5: integers with at most 4096 values are an n-bit offset from the smallest one. Null for
/// the others, which have a variable length.
std::optional<unsigned> offset_bits(const simple_type& integer);

/// Where to go after one more occurrence of an element.
struct occurs {
    std::uint32_t min;
    std::uint32_t max;
    std::size_t again;  // count < min
    std::size_t more;   // min <= count < max
    std::size_t done;   // count == max

    friend bool operator==(const occurs&, const occurs&) = default;
};

struct grammar {
    using state = std::vector<int>;

    const complex_type* type;
    std::vector<particle> elements;
    std::vector<occurs> occurrences;  // one per element
    std::vector<state> states;

    static unsigned width(const state& s) { return code_width(s.size() + 1); }
};

grammar build(const complex_type& type);

/// The event codes that start a stream, and for fragments the one that ends it.
struct roots {
    unsigned width;
    std::map<qname, std::size_t> codes;
    std::optional<std::size_t> end;
};

roots document_roots(const schema_set& schemas);
roots fragment_roots(const schema_set& schemas);

}  // namespace mexido::schema
