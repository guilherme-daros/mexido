// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:AC
#include "mexido/engine/codec.hpp"
#include "v2g/iso20/ac_grammar.hpp"

namespace v2g::iso20::ac {

std::expected<schema::message, mexido::failure> decode(
    std::span<const std::uint8_t> in, mexido::arena& memory) {
    return mexido::decode<schema>(in, memory);
}

}  // namespace v2g::iso20::ac
