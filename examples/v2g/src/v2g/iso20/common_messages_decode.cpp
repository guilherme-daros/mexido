// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:CommonMessages
#include "mexido/engine/codec.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"

namespace v2g::iso20::common {

std::expected<schema::message, mexido::failure> decode(
    std::span<const std::uint8_t> in, mexido::arena& memory) {
    return mexido::decode<schema>(in, memory);
}

std::expected<fragment::message, mexido::failure> decode_fragment(
    std::span<const std::uint8_t> in, mexido::arena& memory) {
    return mexido::decode<fragment>(in, memory);
}

}  // namespace v2g::iso20::common
