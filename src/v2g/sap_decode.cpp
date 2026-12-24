// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#include "v2g/exi/codec.hpp"
#include "v2g/sap_grammar.hpp"

namespace v2g::sap {

std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory) {
    return exi::decode<schema>(in, memory);
}

}  // namespace v2g::sap
