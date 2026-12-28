#include "values/representations.hpp"

#include <algorithm>
#include <format>
#include <memory>

namespace mexido {

using schema::kind;
using schema::qname;
using schema::simple_type;

namespace {

/// EXI table 7-1. The types with a representation of their own, which does not depend on what they
/// are derived from. Those with false cannot be chosen for others.
constexpr std::pair<std::string_view, bool> table[]{
    {"base64Binary", true}, {"hexBinary", true}, {"boolean", true}, {"dateTime", true}, {"time", true},
    {"date", true}, {"gYearMonth", true}, {"gYear", true}, {"gMonthDay", true}, {"gDay", true}, {"gMonth", true},
    {"decimal", true}, {"float", false}, {"double", true}, {"integer", true}, {"string", true},
    {"anySimpleType", false}};

const std::pair<std::string_view, bool>* find(std::string_view name) {
    const auto* const at = std::ranges::find(table, name, &std::pair<std::string_view, bool>::first);
    return at == std::end(table) ? nullptr : at;
}

bool is_text(kind k) { return k == kind::string || k == kind::uri || k == kind::any_of; }
bool is_binary(kind k) { return k == kind::hex || k == kind::base64; }

}  // namespace

bool same_values(const simple_type& a, const simple_type& b) {
    if (is_text(a.base) || is_binary(a.base)) return is_text(a.base) ? is_text(b.base) : is_binary(b.base);
    return a.base == b.base && a.form == b.form;
}

bool representations::is_known(std::string_view name) {
    const auto* const found = find(name);
    return found != nullptr && found->second;
}

representations::representations(const std::vector<type_representation>& all, schema::schema_set& schemas, bool any_value)
    : any_value_(any_value) {
    for (const auto& [type, name] : all) {
        const qname of{type.uri, type.local};
        const auto known = [&]() -> std::shared_ptr<const simple_type> {
            try {
                return schemas.find_type(of).simple;
            } catch (const schema_error&) {  // not supported, which only matters where it is used
                return nullptr;
            }
        }();
        entry e{name, std::nullopt, known && known->is_enumeration()};
        if (is_known(name)) e.as = *schemas.find_type({std::string(schema::xs), name}).simple;
        entries_.insert_or_assign(of, std::move(e));
    }
}

std::optional<simple_type> representations::instead_of(const simple_type& type) const {
    if (entries_.empty()) return std::nullopt;
    const bool has_own = type.base == kind::list || type.base == kind::any_of;  // whatever it is derived from
    const auto closest = [&]() -> const entry* {
        const auto look_up = [&](const qname& name) -> std::optional<const entry*> {
            if (const auto found = entries_.find(name); found != entries_.end()) return &found->second;
            if (name.uri == schema::xs && find(name.local) != nullptr) return nullptr;
            return std::nullopt;
        };
        if (type.is_named) {
            if (const auto found = look_up(type.name)) return *found;
        }
        for (const auto& base : type.bases) {
            if (has_own && base == qname{std::string(schema::xs), "anySimpleType"}) return nullptr;
            if (const auto found = look_up(base)) return *found;
        }
        return nullptr;
    }();
    if (closest == nullptr || (type.is_enumeration() && !closest->is_enumeration)) return std::nullopt;
    if (!closest->as) {
        throw schema_error(std::format("values of {} are represented as '{}', which is not supported",
                                       type.name.local, closest->name));
    }
    if (!same_values(type, *closest->as)) return closest->as;
    auto out = type;
    out.values.clear();
    return out;
}

}  // namespace mexido
