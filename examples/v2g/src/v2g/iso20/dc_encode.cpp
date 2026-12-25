// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:DC
#include "mexido/engine/codec.hpp"
#include "v2g/iso20/dc_grammar.hpp"

namespace v2g::iso20::dc {

std::expected<std::size_t, mexido::failure> encode(const DC_CableCheckReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_CableCheckRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_ChargeLoopReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_ChargeLoopRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_ChargeParameterDiscoveryReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_ChargeParameterDiscoveryRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_PreChargeReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_PreChargeRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_WeldingDetectionReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const DC_WeldingDetectionRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

}  // namespace v2g::iso20::dc
