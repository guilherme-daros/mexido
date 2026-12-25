// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#include "mexido/engine/codec.hpp"
#include "v2g/sap_grammar.hpp"

namespace v2g::sap {

std::expected<std::size_t, mexido::failure> encode(const SupportedAppProtocolReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const SupportedAppProtocolRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

}  // namespace v2g::sap
