// Written by `mexido generate`. Do not edit.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#include "mexido/engine/codec.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g::xmldsig {

std::expected<std::size_t, mexido::failure> encode_fragment(const SignedInfo& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

}  // namespace v2g::xmldsig
