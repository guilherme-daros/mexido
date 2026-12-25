// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:CommonMessages
#include "mexido/engine/codec.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"

namespace v2g::iso20::common {

std::expected<std::size_t, mexido::failure> encode(const AuthorizationReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const AuthorizationRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const AuthorizationSetupReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const AuthorizationSetupRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const CertificateInstallationReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const CertificateInstallationRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const MeteringConfirmationReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const MeteringConfirmationRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const PowerDeliveryReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const PowerDeliveryRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ScheduleExchangeReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ScheduleExchangeRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceDetailReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceDetailRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceDiscoveryReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceDiscoveryRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceSelectionReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const ServiceSelectionRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const SessionSetupReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const SessionSetupRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const SessionStopReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const SessionStopRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const VehicleCheckInReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const VehicleCheckInRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const VehicleCheckOutReq& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode(const VehicleCheckOutRes& message, std::span<std::uint8_t> out) {
    return mexido::encode<schema>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const AbsolutePriceSchedule& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const SignedCertificateChain& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const PnC_AReqAuthorizationMode& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const PriceLevelSchedule& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const SignedInstallationData& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

std::expected<std::size_t, mexido::failure> encode_fragment(const SignedMeteringData& message, std::span<std::uint8_t> out) {
    return mexido::encode<fragment>(message, out);
}

}  // namespace v2g::iso20::common
