#pragma once

// What must hold for any input, however damaged. For xml_test and the fuzzer.

#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <string_view>

#include "mexido/xml.hpp"

/// Whatever is accepted must survive a round trip; the rest must be a document_error.
/// Returns whether it was accepted.
inline bool check_promises(mexido::xml_codec& codec, std::span<const std::uint8_t> input, bool is_xml,
                           mexido::content what) {
    std::string xml;
    try {
        if (is_xml) {
            const std::string text(input.begin(), input.end());
            xml = codec.decode(codec.encode(text, what), what);
        } else {
            xml = codec.decode(input, what);
        }
    } catch (const mexido::document_error&) {
        return false;
    }
    const auto again = codec.decode(codec.encode(xml, what), what);  // must not throw any more
    if (again != xml) {
        std::printf("broken promise\n  %s\n  %s\n", xml.c_str(), again.c_str());
        std::abort();
    }
    const auto pretty = codec.decode(codec.encode(xml, what), what, mexido::layout::pretty);
    if (codec.decode(codec.encode(pretty, what), what) != xml) {
        std::printf("indenting changed the document\n  %s\n  %s\n", xml.c_str(), pretty.c_str());
        std::abort();
    }
    return true;
}
