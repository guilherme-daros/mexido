#pragma once

// What must hold for any input, however damaged. For xml_test and the fuzzer.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <pugixml.hpp>

#include "mexido/xml/codec.hpp"

inline bool tells_options(std::span<const std::uint8_t> exi) {
    if (exi.size() > 4 && exi[0] == '$') exi = exi.subspan(4);
    return !exi.empty() && (exi[0] & 0x20) != 0;
}

/// The namespace of a name with or without a prefix, and its local part.
inline std::string expanded(pugi::xml_node node, std::string_view name, bool is_attribute = false) {
    const auto colon = name.find(':');
    const std::string prefix(colon == name.npos ? "" : name.substr(0, colon));
    std::string uri;
    if (!prefix.empty() || !is_attribute) {
        const auto declaration = prefix.empty() ? "xmlns" : "xmlns:" + prefix;
        for (; node; node = node.parent()) {
            if (const auto found = node.attribute(declaration.c_str())) {
                uri = found.value();
                break;
            }
        }
    }
    return "{" + uri + "}" + std::string(name.substr(colon + 1));
}

/// The document without what means nothing: which prefix stands for a namespace, and the order of attributes.
inline void write_meaning(std::string& out, pugi::xml_node node) {
    out += "(" + std::to_string(node.type()) + (node.type() == pugi::node_element ? expanded(node, node.name()) : node.name());
    std::vector<std::string> attributes;
    for (const auto a : node.attributes()) {
        const std::string_view name = a.name();
        if (name == "xmlns" || name.starts_with("xmlns:")) continue;
        auto key = expanded(node, name, true);
        const bool is_type = key == "{http://www.w3.org/2001/XMLSchema-instance}type";
        attributes.push_back(key + "=" + (is_type ? expanded(node, a.value()) : a.value()));
    }
    std::ranges::sort(attributes);
    for (const auto& a : attributes) out += " " + a;
    out += std::string("|") + node.value();
    for (const auto child : node.children()) write_meaning(out, child);
    out += ")";
}
inline bool same_document(const std::string& a, const std::string& b) {
    if (a == b) return true;
    std::string meaning[2];
    for (int i = 0; i < 2; ++i) {
        pugi::xml_document document;
        const auto& text = i == 0 ? a : b;
        // Fragments of entities stay as they are written: both sides write them alike.
        if (!document.load_buffer(text.data(), text.size(), (pugi::parse_full & ~pugi::parse_escapes) | pugi::parse_fragment, pugi::encoding_utf8)) return false;
        write_meaning(meaning[i], document);
    }
    return meaning[0] == meaning[1];
}

/// Whatever is accepted must survive a round trip; the rest must be a document_error.
/// Returns whether it was accepted.
inline bool check_promises(mexido::xml_codec& codec, std::span<const std::uint8_t> input, bool is_xml,
                           mexido::content what) {
    std::string xml;
    std::vector<std::uint8_t> encoded;
    try {
        if (is_xml) {
            encoded = codec.encode(std::string(input.begin(), input.end()), what);
        } else {
            xml = codec.decode(input, what);
        }
    } catch (const mexido::document_error&) {
        return false;
    }
    if (is_xml) xml = codec.decode(encoded, what);  // must not throw any more
    // Options in the header can be others than those of the codec, which would write something else.
    if (!is_xml && tells_options(input)) return true;
    std::vector<std::uint8_t> exi;
    try {
        exi = codec.encode(xml, what);  // must not throw any more
    } catch (const mexido::document_error& e) {
        // Others may leave out the prefixes that a value refers to. Our encoder does not.
        if (std::string_view(e.what()).contains("need the prefixes of the document")) return false;
        throw;
    }
    const auto again = codec.decode(exi, what);
    if (codec.options().self_contained) {
        for (const auto& part : codec.self_contained_elements(exi, what)) {
            const auto one = codec.decode_element(exi, part.begin);
            const auto alone = exi.begin() + static_cast<std::ptrdiff_t>(part.begin);
            if (part.size == 0 || part.begin + part.size > exi.size() ||
                (!codec.options().in_header && !tells_options(exi) &&
                 one != codec.decode_element(std::vector<std::uint8_t>(exi.begin(), alone + static_cast<std::ptrdiff_t>(part.size)), part.begin))) {
                std::fprintf(stderr, "a self-contained element does not stand on its own\n  %s\n", one.c_str());
                std::abort();
            }
        }
    }
    if (!same_document(again, xml)) {
        std::fprintf(stderr, "broken promise\n  %s\n  %s\n", xml.c_str(), again.c_str());
        std::abort();
    }
    const auto pretty = codec.decode(codec.encode(xml, what), what, mexido::layout::pretty);
    if (!same_document(codec.decode(codec.encode(pretty, what), what), xml)) {
        std::fprintf(stderr, "indenting changed the document\n  %s\n  %s\n", xml.c_str(), pretty.c_str());
        std::abort();
    }
    return true;
}
