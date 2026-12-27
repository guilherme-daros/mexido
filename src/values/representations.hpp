#pragma once

// Types whose values are written like those of another type (EXI 7.4).

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "mexido/xml/codec.hpp"
#include "schema/xsd.hpp"

namespace mexido {

class representations {
public:
    representations() = default;
    /// `any_value`: also represent what is only a value of the other type.
    representations(const std::vector<type_representation>& all, schema::schema_set& schemas, bool any_value);

    bool any_value() const { return any_value_; }

    /// What to write values of the type as, or null for the type itself: another type, or the same
    /// one without its enumeration. Throws schema_error if it is something that EXI leaves to applications.
    std::optional<schema::simple_type> instead_of(const schema::simple_type& type) const;

    /// Whether EXI has a representation of this name that can be chosen.
    static bool is_known(std::string_view name);

private:
    struct entry {
        std::string name;
        std::optional<schema::simple_type> as;  // null if we do not know it
        bool is_enumeration;                    // the type that was named, not `as`
    };
    std::map<schema::qname, entry> entries_{};
    bool any_value_ = false;
};

/// Whether both have the same values, so that one can be written with the limits of the other.
bool same_values(const schema::simple_type& a, const schema::simple_type& b);

}  // namespace mexido
