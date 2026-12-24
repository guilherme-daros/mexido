#pragma once

// XML text to EXI and back, with a schema that is loaded at run time. For computers: it
// allocates and throws. Devices use classes that `mexido generate` wrote. Both give the same bytes.

#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace mexido {

/// The schema is broken, or uses something that is not supported.
struct schema_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// A document does not follow the schema, is malformed, or uses something that is not supported.
struct document_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

enum class content : std::uint8_t {
    document,
    fragment,  // one element on its own, wherever the schema declares it; signatures need this
};

enum class layout : std::uint8_t {
    compact,
    pretty,  // one element per line, indented; encodes to the same bytes
};

/// Bit-packed, non-strict, without value string table: the options of ISO 15118.
/// Not safe to use from several threads at once.
class xml_codec {
public:
    /// Imported schemas are looked for next to the importing one, then by file name in `search`.
    explicit xml_codec(const std::filesystem::path& schema, std::vector<std::filesystem::path> search = {});
    ~xml_codec();
    xml_codec(xml_codec&&) noexcept;
    xml_codec& operator=(xml_codec&&) noexcept;

    /// Comments, processing instructions and xsi:schemaLocation are dropped, as is white space
    /// between elements. Schema limits are enforced.
    std::vector<std::uint8_t> encode(std::string_view xml, content what = content::document);

    /// Values come out in their canonical form; prefixes are those of the schema.
    std::string decode(std::span<const std::uint8_t> exi, content what = content::document,
                       layout form = layout::compact);

    struct state;  // internal

private:
    std::unique_ptr<state> state_;
};

}  // namespace mexido
