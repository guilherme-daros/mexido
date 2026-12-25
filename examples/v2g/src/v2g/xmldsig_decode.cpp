// Written by `mexido generate`. Do not edit.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#include "mexido/engine/codec.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g::xmldsig {

std::expected<fragment::message, mexido::failure> decode_fragment(
    std::span<const std::uint8_t> in, mexido::arena& memory) {
    return mexido::decode<fragment>(in, memory);
}

}  // namespace v2g::xmldsig
