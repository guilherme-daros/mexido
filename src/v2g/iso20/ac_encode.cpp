// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:AC
#include "v2g/exi/codec.hpp"
#include "v2g/iso20/ac_grammar.hpp"

namespace v2g::iso20::ac {

std::expected<std::size_t, exi::failure> encode(const AC_ChargeLoopReq& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

std::expected<std::size_t, exi::failure> encode(const AC_ChargeLoopRes& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

std::expected<std::size_t, exi::failure> encode(const AC_ChargeParameterDiscoveryReq& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

std::expected<std::size_t, exi::failure> encode(const AC_ChargeParameterDiscoveryRes& message, std::span<std::uint8_t> out) {
    return exi::encode<schema>(message, out);
}

}  // namespace v2g::iso20::ac
