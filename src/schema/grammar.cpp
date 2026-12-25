#include "schema/grammar.hpp"

#include <algorithm>
#include <ranges>
#include <set>
#include <utility>

namespace mexido::schema {
namespace {

bool is_opaque(const particle& p) {
    return p.what == particle::form::element ? !p.type : std::ranges::all_of(p.items, is_opaque);
}

struct builder {
    struct reach {
        bool nullable;
        std::set<int> first;
        std::set<int> last;
    };

    grammar out;
    std::vector<std::set<int>> follow;  // one per element

    reach visit(const particle& p) {
        if (p.what == particle::form::element) {
            if (p.max == 0) return {true, {}, {}};
            if (p.any && p.any->what == namespaces::form::listed) return listed(p);
            const int index = static_cast<int>(out.elements.size());
            out.elements.push_back(p);
            follow.emplace_back();
            return {p.min == 0, {index}, {index}};
        }
        // Repeating changes the grammar only after the first item, which cannot be passed when
        // nothing in the group can be read or written.
        if (p.max == 0) return {true, {}, {}};
        if (p.max > 1 && !is_opaque(p)) {
            throw unsupported_error(out.type->name.local + ": repeated groups are not supported in message classes");
        }
        reach all{true, {}, {}};
        if (p.what == particle::form::all) {  // in any order, and EXI does not count them
            for (const auto& item : p.items) {
                const auto r = visit(item);
                all.first.insert(r.first.begin(), r.first.end());
                all.last.insert(r.last.begin(), r.last.end());
            }
            for (const int index : all.last) {
                follow[static_cast<std::size_t>(index)].insert(all.first.begin(), all.first.end());
            }
        } else if (p.what == particle::form::choice) {
            all.nullable = p.items.empty();
            for (const auto& item : p.items) {
                const auto r = visit(item);
                all.nullable |= r.nullable;
                all.first.insert(r.first.begin(), r.first.end());
                all.last.insert(r.last.begin(), r.last.end());
            }
        } else {
            for (const auto& item : p.items) {
                const auto r = visit(item);
                for (const int index : all.last) {
                    follow[static_cast<std::size_t>(index)].insert(r.first.begin(), r.first.end());
                }
                if (all.nullable) all.first.insert(r.first.begin(), r.first.end());
                if (!r.nullable) all.last.clear();
                all.last.insert(r.last.begin(), r.last.end());
                all.nullable &= r.nullable;
            }
        }
        all.nullable |= p.min == 0;
        return all;
    }

    /// A wildcard with a list of namespaces has an event code for each.
    reach listed(const particle& p) {
        particle all{.what = particle::form::choice, .min = p.min, .max = p.max};
        for (const auto& uri : p.any->uris) all.items.push_back({.name = {uri, wildcard.local}, .why = p.why});
        return visit(all);
    }

    const particle& element(int index) const { return out.elements[static_cast<std::size_t>(index)]; }

    /// The number of the state with these symbols. Schema order equals element index order.
    std::size_t state(const std::set<int>& next, bool can_end) {
        std::set<std::pair<qname, bool>> names;
        for (const int i : next) {
            if (!names.emplace(element(i).name, element(i).attribute).second) {
                throw schema_error(out.type->name.local + ": ambiguous content model");
            }
        }
        // SE(qname) comes before SE(*), then EE, then untyped CH.
        grammar::state key(next.begin(), next.end());
        std::ranges::stable_partition(key, [&](int i) { return element(i).name.local != wildcard.local; });
        // Text belongs to the content, which starts after the last required attribute.
        const bool in_attributes =
            std::ranges::any_of(next, [&](int i) { return element(i).attribute && element(i).min > 0; });
        if (can_end) key.push_back(end_symbol);
        if (out.type->mixed && !in_attributes) key.push_back(text_symbol);
        const auto found = std::ranges::find(out.states, key);
        const auto index = static_cast<std::size_t>(found - out.states.begin());
        if (found == out.states.end()) out.states.push_back(std::move(key));
        return index;
    }
};

roots numbered(auto names, std::size_t extra) {
    roots out{};
    for (const auto& name : names) out.codes.emplace(name, out.codes.size());
    out.width = code_width(out.codes.size() + extra);
    return out;
}

}  // namespace

std::optional<unsigned> offset_bits(const simple_type& integer) {
    const wide size = integer.hi - integer.lo + 1;
    if (size > 4096) return std::nullopt;
    return code_width(static_cast<std::uint64_t>(size));
}

grammar build(const complex_type& type) {
    if (type.any_attribute) {
        throw unsupported_error(type.name.local + ": <anyAttribute> is not supported in message classes");
    }
    builder b;
    b.out.type = &type;
    particle whole;
    whole.what = particle::form::sequence;
    whole.items = type.attributes;
    whole.items.push_back(type.content);
    const auto all = b.visit(whole);

    b.state(all.first, all.nullable);
    for (int index = 0; index < static_cast<int>(b.out.elements.size()); ++index) {
        const auto [min, max] = std::pair(b.element(index).min, b.element(index).max);
        const auto& after = b.follow[static_cast<std::size_t>(index)];
        const bool can_end = all.last.contains(index);
        auto repeated = after;
        repeated.insert(index);
        const auto done = b.state(after, can_end);
        const auto more = max > 1 ? b.state(repeated, can_end) : done;
        const auto again = min > 1 ? b.state({index}, false) : done;
        b.out.occurrences.push_back({std::max(min, 1u), max, again, more, done});
    }
    return std::move(b.out);
}

/// EXI 8.5.1: one code per global element of the whole schema set, plus SE(*).
roots document_roots(const schema_set& schemas) { return numbered(schemas.globals() | std::views::keys, 1); }

/// EXI 8.5.2: one code per element name declared anywhere, plus SE(*) and ED.
roots fragment_roots(const schema_set& schemas) {
    auto out = numbered(schemas.declared() | std::views::keys, 2);
    out.end = out.codes.size() + 1;
    return out;
}

}  // namespace mexido::schema
