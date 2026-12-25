// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:CommonMessages
#pragma once

#include <expected>
#include <variant>

#include "mexido/engine/arena.hpp"
#include "mexido/engine/error.hpp"
#include "mexido/engine/types.hpp"
#include "v2g/iso20/common_types.hpp"

namespace v2g::iso20::common {

enum class Authorization : std::uint8_t {
    EIM,
    PnC,
};

constexpr std::string_view to_string(Authorization v) {
    constexpr std::array<std::string_view, 2> names{
        "EIM",
        "PnC",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct EIM_AReqAuthorizationMode {
};

struct SubCertificates {
    std::span<const mexido::bytes> certificate{};
};

struct ContractCertificateChain {
    mexido::bytes certificate{};
    SubCertificates sub_certificates{};
};

struct PnC_AReqAuthorizationMode {
    std::string_view id{};
    std::array<std::uint8_t, 16> gen_challenge{};
    ContractCertificateChain contract_certificate_chain{};
};

struct AuthorizationReq {
    types::MessageHeader header{};
    Authorization selected_authorization_service{};
    std::optional<EIM_AReqAuthorizationMode> eim_a_req_authorization_mode{};
    std::optional<PnC_AReqAuthorizationMode> pn_c_a_req_authorization_mode{};
};

struct AuthorizationRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::Processing evse_processing{};
};

struct AuthorizationSetupReq {
    types::MessageHeader header{};
};

struct EIM_ASResAuthorizationMode {
};

struct SupportedProvidersList {
    std::span<const std::string_view> provider_id{};
};

struct PnC_ASResAuthorizationMode {
    std::array<std::uint8_t, 16> gen_challenge{};
    std::optional<SupportedProvidersList> supported_providers{};
};

struct AuthorizationSetupRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::span<const Authorization> authorization_services{};
    bool certificate_installation_service{};
    std::optional<EIM_ASResAuthorizationMode> eim_as_res_authorization_mode{};
    std::optional<PnC_ASResAuthorizationMode> pn_c_as_res_authorization_mode{};
};

struct SignedCertificateChain {
    std::string_view id{};
    mexido::bytes certificate{};
    std::optional<SubCertificates> sub_certificates{};
};

struct EMAIDList {
    std::span<const std::string_view> emaid{};
};

struct CertificateInstallationReq {
    types::MessageHeader header{};
    SignedCertificateChain oem_provisioning_certificate_chain{};
    types::ListOfRootCertificateIDs list_of_root_certificate_i_ds{};
    std::uint8_t maximum_contract_certificate_chains{};
    std::optional<EMAIDList> prioritized_emai_ds{};
};

struct CertificateChain {
    mexido::bytes certificate{};
    std::optional<SubCertificates> sub_certificates{};
};

enum class EcdhCurve : std::uint8_t {
    SECP521,
    X448,
};

constexpr std::string_view to_string(EcdhCurve v) {
    constexpr std::array<std::string_view, 2> names{
        "SECP521",
        "X448",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct SignedInstallationData {
    std::string_view id{};
    ContractCertificateChain contract_certificate_chain{};
    EcdhCurve ecdh_curve{};
    std::array<std::uint8_t, 133> dh_public_key{};
    std::optional<std::array<std::uint8_t, 94>> secp521_encrypted_private_key{};
    std::optional<std::array<std::uint8_t, 84>> x448_encrypted_private_key{};
    std::optional<std::array<std::uint8_t, 206>> tpm_encrypted_private_key{};
};

struct CertificateInstallationRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::Processing evse_processing{};
    CertificateChain cps_certificate_chain{};
    SignedInstallationData signed_installation_data{};
    std::uint8_t remaining_contract_certificate_chains{};
};

struct Dynamic_SMDTControlMode {
};

struct Scheduled_SMDTControlMode {
    std::uint32_t selected_schedule_tuple_id{};
};

struct SignedMeteringData {
    std::string_view id{};
    std::array<std::uint8_t, 8> session_id{};
    types::MeterInfo meter_info{};
    std::optional<types::Receipt> receipt{};
    std::optional<Dynamic_SMDTControlMode> dynamic_smdt_control_mode{};
    std::optional<Scheduled_SMDTControlMode> scheduled_smdt_control_mode{};
};

struct MeteringConfirmationReq {
    types::MessageHeader header{};
    SignedMeteringData signed_metering_data{};
};

struct MeteringConfirmationRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
};

enum class ChargeProgress : std::uint8_t {
    Start,
    Stop,
    Standby,
    ScheduleRenegotiation,
};

constexpr std::string_view to_string(ChargeProgress v) {
    constexpr std::array<std::string_view, 4> names{
        "Start",
        "Stop",
        "Standby",
        "ScheduleRenegotiation",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct Dynamic_EVPPTControlMode {
};

enum class PowerToleranceAcceptance : std::uint8_t {
    PowerToleranceNotConfirmed,
    PowerToleranceConfirmed,
};

constexpr std::string_view to_string(PowerToleranceAcceptance v) {
    constexpr std::array<std::string_view, 2> names{
        "PowerToleranceNotConfirmed",
        "PowerToleranceConfirmed",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct Scheduled_EVPPTControlMode {
    std::uint32_t selected_schedule_tuple_id{};
    std::optional<PowerToleranceAcceptance> power_tolerance_acceptance{};
};

struct PowerScheduleEntry {
    std::uint32_t duration{};
    types::RationalNumber power{};
    std::optional<types::RationalNumber> power_l2{};
    std::optional<types::RationalNumber> power_l3{};
};

struct EVPowerProfileEntryList {
    std::span<const PowerScheduleEntry> ev_power_profile_entry{};
};

struct EVPowerProfile {
    std::uint64_t time_anchor{};
    std::optional<Dynamic_EVPPTControlMode> dynamic_evppt_control_mode{};
    std::optional<Scheduled_EVPPTControlMode> scheduled_evppt_control_mode{};
    EVPowerProfileEntryList ev_power_profile_entries{};
};

enum class ChannelSelection : std::uint8_t {
    Charge,
    Discharge,
};

constexpr std::string_view to_string(ChannelSelection v) {
    constexpr std::array<std::string_view, 2> names{
        "Charge",
        "Discharge",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct PowerDeliveryReq {
    types::MessageHeader header{};
    types::Processing ev_processing{};
    ChargeProgress charge_progress{};
    std::optional<EVPowerProfile> ev_power_profile{};
    std::optional<ChannelSelection> bpt_channel_selection{};
};

struct PowerDeliveryRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<types::EVSEStatus> evse_status{};
};

struct Dynamic_SEReqControlMode {
    std::uint32_t departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    types::RationalNumber ev_target_energy_request{};
    types::RationalNumber ev_maximum_energy_request{};
    types::RationalNumber ev_minimum_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_v2_x_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_v2_x_energy_request{};
};

struct EVPowerScheduleEntry {
    std::uint32_t duration{};
    types::RationalNumber power{};
};

struct EVPowerScheduleEntryList {
    std::span<const EVPowerScheduleEntry> ev_power_schedule_entry{};
};

struct EVPowerSchedule {
    std::uint64_t time_anchor{};
    EVPowerScheduleEntryList ev_power_schedule_entries{};
};

struct EVPriceRule {
    types::RationalNumber energy_fee{};
    types::RationalNumber power_range_start{};
};

struct EVPriceRuleStack {
    std::uint32_t duration{};
    std::span<const EVPriceRule> ev_price_rule{};
};

struct EVPriceRuleStackList {
    std::span<const EVPriceRuleStack> ev_price_rule_stack{};
};

struct EVAbsolutePriceSchedule {
    std::uint64_t time_anchor{};
    std::string_view currency{};
    std::string_view price_algorithm{};
    EVPriceRuleStackList ev_price_rule_stacks{};
};

struct EVEnergyOffer {
    EVPowerSchedule ev_power_schedule{};
    EVAbsolutePriceSchedule ev_absolute_price_schedule{};
};

struct Scheduled_SEReqControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<types::RationalNumber> ev_target_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_energy_request{};
    std::optional<EVEnergyOffer> ev_energy_offer{};
};

struct ScheduleExchangeReq {
    types::MessageHeader header{};
    std::uint16_t maximum_supporting_points{};
    std::optional<Dynamic_SEReqControlMode> dynamic_se_req_control_mode{};
    std::optional<Scheduled_SEReqControlMode> scheduled_se_req_control_mode{};
};

struct TaxRule {
    std::uint32_t tax_rule_id{};
    std::optional<std::string_view> tax_rule_name{};
    types::RationalNumber tax_rate{};
    std::optional<bool> tax_included_in_price{};
    bool applies_to_energy_fee{};
    bool applies_to_parking_fee{};
    bool applies_to_overstay_fee{};
    bool applies_minimum_maximum_cost{};
};

struct TaxRuleList {
    std::span<const TaxRule> tax_rule{};
};

struct PriceRule {
    types::RationalNumber energy_fee{};
    std::optional<types::RationalNumber> parking_fee{};
    std::optional<std::uint32_t> parking_fee_period{};
    std::optional<std::uint16_t> carbon_dioxide_emission{};
    std::optional<std::uint8_t> renewable_generation_percentage{};
    types::RationalNumber power_range_start{};
};

struct PriceRuleStack {
    std::uint32_t duration{};
    std::span<const PriceRule> price_rule{};
};

struct PriceRuleStackList {
    std::span<const PriceRuleStack> price_rule_stack{};
};

struct OverstayRule {
    std::optional<std::string_view> overstay_rule_description{};
    std::uint32_t start_time{};
    types::RationalNumber overstay_fee{};
    std::uint32_t overstay_fee_period{};
};

struct OverstayRuleList {
    std::optional<std::uint32_t> overstay_time_threshold{};
    std::optional<types::RationalNumber> overstay_power_threshold{};
    std::span<const OverstayRule> overstay_rule{};
};

struct AdditionalService {
    std::string_view service_name{};
    types::RationalNumber service_fee{};
};

struct AdditionalServiceList {
    std::span<const AdditionalService> additional_service{};
};

struct AbsolutePriceSchedule {
    std::optional<std::string_view> id{};
    std::uint64_t time_anchor{};
    std::uint32_t price_schedule_id{};
    std::optional<std::string_view> price_schedule_description{};
    std::string_view currency{};
    std::string_view language{};
    std::string_view price_algorithm{};
    std::optional<types::RationalNumber> minimum_cost{};
    std::optional<types::RationalNumber> maximum_cost{};
    std::optional<TaxRuleList> tax_rules{};
    PriceRuleStackList price_rule_stacks{};
    std::optional<OverstayRuleList> overstay_rules{};
    std::optional<AdditionalServiceList> additional_selected_services{};
};

struct PriceLevelScheduleEntry {
    std::uint32_t duration{};
    std::uint8_t price_level{};
};

struct PriceLevelScheduleEntryList {
    std::span<const PriceLevelScheduleEntry> price_level_schedule_entry{};
};

struct PriceLevelSchedule {
    std::optional<std::string_view> id{};
    std::uint64_t time_anchor{};
    std::uint32_t price_schedule_id{};
    std::optional<std::string_view> price_schedule_description{};
    std::uint8_t number_of_price_levels{};
    PriceLevelScheduleEntryList price_level_schedule_entries{};
};

struct Dynamic_SEResControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<AbsolutePriceSchedule> absolute_price_schedule{};
    std::optional<PriceLevelSchedule> price_level_schedule{};
};

struct PowerScheduleEntryList {
    std::span<const PowerScheduleEntry> power_schedule_entry{};
};

struct PowerSchedule {
    std::uint64_t time_anchor{};
    std::optional<types::RationalNumber> available_energy{};
    std::optional<types::RationalNumber> power_tolerance{};
    PowerScheduleEntryList power_schedule_entries{};
};

struct ChargingSchedule {
    PowerSchedule power_schedule{};
    std::optional<AbsolutePriceSchedule> absolute_price_schedule{};
    std::optional<PriceLevelSchedule> price_level_schedule{};
};

struct ScheduleTuple {
    std::uint32_t schedule_tuple_id{};
    ChargingSchedule charging_schedule{};
    std::optional<ChargingSchedule> discharging_schedule{};
};

struct Scheduled_SEResControlMode {
    std::span<const ScheduleTuple> schedule_tuple{};
};

struct ScheduleExchangeRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::Processing evse_processing{};
    std::optional<bool> go_to_pause{};
    std::optional<Dynamic_SEResControlMode> dynamic_se_res_control_mode{};
    std::optional<Scheduled_SEResControlMode> scheduled_se_res_control_mode{};
};

struct ServiceDetailReq {
    types::MessageHeader header{};
    std::uint16_t service_id{};
};

struct Parameter {
    std::string_view name{};
    std::optional<bool> bool_value{};
    std::optional<std::int8_t> byte_value{};
    std::optional<std::int16_t> short_value{};
    std::optional<std::int32_t> int_value{};
    std::optional<types::RationalNumber> rational_number{};
    std::optional<std::string_view> finite_string{};
};

struct ParameterSet {
    std::uint16_t parameter_set_id{};
    std::span<const Parameter> parameter{};
};

struct ServiceParameterList {
    std::span<const ParameterSet> parameter_set{};
};

struct ServiceDetailRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::uint16_t service_id{};
    ServiceParameterList service_parameter_list{};
};

struct ServiceIDList {
    std::span<const std::uint16_t> service_id{};
};

struct ServiceDiscoveryReq {
    types::MessageHeader header{};
    std::optional<ServiceIDList> supported_service_i_ds{};
};

struct Service {
    std::uint16_t service_id{};
    bool free_service{};
};

struct ServiceList {
    std::span<const Service> service{};
};

struct ServiceDiscoveryRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    bool service_renegotiation_supported{};
    ServiceList energy_transfer_service_list{};
    std::optional<ServiceList> vas_list{};
};

struct SelectedService {
    std::uint16_t service_id{};
    std::uint16_t parameter_set_id{};
};

struct SelectedServiceList {
    std::span<const SelectedService> selected_service{};
};

struct ServiceSelectionReq {
    types::MessageHeader header{};
    SelectedService selected_energy_transfer_service{};
    std::optional<SelectedServiceList> selected_vas_list{};
};

struct ServiceSelectionRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
};

struct SessionSetupReq {
    types::MessageHeader header{};
    std::string_view evccid{};
};

struct SessionSetupRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::string_view evseid{};
};

enum class ChargingSession : std::uint8_t {
    Pause,
    Terminate,
    ServiceRenegotiation,
};

constexpr std::string_view to_string(ChargingSession v) {
    constexpr std::array<std::string_view, 3> names{
        "Pause",
        "Terminate",
        "ServiceRenegotiation",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct SessionStopReq {
    types::MessageHeader header{};
    ChargingSession charging_session{};
    std::optional<std::string_view> ev_termination_code{};
    std::optional<std::string_view> ev_termination_explanation{};
};

struct SessionStopRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
};

enum class EvCheckInStatus : std::uint8_t {
    CheckIn,
    Processing,
    Completed,
};

constexpr std::string_view to_string(EvCheckInStatus v) {
    constexpr std::array<std::string_view, 3> names{
        "CheckIn",
        "Processing",
        "Completed",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

enum class ParkingMethod : std::uint8_t {
    AutoParking,
    MVGuideManual,
    Manual,
};

constexpr std::string_view to_string(ParkingMethod v) {
    constexpr std::array<std::string_view, 3> names{
        "AutoParking",
        "MVGuideManual",
        "Manual",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct VehicleCheckInReq {
    types::MessageHeader header{};
    EvCheckInStatus ev_check_in_status{};
    ParkingMethod parking_method{};
    std::optional<std::int16_t> vehicle_frame{};
    std::optional<std::int16_t> device_offset{};
    std::optional<std::int16_t> vehicle_travel{};
};

struct VehicleCheckInRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<std::int16_t> parking_space{};
    std::optional<std::int16_t> device_location{};
    std::optional<std::int16_t> target_distance{};
};

enum class EvCheckOutStatus : std::uint8_t {
    CheckOut,
    Processing,
    Completed,
};

constexpr std::string_view to_string(EvCheckOutStatus v) {
    constexpr std::array<std::string_view, 3> names{
        "CheckOut",
        "Processing",
        "Completed",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct VehicleCheckOutReq {
    types::MessageHeader header{};
    EvCheckOutStatus ev_check_out_status{};
    std::uint64_t check_out_time{};
};

enum class EvseCheckOutStatus : std::uint8_t {
    Scheduled,
    Completed,
};

constexpr std::string_view to_string(EvseCheckOutStatus v) {
    constexpr std::array<std::string_view, 2> names{
        "Scheduled",
        "Completed",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct VehicleCheckOutRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    EvseCheckOutStatus evse_check_out_status{};
};

/// Complete messages.
struct schema {
    static constexpr std::string_view uri = "urn:iso:std:iso:15118:-20:CommonMessages";
    using message = std::variant<
        AuthorizationReq,
        AuthorizationRes,
        AuthorizationSetupReq,
        AuthorizationSetupRes,
        CertificateInstallationReq,
        CertificateInstallationRes,
        MeteringConfirmationReq,
        MeteringConfirmationRes,
        PowerDeliveryReq,
        PowerDeliveryRes,
        ScheduleExchangeReq,
        ScheduleExchangeRes,
        ServiceDetailReq,
        ServiceDetailRes,
        ServiceDiscoveryReq,
        ServiceDiscoveryRes,
        ServiceSelectionReq,
        ServiceSelectionRes,
        SessionSetupReq,
        SessionSetupRes,
        SessionStopReq,
        SessionStopRes,
        VehicleCheckInReq,
        VehicleCheckInRes,
        VehicleCheckOutReq,
        VehicleCheckOutRes>;
    static constexpr unsigned root_bits = 6;
    static constexpr std::array<std::uint16_t, 26> root_codes{{
        0, 1, 2, 3, 7, 8, 16, 17, 21, 22, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 49, 50, 51, 52}};
    static constexpr std::array<std::string_view, 26> root_names{{
        "AuthorizationReq",
        "AuthorizationRes",
        "AuthorizationSetupReq",
        "AuthorizationSetupRes",
        "CertificateInstallationReq",
        "CertificateInstallationRes",
        "MeteringConfirmationReq",
        "MeteringConfirmationRes",
        "PowerDeliveryReq",
        "PowerDeliveryRes",
        "ScheduleExchangeReq",
        "ScheduleExchangeRes",
        "ServiceDetailReq",
        "ServiceDetailRes",
        "ServiceDiscoveryReq",
        "ServiceDiscoveryRes",
        "ServiceSelectionReq",
        "ServiceSelectionRes",
        "SessionSetupReq",
        "SessionSetupRes",
        "SessionStopReq",
        "SessionStopRes",
        "VehicleCheckInReq",
        "VehicleCheckInRes",
        "VehicleCheckOutReq",
        "VehicleCheckOutRes"}};
};

/// Elements encoded on their own, for signatures.
struct fragment {
    static constexpr std::string_view uri = "urn:iso:std:iso:15118:-20:CommonMessages";
    using message = std::variant<
        AbsolutePriceSchedule,
        SignedCertificateChain,
        PnC_AReqAuthorizationMode,
        PriceLevelSchedule,
        SignedInstallationData,
        SignedMeteringData>;
    static constexpr unsigned root_bits = 9;
    static constexpr std::array<std::uint16_t, 6> root_codes{{
        0, 128, 151, 167, 231, 232}};
    static constexpr std::array<std::string_view, 6> root_names{{
        "AbsolutePriceSchedule",
        "OEMProvisioningCertificateChain",
        "PnC_AReqAuthorizationMode",
        "PriceLevelSchedule",
        "SignedInstallationData",
        "SignedMeteringData"}};
    static constexpr std::uint16_t end_code = 282;
};

/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.
/// A fragment is the form in which an element is hashed for a signature.
std::expected<std::size_t, mexido::failure> encode(const AuthorizationReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const AuthorizationRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const AuthorizationSetupReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const AuthorizationSetupRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const CertificateInstallationReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const CertificateInstallationRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const MeteringConfirmationReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const MeteringConfirmationRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const PowerDeliveryReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const PowerDeliveryRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ScheduleExchangeReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ScheduleExchangeRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceDetailReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceDetailRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceDiscoveryReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceDiscoveryRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceSelectionReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const ServiceSelectionRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const SessionSetupReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const SessionSetupRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const SessionStopReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const SessionStopRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const VehicleCheckInReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const VehicleCheckInRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const VehicleCheckOutReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode(const VehicleCheckOutRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const AbsolutePriceSchedule& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const SignedCertificateChain& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const PnC_AReqAuthorizationMode& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const PriceLevelSchedule& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const SignedInstallationData& message, std::span<std::uint8_t> out);
std::expected<std::size_t, mexido::failure> encode_fragment(const SignedMeteringData& message, std::span<std::uint8_t> out);

/// Strings, binary values and lists in the result point into `memory`.
std::expected<schema::message, mexido::failure> decode(
    std::span<const std::uint8_t> in, mexido::arena& memory);
std::expected<fragment::message, mexido::failure> decode_fragment(
    std::span<const std::uint8_t> in, mexido::arena& memory);

}  // namespace v2g::iso20::common
