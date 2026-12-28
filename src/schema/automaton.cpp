#include "schema/automaton.hpp"

#include <algorithm>
#include <limits>
#include <set>
#include <utility>

#include "schema/grammar.hpp"

namespace mexido::schema {
namespace {

constexpr std::size_t none = std::numeric_limits<std::size_t>::max();
constexpr std::size_t unknown = none;
// Only schemas that nest large occurrence counts in each other get near these.
constexpr std::size_t max_places = 10'000;
constexpr std::size_t max_states = 1'000'000;

}  // namespace

const production* automaton::state::find(production::event what) const {
    const auto found = std::ranges::find(productions, what, &production::what);
    return found == productions.end() ? nullptr : &*found;
}

automaton::automaton(const complex_type& type, bool empty) : type_(type) {
    if (type.any_declared) {
        add_everything(empty);
        return;
    }
    if (empty) {
        content_start_ = {none, {}, true};
    } else {
        add(type.content, none, 0);
        counts seen;
        content_start_ = {none, {}, nodes_[0].can_be_skipped()};
        enter(0, seen, content_start_);
    }
    const bool has_attributes = !type.attributes.empty() || type.any_attribute;
    auto first = content_start_;
    if (has_attributes) first = {0, {}, empty};  // `can_end` tells the grammars apart
    state_of(std::move(first));
}

/// EXI 8.5.3. The first state goes back to itself after an attribute, the second after anything.
void automaton::add_everything(bool empty) {
    using event = production::event;
    for (const bool is_first : {true, false}) {
        auto s = std::make_unique<state>();
        const auto add_one = [&](production p) {
            s->productions.push_back(p);
            const bool is_attribute = p.what == event::attribute || p.what == event::any_attribute;
            s->next.push_back(is_attribute ? 0 : 1);
        };
        if (is_first) {
            for (const auto& a : type_.attributes) add_one({event::attribute, &a});
            add_one({event::any_attribute});
        }
        if (!empty) {
            for (const auto& e : type_.content.items) add_one({e.any ? event::any_element : event::element, &e});
        }
        add_one({event::end});
        if (!empty) add_one({event::text});
        states_.push_back(std::move(s));
    }
}

std::size_t automaton::add(const particle& p, std::size_t parent, std::size_t position) {
    const auto index = nodes_.size();
    nodes_.push_back({&p, parent, position, p.min, p.max, false});
    bool nullable = p.what != particle::form::element;
    if (p.what == particle::form::choice || p.what == particle::form::all) nullable = p.items.empty();
    // The items of an xs:all may come in any order, and EXI does not remember which it has seen.
    if (p.what == particle::form::all) {
        nullable = true;
        nodes_[index].min = 0;
        nodes_[index].max = unbounded;
    }
    std::vector<std::size_t> items;
    for (const auto& item : p.items) {
        if (item.max == 0) continue;
        const auto child = add(item, index, items.size());
        items.push_back(child);
        const bool skipped = nodes_[child].can_be_skipped();
        if (p.what == particle::form::sequence) nullable = nullable && skipped;
        if (p.what == particle::form::choice) nullable = nullable || skipped;
        if (p.what == particle::form::all) {
            const auto& name = item.what == particle::form::element ? item.name.local : item.items.front().name.local;
            all_.push_back({name, p.min == 0 ? 0 : item.min, item.max, child, nodes_.size()});
        }
    }
    nodes_[index].nullable = nullable;
    nodes_[index].items = std::move(items);
    return index;
}

/// Adds the places where a first occurrence of node n can start.
void automaton::enter(std::size_t n, counts& seen, places& out) const {
    seen.push_back(0);
    start(n, seen, out);
    seen.pop_back();
}

/// The same for one more occurrence; `seen` already includes n.
void automaton::start(std::size_t n, counts& seen, places& out) const {
    const auto& at = nodes_[n];
    if (at.of->what == particle::form::element) {
        out.content.insert({n, seen});
        if (out.content.size() > max_places) {
            throw unsupported_error(type_.name.local + ": too many nested occurrence counts");
        }
        return;
    }
    for (const auto item : at.items) {
        enter(item, seen, out);
        if (at.of->what == particle::form::sequence && !nodes_[item].can_be_skipped()) return;
    }
}

/// Adds the places that follow when an occurrence of node n is complete.
void automaton::leave(std::size_t n, counts seen, places& out) const {
    for (;;) {
        const auto& at = nodes_[n];
        auto count = seen.back() + 1;
        if (at.max == unbounded) count = std::min(count, at.min);  // more makes no difference
        if (count < at.max) {
            seen.back() = count;
            start(n, seen, out);
        }
        if (count < at.min && !at.nullable) return;
        seen.pop_back();
        if (at.parent == none) {
            out.can_end = true;
            return;
        }
        const auto& parent = nodes_[at.parent];
        if (parent.of->what == particle::form::sequence) {
            for (auto i = at.position + 1; i < parent.items.size(); ++i) {
                enter(parent.items[i], seen, out);
                if (!nodes_[parent.items[i]].can_be_skipped()) return;
            }
        }
        n = at.parent;
    }
}

automaton::places automaton::after(const places& where, const production& p) const {
    using event = production::event;
    switch (p.what) {
        case event::attribute: {
            auto out = where;
            out.attribute = p.item + 1;
            if (out.attribute == type_.attributes.size() && !type_.any_attribute) return content_start_;
            return out;
        }
        case event::any_attribute: return where;
        case event::text:
        case event::end: return where.attribute == none ? where : content_start_;
        default: break;
    }
    const auto& content = where.attribute == none ? where.content : content_start_.content;
    places out{none, {}, false};
    for (const auto& started : content) {
        if (started.leaf == p.item) leave(started.leaf, started.seen, out);
    }
    return out;
}

std::size_t automaton::state_of(places where) {
    const auto [at, added] = known_.try_emplace(std::move(where), states_.size());
    if (!added) return at->second;
    if (states_.size() == max_states) throw unsupported_error(type_.name.local + ": too many grammar states");
    const auto& here = at->first;
    using event = production::event;

    // In the order of EXI 8.5.4.3.
    auto out = std::make_unique<state>();
    auto& all = out->productions;
    bool in_content = true;
    if (here.attribute != none) {
        for (auto i = here.attribute; in_content && i < type_.attributes.size(); ++i) {
            all.push_back({event::attribute, &type_.attributes[i], nullptr, i});
            in_content = type_.attributes[i].min == 0;
        }
        if (const auto& any = type_.any_attribute) {
            if (any->what != namespaces::form::listed) all.push_back({event::any_attribute});
            for (const auto& uri : any->uris) {
                if (any->what == namespaces::form::listed) all.push_back({event::any_attribute, nullptr, &uri});
            }
        }
    }
    if (in_content) {
        const auto& content = here.attribute == none ? here : content_start_;
        std::set<std::size_t> leaves;
        for (const auto& started : content.content) leaves.insert(started.leaf);
        std::set<qname> names;
        const auto check = [&](const qname& name) {
            if (!names.insert(name).second) throw schema_error(type_.name.local + ": ambiguous content model");
        };
        for (const auto leaf : leaves) {
            const auto& p = *nodes_[leaf].of;
            if (p.any || p.text) continue;
            check(p.name);
            all.push_back({event::element, &p, nullptr, leaf});
        }
        for (const auto leaf : leaves) {
            const auto& p = *nodes_[leaf].of;
            if (!p.any || p.any->what != namespaces::form::listed) continue;
            for (const auto& uri : p.any->uris) {
                check({uri, "*"});
                all.push_back({event::any_element, &p, &uri, leaf});
            }
        }
        for (const auto leaf : leaves) {
            const auto& p = *nodes_[leaf].of;
            if (!p.any || p.any->what == namespaces::form::listed) continue;
            check({"*", "*"});
            all.push_back({event::any_element, &p, nullptr, leaf});
        }
        if (content.can_end) all.push_back({event::end});
        for (const auto leaf : leaves) {
            if (nodes_[leaf].of->text) all.push_back({event::value, nodes_[leaf].of, nullptr, leaf});
        }
        if (type_.mixed && !nodes_.empty()) all.push_back({event::text});
    }
    out->in_content = in_content;
    out->next.assign(all.size(), unknown);
    where_.push_back(&here);
    states_.push_back(std::move(out));
    return at->second;
}

std::size_t automaton::follow(std::size_t index, std::size_t code) {
    auto& s = *states_[index];
    if (s.next[code] == unknown) s.next[code] = state_of(after(*where_[index], s.productions[code]));
    return s.next[code];
}

}  // namespace mexido::schema
