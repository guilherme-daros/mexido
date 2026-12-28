#pragma once

// XML text to EXI and back, with a schema that is loaded at run time. For computers: it
// allocates and throws. Devices use classes that `mexido generate` wrote. Both give the same bytes.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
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

/// A document is malformed, does not follow the schema although the options ask for that, or uses something that is not supported.
struct document_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

enum class content : std::uint8_t {
    document,
    fragment,  // any number of elements, wherever the schema declares them; signatures need this
};

enum class layout : std::uint8_t {
    compact,
    pretty,  // one element per line, indented; encodes to the same bytes
};

/// The name of an element or type. `uri` is its namespace.
struct xml_name {
    std::string uri{};
    std::string local{};

    friend bool operator==(const xml_name&, const xml_name&) = default;
};

/// Writes the values of a simple type, and of those derived from it, like those of another (EXI 7.4).
/// A derived type that XML Schema itself defines and EXI writes in its own way is not affected:
/// xs:integer is derived from xs:decimal, but needs its own entry.
struct type_representation {
    xml_name type{};
    std::string as{};  // "string", "decimal", "double", "integer", "boolean", "base64Binary", "dateTime", ...

    friend bool operator==(const type_representation&, const type_representation&) = default;
};

/// How to write EXI, which both sides must agree on (EXI 5.4). The defaults are those of EXI, except
/// that repeated strings are not numbered: that is what ISO 15118 uses.
struct exi_options {
    static constexpr std::uint32_t unlimited = 0xffffffff;

    bool strict = false;        // smaller, but cannot write everything that the schema does not declare
    bool validate = false;      // refuse what the schema does not allow. Does not change the bytes; not in the header
    bool byte_aligned = false;  // every number takes whole bytes

    // Groups similar values and applies DEFLATE, or leaves that to someone else, such as HTTP. These
    // two and byte_aligned exclude each other.
    bool compression = false;
    bool pre_compression = false;
    std::uint32_t block_size = 1'000'000;  // values that are grouped at a time; takes memory on both sides

    // What else to keep of a document. Strict EXI cannot, except for lexical_values.
    bool comments = false;
    bool processing_instructions = false;
    bool dtd = false;             // the document type declaration, and references to its entities
    bool prefixes = false;        // and namespace declarations; xs:QName needs them
    bool lexical_values = false;  // values exactly as they were, such as "+01"

    // Strings that repeat are replaced by a number. The latest strings, as many as the capacity, have one.
    std::uint32_t value_max_length = unlimited;  // of a string that gets a number, in characters
    std::uint32_t value_partition_capacity = 0;

    // Has no effect without a schema. With lexical_values, only the characters that strings can have
    // depend on it. Values that would change are refused.
    std::vector<type_representation> representations{};

    // Allows elements that can be read without what comes before them. Not together with strict,
    // compression or pre_compression.
    bool self_contained = false;

    // Only for encoding; a decoder understands them anyway.
    std::vector<xml_name> self_contained_elements{};  // which ones; needs self_contained
    bool in_header = false;                  // tell the other side about all of the above
    std::optional<std::string> schema_id{};  // and, with in_header, which schema it needs
    bool cookie = false;                     // start with "$EXI"

    friend bool operator==(const exi_options&, const exi_options&) = default;
};

/// What a codec knows without a schema.
enum class without_schema : std::uint8_t {
    nothing,    // every value is a string
    xsd_types,  // the types of XML Schema, which documents refer to with xsi:type
};

/// Where in a stream an element is that can be read on its own.
struct self_contained_element {
    xml_name name{};
    std::size_t begin = 0;  // in bytes
    std::size_t size = 0;

    friend bool operator==(const self_contained_element&, const self_contained_element&) = default;
};

/// Not safe to use from several threads at once.
class xml_codec {
public:
    /// Imported schemas are looked for next to the importing one, then by file name in `search`.
    /// Throws a schema_error, also for options that exclude each other.
    explicit xml_codec(const std::filesystem::path& schema, std::vector<std::filesystem::path> search = {},
                       exi_options options = {});
    explicit xml_codec(without_schema known, exi_options options = {});
    ~xml_codec();
    xml_codec(xml_codec&&) noexcept;
    xml_codec& operator=(xml_codec&&) noexcept;

    const exi_options& options() const;
    void set_options(exi_options options);

    /// Drops xsi:schemaLocation, white space between elements, and what the options do not keep.
    /// What does not follow the schema takes more room, or is refused with the option `validate`.
    std::vector<std::uint8_t> encode(std::string_view xml, content what = content::document);

    /// Values come out in their canonical form and prefixes are those of the schema, unless the
    /// options keep them. Options in the header, if there are any, replace those of the codec and
    /// `what`.
    std::string decode(std::span<const std::uint8_t> exi, content what = content::document,
                       layout form = layout::compact);

    /// Finds all self-contained elements, in the order of the document. Reads all of it.
    std::vector<self_contained_element> self_contained_elements(std::span<const std::uint8_t> exi,
                                                                content what = content::document);

    /// Reads just the element that begins there. Of what comes before it, only the header of the stream
    /// is read; the bytes in between may be anything. References to entities stay, but their DTD is
    /// not part of the element.
    std::string decode_element(std::span<const std::uint8_t> exi, std::size_t begin, layout form = layout::compact);

    struct state;  // internal

private:
    std::unique_ptr<state> state_;
};

}  // namespace mexido
