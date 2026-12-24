// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:CommonTypes
#pragma once

#include "v2g/exi/types.hpp"
#include "v2g/xmldsig.hpp"

namespace v2g::iso20::types {

namespace exi = ::v2g::exi;

struct MessageHeader {
    std::array<std::uint8_t, 8> session_id{};
    std::uint64_t time_stamp{};
    std::optional<xmldsig::Signature> signature{};
};

enum class ResponseCode : std::uint8_t {
    OK,
    OK_CertificateExpiresSoon,
    OK_NewSessionEstablished,
    OK_OldSessionJoined,
    OK_PowerToleranceConfirmed,
    WARNING_AuthorizationSelectionInvalid,
    WARNING_CertificateExpired,
    WARNING_CertificateNotYetValid,
    WARNING_CertificateRevoked,
    WARNING_CertificateValidationError,
    WARNING_ChallengeInvalid,
    WARNING_EIMAuthorizationFailure,
    WARNING_eMSPUnknown,
    WARNING_EVPowerProfileViolation,
    WARNING_GeneralPnCAuthorizationError,
    WARNING_NoCertificateAvailable,
    WARNING_NoContractMatchingPCIDFound,
    WARNING_PowerToleranceNotConfirmed,
    WARNING_ScheduleRenegotiationFailed,
    WARNING_StandbyNotAllowed,
    WARNING_WPT,
    FAILED,
    FAILED_AssociationError,
    FAILED_ContactorError,
    FAILED_EVPowerProfileInvalid,
    FAILED_EVPowerProfileViolation,
    FAILED_MeteringSignatureNotValid,
    FAILED_NoEnergyTransferServiceSelected,
    FAILED_NoServiceRenegotiationSupported,
    FAILED_PauseNotAllowed,
    FAILED_PowerDeliveryNotApplied,
    FAILED_PowerToleranceNotConfirmed,
    FAILED_ScheduleRenegotiation,
    FAILED_ScheduleSelectionInvalid,
    FAILED_SequenceError,
    FAILED_ServiceIDInvalid,
    FAILED_ServiceSelectionInvalid,
    FAILED_SignatureError,
    FAILED_UnknownSession,
    FAILED_WrongChargeParameter,
};

constexpr std::string_view to_string(ResponseCode v) {
    constexpr std::array<std::string_view, 40> names{
        "OK",
        "OK_CertificateExpiresSoon",
        "OK_NewSessionEstablished",
        "OK_OldSessionJoined",
        "OK_PowerToleranceConfirmed",
        "WARNING_AuthorizationSelectionInvalid",
        "WARNING_CertificateExpired",
        "WARNING_CertificateNotYetValid",
        "WARNING_CertificateRevoked",
        "WARNING_CertificateValidationError",
        "WARNING_ChallengeInvalid",
        "WARNING_EIMAuthorizationFailure",
        "WARNING_eMSPUnknown",
        "WARNING_EVPowerProfileViolation",
        "WARNING_GeneralPnCAuthorizationError",
        "WARNING_NoCertificateAvailable",
        "WARNING_NoContractMatchingPCIDFound",
        "WARNING_PowerToleranceNotConfirmed",
        "WARNING_ScheduleRenegotiationFailed",
        "WARNING_StandbyNotAllowed",
        "WARNING_WPT",
        "FAILED",
        "FAILED_AssociationError",
        "FAILED_ContactorError",
        "FAILED_EVPowerProfileInvalid",
        "FAILED_EVPowerProfileViolation",
        "FAILED_MeteringSignatureNotValid",
        "FAILED_NoEnergyTransferServiceSelected",
        "FAILED_NoServiceRenegotiationSupported",
        "FAILED_PauseNotAllowed",
        "FAILED_PowerDeliveryNotApplied",
        "FAILED_PowerToleranceNotConfirmed",
        "FAILED_ScheduleRenegotiation",
        "FAILED_ScheduleSelectionInvalid",
        "FAILED_SequenceError",
        "FAILED_ServiceIDInvalid",
        "FAILED_ServiceSelectionInvalid",
        "FAILED_SignatureError",
        "FAILED_UnknownSession",
        "FAILED_WrongChargeParameter",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

enum class Processing : std::uint8_t {
    Finished,
    Ongoing,
    Ongoing_WaitingForCustomerInteraction,
};

constexpr std::string_view to_string(Processing v) {
    constexpr std::array<std::string_view, 3> names{
        "Finished",
        "Ongoing",
        "Ongoing_WaitingForCustomerInteraction",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct ListOfRootCertificateIDs {
    std::span<const xmldsig::X509IssuerSerial> root_certificate_id{};
};

struct MeterInfo {
    std::string_view meter_id{};
    std::uint64_t charged_energy_reading_wh{};
    std::optional<std::uint64_t> bpt_discharged_energy_reading_wh{};
    std::optional<std::uint64_t> capacitive_energy_reading_va_rh{};
    std::optional<std::uint64_t> bpt_inductive_energy_reading_va_rh{};
    std::optional<exi::bytes> meter_signature{};
    std::optional<std::int16_t> meter_status{};
    std::optional<std::uint64_t> meter_timestamp{};
};

struct RationalNumber {
    std::int8_t exponent{};
    std::int16_t value{};
};

struct DetailedCost {
    RationalNumber amount{};
    RationalNumber cost_per_unit{};
};

struct DetailedTax {
    std::uint32_t tax_rule_id{};
    RationalNumber amount{};
};

struct Receipt {
    std::uint64_t time_anchor{};
    std::optional<DetailedCost> energy_costs{};
    std::optional<DetailedCost> occupancy_costs{};
    std::optional<DetailedCost> additional_services_costs{};
    std::optional<DetailedCost> overstay_costs{};
    std::span<const DetailedTax> tax_costs{};
};

enum class EvseNotification : std::uint8_t {
    Pause,
    ExitStandby,
    Terminate,
    ScheduleRenegotiation,
    ServiceRenegotiation,
    MeteringConfirmation,
};

constexpr std::string_view to_string(EvseNotification v) {
    constexpr std::array<std::string_view, 6> names{
        "Pause",
        "ExitStandby",
        "Terminate",
        "ScheduleRenegotiation",
        "ServiceRenegotiation",
        "MeteringConfirmation",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct EVSEStatus {
    std::uint16_t notification_max_delay{};
    EvseNotification evse_notification{};
};

struct DisplayParameters {
    std::optional<std::uint8_t> present_soc{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<std::uint8_t> maximum_soc{};
    std::optional<std::uint32_t> remaining_time_to_minimum_soc{};
    std::optional<std::uint32_t> remaining_time_to_target_soc{};
    std::optional<std::uint32_t> remaining_time_to_maximum_soc{};
    std::optional<bool> charging_complete{};
    std::optional<RationalNumber> battery_energy_capacity{};
    std::optional<bool> inlet_hot{};
};

}  // namespace v2g::iso20::types
