// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#include "v2g/exi/codec.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g::xmldsig {

std::expected<std::size_t, exi::failure> encode_fragment(const SignedInfo& message, std::span<std::uint8_t> out) {
    return exi::encode<fragment>(message, out);
}

}  // namespace v2g::xmldsig
