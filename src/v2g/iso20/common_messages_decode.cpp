// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:CommonMessages
#include "v2g/exi/codec.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"

namespace v2g::iso20::common {

std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory) {
    return exi::decode<schema>(in, memory);
}

std::expected<fragment::message, exi::failure> decode_fragment(
    std::span<const std::uint8_t> in, exi::arena& memory) {
    return exi::decode<fragment>(in, memory);
}

}  // namespace v2g::iso20::common
