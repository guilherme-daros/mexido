// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#include "v2g/exi/codec.hpp"
#include "v2g/sap_grammar.hpp"

namespace v2g::sap {

std::expected<std::size_t, exi::failure> encode(const SupportedAppProtocolReq& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

std::expected<std::size_t, exi::failure> encode(const SupportedAppProtocolRes& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

}  // namespace v2g::sap
