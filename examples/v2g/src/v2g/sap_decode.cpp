// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#include "mexido/engine/codec.hpp"
#include "v2g/sap_grammar.hpp"

namespace v2g::sap {

std::expected<schema::message, mexido::failure> decode(
    std::span<const std::uint8_t> in, mexido::arena& memory) {
    return mexido::decode<schema>(in, memory);
}

}  // namespace v2g::sap
