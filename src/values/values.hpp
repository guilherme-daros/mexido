#pragma once

// Values of simple types: text to bits and back (EXI 1.0, section 7).

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "mexido/engine/codec.hpp"
#include "schema/xsd.hpp"
#include "values/representations.hpp"
#include "values/strings.hpp"

namespace mexido::values {

/// The text is not a value of the type. Says why.
struct invalid_value : std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// Throws invalid_value. Other failures end up in `w`. `how`: which types are written like others.
void write(bit_writer& w, const schema::simple_type& type, std::string_view text, strings& table,
           const representations& how);

/// Throws invalid_value for a value that the type does not allow. Other failures end up in `r`.
std::string read(bit_reader& r, const schema::simple_type& type, strings& table, const representations& how);

/// Whether values of this type refer to prefixes of the document.
bool needs_prefixes(const schema::simple_type& type);

/// Equal for texts that mean the same, such as "1.0" and "01". Null if not a value of the type.
std::optional<std::string> normalized(const schema::simple_type& type, std::string_view text);

}  // namespace mexido::values
