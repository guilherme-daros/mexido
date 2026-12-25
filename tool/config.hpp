#pragma once

// The file that tells `mexido generate` what to write. One directive per line:
//
//   namespace <XML namespace> <C++ namespace> <header>
//   opaque <XML namespace> <element>...   keeps the event code, but a message with one is rejected
//   schema <file>                         the next lines refer to its target namespace
//   message <element>...                  complete documents; '*' matches any characters
//   fragment <element>...                 elements encoded on their own, as signatures need
//   options <option>...                   of EXI: strict, byte-aligned, compress, pre-compress, header, schema-id=..., cookie,
//                                         and represent=<type>=<representation>
//
// Everything after '#' at the start of a word is a comment.

#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "emit.hpp"
#include "schema/xsd.hpp"

namespace mexido::generator {

struct target {
    std::string file;
    std::vector<std::string> messages{};  // names or patterns
    std::vector<std::string> fragments{};
};

struct config {
    std::vector<unit> units{};
    std::set<schema::qname> opaque{};
    std::vector<target> targets{};
    exi_options options{};
};

config read_config(const std::filesystem::path& file);

/// "name", "{namespace}name", or "xs:name" for a type of XML Schema.
xml_name read_name(std::string_view text);

/// "<type>=<representation>". Null if malformed.
std::optional<type_representation> read_representation(std::string_view text);

/// Like a shell pattern with only '*'.
bool matches(std::string_view pattern, std::string_view name);

}  // namespace mexido::generator
