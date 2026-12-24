// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#include "v2g/exi/codec.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g::xmldsig {

std::expected<fragment::message, exi::failure> decode_fragment(
    std::span<const std::uint8_t> in, exi::arena& memory) {
    return exi::decode<fragment>(in, memory);
}

}  // namespace v2g::xmldsig
