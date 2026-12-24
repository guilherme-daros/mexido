// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:DC
#pragma once

#include <expected>
#include <variant>

#include "v2g/exi/arena.hpp"
#include "v2g/exi/error.hpp"
#include "v2g/exi/types.hpp"
#include "v2g/iso20/common_types.hpp"

namespace v2g::iso20::dc {

namespace exi = ::v2g::exi;

struct DC_CableCheckReq {
    types::MessageHeader header{};
};

struct DC_CableCheckRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::Processing evse_processing{};
};

struct BPT_Dynamic_DC_CLReqControlMode {
    std::optional<std::uint32_t> departure_time{};
    types::RationalNumber ev_target_energy_request{};
    types::RationalNumber ev_maximum_energy_request{};
    types::RationalNumber ev_minimum_energy_request{};
    types::RationalNumber ev_maximum_charge_power{};
    types::RationalNumber ev_minimum_charge_power{};
    types::RationalNumber ev_maximum_charge_current{};
    types::RationalNumber ev_maximum_voltage{};
    types::RationalNumber ev_minimum_voltage{};
    types::RationalNumber ev_maximum_discharge_power{};
    types::RationalNumber ev_minimum_discharge_power{};
    types::RationalNumber ev_maximum_discharge_current{};
    std::optional<types::RationalNumber> ev_maximum_v2_x_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_v2_x_energy_request{};
};

struct BPT_Scheduled_DC_CLReqControlMode {
    std::optional<types::RationalNumber> ev_target_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_energy_request{};
    types::RationalNumber ev_target_current{};
    types::RationalNumber ev_target_voltage{};
    std::optional<types::RationalNumber> ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_current{};
    std::optional<types::RationalNumber> ev_maximum_voltage{};
    std::optional<types::RationalNumber> ev_minimum_voltage{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power{};
    std::optional<types::RationalNumber> ev_maximum_discharge_current{};
};

struct Dynamic_DC_CLReqControlMode {
    std::optional<std::uint32_t> departure_time{};
    types::RationalNumber ev_target_energy_request{};
    types::RationalNumber ev_maximum_energy_request{};
    types::RationalNumber ev_minimum_energy_request{};
    types::RationalNumber ev_maximum_charge_power{};
    types::RationalNumber ev_minimum_charge_power{};
    types::RationalNumber ev_maximum_charge_current{};
    types::RationalNumber ev_maximum_voltage{};
    types::RationalNumber ev_minimum_voltage{};
};

struct Scheduled_DC_CLReqControlMode {
    std::optional<types::RationalNumber> ev_target_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_energy_request{};
    types::RationalNumber ev_target_current{};
    types::RationalNumber ev_target_voltage{};
    std::optional<types::RationalNumber> ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_current{};
    std::optional<types::RationalNumber> ev_maximum_voltage{};
    std::optional<types::RationalNumber> ev_minimum_voltage{};
};

struct DC_ChargeLoopReq {
    types::MessageHeader header{};
    std::optional<types::DisplayParameters> display_parameters{};
    bool meter_info_requested{};
    types::RationalNumber ev_present_voltage{};
    std::optional<BPT_Dynamic_DC_CLReqControlMode> bpt_dynamic_dc_cl_req_control_mode{};
    std::optional<BPT_Scheduled_DC_CLReqControlMode> bpt_scheduled_dc_cl_req_control_mode{};
    std::optional<Dynamic_DC_CLReqControlMode> dynamic_dc_cl_req_control_mode{};
    std::optional<Scheduled_DC_CLReqControlMode> scheduled_dc_cl_req_control_mode{};
};

struct BPT_Dynamic_DC_CLResControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<std::uint16_t> ack_max_delay{};
    types::RationalNumber evse_maximum_charge_power{};
    types::RationalNumber evse_minimum_charge_power{};
    types::RationalNumber evse_maximum_charge_current{};
    types::RationalNumber evse_maximum_voltage{};
    types::RationalNumber evse_maximum_discharge_power{};
    types::RationalNumber evse_minimum_discharge_power{};
    types::RationalNumber evse_maximum_discharge_current{};
    types::RationalNumber evse_minimum_voltage{};
};

struct BPT_Scheduled_DC_CLResControlMode {
    std::optional<types::RationalNumber> evse_maximum_charge_power{};
    std::optional<types::RationalNumber> evse_minimum_charge_power{};
    std::optional<types::RationalNumber> evse_maximum_charge_current{};
    std::optional<types::RationalNumber> evse_maximum_voltage{};
    std::optional<types::RationalNumber> evse_maximum_discharge_power{};
    std::optional<types::RationalNumber> evse_minimum_discharge_power{};
    std::optional<types::RationalNumber> evse_maximum_discharge_current{};
    std::optional<types::RationalNumber> evse_minimum_voltage{};
};

struct Dynamic_DC_CLResControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<std::uint16_t> ack_max_delay{};
    types::RationalNumber evse_maximum_charge_power{};
    types::RationalNumber evse_minimum_charge_power{};
    types::RationalNumber evse_maximum_charge_current{};
    types::RationalNumber evse_maximum_voltage{};
};

struct Scheduled_DC_CLResControlMode {
    std::optional<types::RationalNumber> evse_maximum_charge_power{};
    std::optional<types::RationalNumber> evse_minimum_charge_power{};
    std::optional<types::RationalNumber> evse_maximum_charge_current{};
    std::optional<types::RationalNumber> evse_maximum_voltage{};
};

struct DC_ChargeLoopRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<types::EVSEStatus> evse_status{};
    std::optional<types::MeterInfo> meter_info{};
    std::optional<types::Receipt> receipt{};
    types::RationalNumber evse_present_current{};
    types::RationalNumber evse_present_voltage{};
    bool evse_power_limit_achieved{};
    bool evse_current_limit_achieved{};
    bool evse_voltage_limit_achieved{};
    std::optional<BPT_Dynamic_DC_CLResControlMode> bpt_dynamic_dc_cl_res_control_mode{};
    std::optional<BPT_Scheduled_DC_CLResControlMode> bpt_scheduled_dc_cl_res_control_mode{};
    std::optional<Dynamic_DC_CLResControlMode> dynamic_dc_cl_res_control_mode{};
    std::optional<Scheduled_DC_CLResControlMode> scheduled_dc_cl_res_control_mode{};
};

struct BPT_DC_CPDReqEnergyTransferMode {
    types::RationalNumber ev_maximum_charge_power{};
    types::RationalNumber ev_minimum_charge_power{};
    types::RationalNumber ev_maximum_charge_current{};
    types::RationalNumber ev_minimum_charge_current{};
    types::RationalNumber ev_maximum_voltage{};
    types::RationalNumber ev_minimum_voltage{};
    std::optional<std::uint8_t> target_soc{};
    types::RationalNumber ev_maximum_discharge_power{};
    types::RationalNumber ev_minimum_discharge_power{};
    types::RationalNumber ev_maximum_discharge_current{};
    types::RationalNumber ev_minimum_discharge_current{};
};

struct DC_CPDReqEnergyTransferMode {
    types::RationalNumber ev_maximum_charge_power{};
    types::RationalNumber ev_minimum_charge_power{};
    types::RationalNumber ev_maximum_charge_current{};
    types::RationalNumber ev_minimum_charge_current{};
    types::RationalNumber ev_maximum_voltage{};
    types::RationalNumber ev_minimum_voltage{};
    std::optional<std::uint8_t> target_soc{};
};

struct DC_ChargeParameterDiscoveryReq {
    types::MessageHeader header{};
    std::optional<BPT_DC_CPDReqEnergyTransferMode> bpt_dc_cpd_req_energy_transfer_mode{};
    std::optional<DC_CPDReqEnergyTransferMode> dc_cpd_req_energy_transfer_mode{};
};

struct BPT_DC_CPDResEnergyTransferMode {
    types::RationalNumber evse_maximum_charge_power{};
    types::RationalNumber evse_minimum_charge_power{};
    types::RationalNumber evse_maximum_charge_current{};
    types::RationalNumber evse_minimum_charge_current{};
    types::RationalNumber evse_maximum_voltage{};
    types::RationalNumber evse_minimum_voltage{};
    std::optional<types::RationalNumber> evse_power_ramp_limitation{};
    types::RationalNumber evse_maximum_discharge_power{};
    types::RationalNumber evse_minimum_discharge_power{};
    types::RationalNumber evse_maximum_discharge_current{};
    types::RationalNumber evse_minimum_discharge_current{};
};

struct DC_CPDResEnergyTransferMode {
    types::RationalNumber evse_maximum_charge_power{};
    types::RationalNumber evse_minimum_charge_power{};
    types::RationalNumber evse_maximum_charge_current{};
    types::RationalNumber evse_minimum_charge_current{};
    types::RationalNumber evse_maximum_voltage{};
    types::RationalNumber evse_minimum_voltage{};
    std::optional<types::RationalNumber> evse_power_ramp_limitation{};
};

struct DC_ChargeParameterDiscoveryRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<BPT_DC_CPDResEnergyTransferMode> bpt_dc_cpd_res_energy_transfer_mode{};
    std::optional<DC_CPDResEnergyTransferMode> dc_cpd_res_energy_transfer_mode{};
};

struct DC_PreChargeReq {
    types::MessageHeader header{};
    types::Processing ev_processing{};
    types::RationalNumber ev_present_voltage{};
    types::RationalNumber ev_target_voltage{};
};

struct DC_PreChargeRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::RationalNumber evse_present_voltage{};
};

struct DC_WeldingDetectionReq {
    types::MessageHeader header{};
    types::Processing ev_processing{};
};

struct DC_WeldingDetectionRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    types::RationalNumber evse_present_voltage{};
};

/// Complete messages.
struct schema {
    static constexpr std::string_view uri = "urn:iso:std:iso:15118:-20:DC";
    using message = std::variant<
        DC_CableCheckReq,
        DC_CableCheckRes,
        DC_ChargeLoopReq,
        DC_ChargeLoopRes,
        DC_ChargeParameterDiscoveryReq,
        DC_ChargeParameterDiscoveryRes,
        DC_PreChargeReq,
        DC_PreChargeRes,
        DC_WeldingDetectionReq,
        DC_WeldingDetectionRes>;
    static constexpr unsigned root_bits = 6;
    static constexpr std::array<std::uint16_t, 10> root_codes{{
        11, 12, 13, 14, 15, 16, 17, 18, 19, 20}};
    static constexpr std::array<std::string_view, 10> root_names{{
        "DC_CableCheckReq",
        "DC_CableCheckRes",
        "DC_ChargeLoopReq",
        "DC_ChargeLoopRes",
        "DC_ChargeParameterDiscoveryReq",
        "DC_ChargeParameterDiscoveryRes",
        "DC_PreChargeReq",
        "DC_PreChargeRes",
        "DC_WeldingDetectionReq",
        "DC_WeldingDetectionRes"}};
};

/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.
std::expected<std::size_t, exi::failure> encode(const DC_CableCheckReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_CableCheckRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_ChargeLoopReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_ChargeLoopRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_ChargeParameterDiscoveryReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_ChargeParameterDiscoveryRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_PreChargeReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_PreChargeRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_WeldingDetectionReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const DC_WeldingDetectionRes& message, std::span<std::uint8_t> out);

/// Strings, binary values and lists in the result point into `memory`.
std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory);

}  // namespace v2g::iso20::dc
