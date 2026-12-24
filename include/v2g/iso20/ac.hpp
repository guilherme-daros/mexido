// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:AC
#pragma once

#include <expected>
#include <variant>

#include "v2g/exi/arena.hpp"
#include "v2g/exi/error.hpp"
#include "v2g/exi/types.hpp"
#include "v2g/iso20/common_types.hpp"

namespace v2g::iso20::ac {

namespace exi = ::v2g::exi;

struct BPT_Dynamic_AC_CLReqControlMode {
    std::optional<std::uint32_t> departure_time{};
    types::RationalNumber ev_target_energy_request{};
    types::RationalNumber ev_maximum_energy_request{};
    types::RationalNumber ev_minimum_energy_request{};
    types::RationalNumber ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    types::RationalNumber ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
    types::RationalNumber ev_present_active_power{};
    std::optional<types::RationalNumber> ev_present_active_power_l2{};
    std::optional<types::RationalNumber> ev_present_active_power_l3{};
    types::RationalNumber ev_present_reactive_power{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l2{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l3{};
    types::RationalNumber ev_maximum_discharge_power{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l3{};
    types::RationalNumber ev_minimum_discharge_power{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l3{};
    std::optional<types::RationalNumber> ev_maximum_v2_x_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_v2_x_energy_request{};
};

struct BPT_Scheduled_AC_CLReqControlMode {
    std::optional<types::RationalNumber> ev_target_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    std::optional<types::RationalNumber> ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
    types::RationalNumber ev_present_active_power{};
    std::optional<types::RationalNumber> ev_present_active_power_l2{};
    std::optional<types::RationalNumber> ev_present_active_power_l3{};
    std::optional<types::RationalNumber> ev_present_reactive_power{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l2{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l3{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l3{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l3{};
};

struct Dynamic_AC_CLReqControlMode {
    std::optional<std::uint32_t> departure_time{};
    types::RationalNumber ev_target_energy_request{};
    types::RationalNumber ev_maximum_energy_request{};
    types::RationalNumber ev_minimum_energy_request{};
    types::RationalNumber ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    types::RationalNumber ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
    types::RationalNumber ev_present_active_power{};
    std::optional<types::RationalNumber> ev_present_active_power_l2{};
    std::optional<types::RationalNumber> ev_present_active_power_l3{};
    types::RationalNumber ev_present_reactive_power{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l2{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l3{};
};

struct Scheduled_AC_CLReqControlMode {
    std::optional<types::RationalNumber> ev_target_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_energy_request{};
    std::optional<types::RationalNumber> ev_minimum_energy_request{};
    std::optional<types::RationalNumber> ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    std::optional<types::RationalNumber> ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
    types::RationalNumber ev_present_active_power{};
    std::optional<types::RationalNumber> ev_present_active_power_l2{};
    std::optional<types::RationalNumber> ev_present_active_power_l3{};
    std::optional<types::RationalNumber> ev_present_reactive_power{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l2{};
    std::optional<types::RationalNumber> ev_present_reactive_power_l3{};
};

struct AC_ChargeLoopReq {
    types::MessageHeader header{};
    std::optional<types::DisplayParameters> display_parameters{};
    bool meter_info_requested{};
    std::optional<BPT_Dynamic_AC_CLReqControlMode> bpt_dynamic_ac_cl_req_control_mode{};
    std::optional<BPT_Scheduled_AC_CLReqControlMode> bpt_scheduled_ac_cl_req_control_mode{};
    std::optional<Dynamic_AC_CLReqControlMode> dynamic_ac_cl_req_control_mode{};
    std::optional<Scheduled_AC_CLReqControlMode> scheduled_ac_cl_req_control_mode{};
};

struct BPT_Dynamic_AC_CLResControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<std::uint16_t> ack_max_delay{};
    types::RationalNumber evse_target_active_power{};
    std::optional<types::RationalNumber> evse_target_active_power_l2{};
    std::optional<types::RationalNumber> evse_target_active_power_l3{};
    std::optional<types::RationalNumber> evse_target_reactive_power{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l2{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l3{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
};

struct BPT_Scheduled_AC_CLResControlMode {
    std::optional<types::RationalNumber> evse_target_active_power{};
    std::optional<types::RationalNumber> evse_target_active_power_l2{};
    std::optional<types::RationalNumber> evse_target_active_power_l3{};
    std::optional<types::RationalNumber> evse_target_reactive_power{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l2{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l3{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
};

struct Dynamic_AC_CLResControlMode {
    std::optional<std::uint32_t> departure_time{};
    std::optional<std::uint8_t> minimum_soc{};
    std::optional<std::uint8_t> target_soc{};
    std::optional<std::uint16_t> ack_max_delay{};
    types::RationalNumber evse_target_active_power{};
    std::optional<types::RationalNumber> evse_target_active_power_l2{};
    std::optional<types::RationalNumber> evse_target_active_power_l3{};
    std::optional<types::RationalNumber> evse_target_reactive_power{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l2{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l3{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
};

struct Scheduled_AC_CLResControlMode {
    std::optional<types::RationalNumber> evse_target_active_power{};
    std::optional<types::RationalNumber> evse_target_active_power_l2{};
    std::optional<types::RationalNumber> evse_target_active_power_l3{};
    std::optional<types::RationalNumber> evse_target_reactive_power{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l2{};
    std::optional<types::RationalNumber> evse_target_reactive_power_l3{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
};

struct AC_ChargeLoopRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<types::EVSEStatus> evse_status{};
    std::optional<types::MeterInfo> meter_info{};
    std::optional<types::Receipt> receipt{};
    std::optional<types::RationalNumber> evse_target_frequency{};
    std::optional<BPT_Dynamic_AC_CLResControlMode> bpt_dynamic_ac_cl_res_control_mode{};
    std::optional<BPT_Scheduled_AC_CLResControlMode> bpt_scheduled_ac_cl_res_control_mode{};
    std::optional<Dynamic_AC_CLResControlMode> dynamic_ac_cl_res_control_mode{};
    std::optional<Scheduled_AC_CLResControlMode> scheduled_ac_cl_res_control_mode{};
};

struct AC_CPDReqEnergyTransferMode {
    types::RationalNumber ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    types::RationalNumber ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
};

struct BPT_AC_CPDReqEnergyTransferMode {
    types::RationalNumber ev_maximum_charge_power{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_charge_power_l3{};
    types::RationalNumber ev_minimum_charge_power{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_charge_power_l3{};
    types::RationalNumber ev_maximum_discharge_power{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_maximum_discharge_power_l3{};
    types::RationalNumber ev_minimum_discharge_power{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l2{};
    std::optional<types::RationalNumber> ev_minimum_discharge_power_l3{};
};

struct AC_ChargeParameterDiscoveryReq {
    types::MessageHeader header{};
    std::optional<AC_CPDReqEnergyTransferMode> ac_cpd_req_energy_transfer_mode{};
    std::optional<BPT_AC_CPDReqEnergyTransferMode> bpt_ac_cpd_req_energy_transfer_mode{};
};

struct AC_CPDResEnergyTransferMode {
    types::RationalNumber evse_maximum_charge_power{};
    std::optional<types::RationalNumber> evse_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> evse_maximum_charge_power_l3{};
    types::RationalNumber evse_minimum_charge_power{};
    std::optional<types::RationalNumber> evse_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> evse_minimum_charge_power_l3{};
    types::RationalNumber evse_nominal_frequency{};
    std::optional<types::RationalNumber> maximum_power_asymmetry{};
    std::optional<types::RationalNumber> evse_power_ramp_limitation{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
};

struct BPT_AC_CPDResEnergyTransferMode {
    types::RationalNumber evse_maximum_charge_power{};
    std::optional<types::RationalNumber> evse_maximum_charge_power_l2{};
    std::optional<types::RationalNumber> evse_maximum_charge_power_l3{};
    types::RationalNumber evse_minimum_charge_power{};
    std::optional<types::RationalNumber> evse_minimum_charge_power_l2{};
    std::optional<types::RationalNumber> evse_minimum_charge_power_l3{};
    types::RationalNumber evse_nominal_frequency{};
    std::optional<types::RationalNumber> maximum_power_asymmetry{};
    std::optional<types::RationalNumber> evse_power_ramp_limitation{};
    std::optional<types::RationalNumber> evse_present_active_power{};
    std::optional<types::RationalNumber> evse_present_active_power_l2{};
    std::optional<types::RationalNumber> evse_present_active_power_l3{};
    types::RationalNumber evse_maximum_discharge_power{};
    std::optional<types::RationalNumber> evse_maximum_discharge_power_l2{};
    std::optional<types::RationalNumber> evse_maximum_discharge_power_l3{};
    types::RationalNumber evse_minimum_discharge_power{};
    std::optional<types::RationalNumber> evse_minimum_discharge_power_l2{};
    std::optional<types::RationalNumber> evse_minimum_discharge_power_l3{};
};

struct AC_ChargeParameterDiscoveryRes {
    types::MessageHeader header{};
    types::ResponseCode response_code{};
    std::optional<AC_CPDResEnergyTransferMode> ac_cpd_res_energy_transfer_mode{};
    std::optional<BPT_AC_CPDResEnergyTransferMode> bpt_ac_cpd_res_energy_transfer_mode{};
};

/// Complete messages.
struct schema {
    static constexpr std::string_view uri = "urn:iso:std:iso:15118:-20:AC";
    using message = std::variant<
        AC_ChargeLoopReq,
        AC_ChargeLoopRes,
        AC_ChargeParameterDiscoveryReq,
        AC_ChargeParameterDiscoveryRes>;
    static constexpr unsigned root_bits = 6;
    static constexpr std::array<std::uint16_t, 4> root_codes{{
        2, 3, 4, 5}};
    static constexpr std::array<std::string_view, 4> root_names{{
        "AC_ChargeLoopReq",
        "AC_ChargeLoopRes",
        "AC_ChargeParameterDiscoveryReq",
        "AC_ChargeParameterDiscoveryRes"}};
};

/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.
std::expected<std::size_t, exi::failure> encode(const AC_ChargeLoopReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const AC_ChargeLoopRes& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const AC_ChargeParameterDiscoveryReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const AC_ChargeParameterDiscoveryRes& message, std::span<std::uint8_t> out);

/// Strings, binary values and lists in the result point into `memory`.
std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory);

}  // namespace v2g::iso20::ac
