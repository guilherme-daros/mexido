#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace mexido {

/// Replaces references to the entities that the DTD inside of a document defines, those between
/// elements only if `also_content`. Unknown ones stay. Null if there is nothing to replace. Throws
/// document_error for what would change the document, but is not supported.
std::optional<std::string> without_entities(std::string_view xml, bool also_content);

}  // namespace mexido
