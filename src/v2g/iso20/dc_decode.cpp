// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:DC
#include "v2g/exi/codec.hpp"
#include "v2g/iso20/dc_grammar.hpp"

namespace v2g::iso20::dc {

std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory) {
    return exi::decode<schema>(in, memory);
}

}  // namespace v2g::iso20::dc
