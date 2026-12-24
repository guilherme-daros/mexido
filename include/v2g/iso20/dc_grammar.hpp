// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:DC
#pragma once

#include "v2g/exi/grammar.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/iso20/common_types_grammar.hpp"

namespace v2g {

template <>
struct exi::grammar<v2g::iso20::dc::DC_CableCheckReq> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_CableCheckReq::header, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"Header"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<exi::state, 2> states{{{1, 1, 0}, {1, 1, 1}}};
    static constexpr std::array<std::int16_t, 2> symbols{{0, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_CableCheckRes> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_CableCheckRes::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CableCheckRes::response_code, exi::required, exi::enumeration<40, 6>>,
        exi::field<&v2g::iso20::dc::DC_CableCheckRes::evse_processing, exi::required, exi::enumeration<3, 2>>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEProcessing"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::departure_time, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_target_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_minimum_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_minimum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_minimum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_discharge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_maximum_v2_x_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLReqControlMode::ev_minimum_v2_x_energy_request, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 14> names{{"DepartureTime", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage", "EVMaximumDischargePower", "EVMinimumDischargePower", "EVMaximumDischargeCurrent", "EVMaximumV2XEnergyRequest", "EVMinimumV2XEnergyRequest"}};
    static constexpr std::array<exi::occurs, 14> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}}};
    static constexpr std::array<exi::state, 15> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}, {1, 1, 9}, {1, 1, 10}, {1, 1, 11}, {1, 1, 12}, {2, 3, 13}, {2, 2, 16}, {1, 1, 18}}};
    static constexpr std::array<std::int16_t, 19> symbols{{0, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, exi::end_element, 13, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_target_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_minimum_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_target_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_target_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_minimum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_charge_current, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_voltage, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_minimum_voltage, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_discharge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_minimum_discharge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLReqControlMode::ev_maximum_discharge_current, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 13> names{{"EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVTargetCurrent", "EVTargetVoltage", "EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage", "EVMaximumDischargePower", "EVMinimumDischargePower", "EVMaximumDischargeCurrent"}};
    static constexpr std::array<exi::occurs, 13> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}}};
    static constexpr std::array<exi::state, 14> states{{{3, 4, 0}, {2, 3, 4}, {2, 2, 7}, {1, 1, 9}, {1, 1, 10}, {4, 9, 11}, {4, 8, 20}, {3, 7, 28}, {3, 6, 35}, {3, 5, 41}, {3, 4, 46}, {2, 3, 50}, {2, 2, 53}, {1, 1, 55}}};
    static constexpr std::array<std::int16_t, 56> symbols{{0, 1, 2, 3, 1, 2, 3, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, exi::end_element, 6, 7, 8, 9, 10, 11, 12, exi::end_element, 7, 8, 9, 10, 11, 12, exi::end_element, 8, 9, 10, 11, 12, exi::end_element, 9, 10, 11, 12, exi::end_element, 10, 11, 12, exi::end_element, 11, 12, exi::end_element, 12, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::Dynamic_DC_CLReqControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::departure_time, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_target_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_maximum_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_minimum_energy_request, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLReqControlMode::ev_minimum_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 9> names{{"DepartureTime", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage"}};
    static constexpr std::array<exi::occurs, 9> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}}};
    static constexpr std::array<exi::state, 10> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}, {1, 1, 9}, {1, 1, 10}}};
    static constexpr std::array<std::int16_t, 11> symbols{{0, 1, 1, 2, 3, 4, 5, 6, 7, 8, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::Scheduled_DC_CLReqControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_target_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_maximum_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_minimum_energy_request, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_target_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_target_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_maximum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_minimum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_maximum_charge_current, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_maximum_voltage, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLReqControlMode::ev_minimum_voltage, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 10> names{{"EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVTargetCurrent", "EVTargetVoltage", "EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage"}};
    static constexpr std::array<exi::occurs, 10> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}}};
    static constexpr std::array<exi::state, 11> states{{{3, 4, 0}, {2, 3, 4}, {2, 2, 7}, {1, 1, 9}, {1, 1, 10}, {3, 6, 11}, {3, 5, 17}, {3, 4, 22}, {2, 3, 26}, {2, 2, 29}, {1, 1, 31}}};
    static constexpr std::array<std::int16_t, 32> symbols{{0, 1, 2, 3, 1, 2, 3, 2, 3, 3, 4, 5, 6, 7, 8, 9, exi::end_element, 6, 7, 8, 9, exi::end_element, 7, 8, 9, exi::end_element, 8, 9, exi::end_element, 9, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_ChargeLoopReq> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::display_parameters, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::meter_info_requested, exi::required, exi::boolean>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::ev_present_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::bpt_dynamic_dc_cl_req_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::bpt_scheduled_dc_cl_req_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::dynamic_dc_cl_req_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopReq::scheduled_dc_cl_req_control_mode, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 8> names{{"Header", "DisplayParameters", "MeterInfoRequested", "EVPresentVoltage", "BPT_Dynamic_DC_CLReqControlMode", "BPT_Scheduled_DC_CLReqControlMode", "Dynamic_DC_CLReqControlMode", "Scheduled_DC_CLReqControlMode"}};
    static constexpr std::array<exi::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<exi::state, 6> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}, {1, 1, 4}, {3, 5, 5}, {1, 1, 10}}};
    static constexpr std::array<std::int16_t, 11> symbols{{0, 1, 2, 2, 3, 4, 5, exi::opaque_element, 6, 7, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::departure_time, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::minimum_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::target_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::ack_max_delay, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_maximum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_minimum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_maximum_discharge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Dynamic_DC_CLResControlMode::evse_minimum_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 12> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "AckMaxDelay", "EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMaximumVoltage", "EVSEMaximumDischargePower", "EVSEMinimumDischargePower", "EVSEMaximumDischargeCurrent", "EVSEMinimumVoltage"}};
    static constexpr std::array<exi::occurs, 12> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}}};
    static constexpr std::array<exi::state, 13> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {1, 1, 15}, {1, 1, 16}, {1, 1, 17}, {1, 1, 18}, {1, 1, 19}, {1, 1, 20}, {1, 1, 21}, {1, 1, 22}}};
    static constexpr std::array<std::int16_t, 23> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, 6, 7, 8, 9, 10, 11, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_maximum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_minimum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_maximum_charge_current, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_maximum_voltage, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_maximum_discharge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_minimum_discharge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_maximum_discharge_current, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_Scheduled_DC_CLResControlMode::evse_minimum_voltage, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 8> names{{"EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMaximumVoltage", "EVSEMaximumDischargePower", "EVSEMinimumDischargePower", "EVSEMaximumDischargeCurrent", "EVSEMinimumVoltage"}};
    static constexpr std::array<exi::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<exi::state, 9> states{{{4, 9, 0}, {4, 8, 9}, {3, 7, 17}, {3, 6, 24}, {3, 5, 30}, {3, 4, 35}, {2, 3, 39}, {2, 2, 42}, {1, 1, 44}}};
    static constexpr std::array<std::int16_t, 45> symbols{{0, 1, 2, 3, 4, 5, 6, 7, exi::end_element, 1, 2, 3, 4, 5, 6, 7, exi::end_element, 2, 3, 4, 5, 6, 7, exi::end_element, 3, 4, 5, 6, 7, exi::end_element, 4, 5, 6, 7, exi::end_element, 5, 6, 7, exi::end_element, 6, 7, exi::end_element, 7, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::Dynamic_DC_CLResControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::departure_time, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::minimum_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::target_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::ack_max_delay, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::evse_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::evse_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::evse_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::Dynamic_DC_CLResControlMode::evse_maximum_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 8> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "AckMaxDelay", "EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMaximumVoltage"}};
    static constexpr std::array<exi::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<exi::state, 9> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {1, 1, 15}, {1, 1, 16}, {1, 1, 17}, {1, 1, 18}}};
    static constexpr std::array<std::int16_t, 19> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, 6, 7, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::Scheduled_DC_CLResControlMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLResControlMode::evse_maximum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLResControlMode::evse_minimum_charge_power, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLResControlMode::evse_maximum_charge_current, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::Scheduled_DC_CLResControlMode::evse_maximum_voltage, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMaximumVoltage"}};
    static constexpr std::array<exi::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<exi::state, 5> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}}};
    static constexpr std::array<std::int16_t, 15> symbols{{0, 1, 2, 3, exi::end_element, 1, 2, 3, exi::end_element, 2, 3, exi::end_element, 3, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_ChargeLoopRes> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::response_code, exi::required, exi::enumeration<40, 6>>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_status, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::meter_info, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::receipt, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_present_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_present_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_power_limit_achieved, exi::required, exi::boolean>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_current_limit_achieved, exi::required, exi::boolean>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::evse_voltage_limit_achieved, exi::required, exi::boolean>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::bpt_dynamic_dc_cl_res_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::bpt_scheduled_dc_cl_res_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::dynamic_dc_cl_res_control_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeLoopRes::scheduled_dc_cl_res_control_mode, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 14> names{{"Header", "ResponseCode", "EVSEStatus", "MeterInfo", "Receipt", "EVSEPresentCurrent", "EVSEPresentVoltage", "EVSEPowerLimitAchieved", "EVSECurrentLimitAchieved", "EVSEVoltageLimitAchieved", "BPT_Dynamic_DC_CLResControlMode", "BPT_Scheduled_DC_CLResControlMode", "Dynamic_DC_CLResControlMode", "Scheduled_DC_CLResControlMode"}};
    static constexpr std::array<exi::occurs, 14> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 11, 11, 11}, {1, 1, 11, 11, 11}, {1, 1, 11, 11, 11}}};
    static constexpr std::array<exi::state, 12> states{{{1, 1, 0}, {1, 1, 1}, {3, 4, 2}, {2, 3, 6}, {2, 2, 9}, {1, 1, 11}, {1, 1, 12}, {1, 1, 13}, {1, 1, 14}, {1, 1, 15}, {3, 5, 16}, {1, 1, 21}}};
    static constexpr std::array<std::int16_t, 22> symbols{{0, 1, 2, 3, 4, 5, 3, 4, 5, 4, 5, 5, 6, 7, 8, 9, 10, 11, exi::opaque_element, 12, 13, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_minimum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_minimum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::target_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_maximum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_minimum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_maximum_discharge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDReqEnergyTransferMode::ev_minimum_discharge_current, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 11> names{{"EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMinimumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage", "TargetSOC", "EVMaximumDischargePower", "EVMinimumDischargePower", "EVMaximumDischargeCurrent", "EVMinimumDischargeCurrent"}};
    static constexpr std::array<exi::occurs, 11> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}}};
    static constexpr std::array<exi::state, 12> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}, {1, 1, 8}, {1, 1, 9}, {1, 1, 10}, {1, 1, 11}, {1, 1, 12}}};
    static constexpr std::array<std::int16_t, 13> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 7, 8, 9, 10, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_CPDReqEnergyTransferMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_minimum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::ev_minimum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDReqEnergyTransferMode::target_soc, exi::optional, exi::ranged<0, 100, 7>>>;
    static constexpr std::array<std::string_view, 7> names{{"EVMaximumChargePower", "EVMinimumChargePower", "EVMaximumChargeCurrent", "EVMinimumChargeCurrent", "EVMaximumVoltage", "EVMinimumVoltage", "TargetSOC"}};
    static constexpr std::array<exi::occurs, 7> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}}};
    static constexpr std::array<exi::state, 8> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 4, 5, 6, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_ChargeParameterDiscoveryReq> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryReq::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryReq::bpt_dc_cpd_req_energy_transfer_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryReq::dc_cpd_req_energy_transfer_mode, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "BPT_DC_CPDReqEnergyTransferMode", "DC_CPDReqEnergyTransferMode"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_minimum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_minimum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_power_ramp_limitation, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_maximum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_minimum_discharge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_maximum_discharge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::BPT_DC_CPDResEnergyTransferMode::evse_minimum_discharge_current, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 11> names{{"EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMinimumChargeCurrent", "EVSEMaximumVoltage", "EVSEMinimumVoltage", "EVSEPowerRampLimitation", "EVSEMaximumDischargePower", "EVSEMinimumDischargePower", "EVSEMaximumDischargeCurrent", "EVSEMinimumDischargeCurrent"}};
    static constexpr std::array<exi::occurs, 11> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}}};
    static constexpr std::array<exi::state, 12> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}, {1, 1, 8}, {1, 1, 9}, {1, 1, 10}, {1, 1, 11}, {1, 1, 12}}};
    static constexpr std::array<std::int16_t, 13> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 7, 8, 9, 10, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_CPDResEnergyTransferMode> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_maximum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_minimum_charge_power, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_maximum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_minimum_charge_current, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_maximum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_minimum_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_CPDResEnergyTransferMode::evse_power_ramp_limitation, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 7> names{{"EVSEMaximumChargePower", "EVSEMinimumChargePower", "EVSEMaximumChargeCurrent", "EVSEMinimumChargeCurrent", "EVSEMaximumVoltage", "EVSEMinimumVoltage", "EVSEPowerRampLimitation"}};
    static constexpr std::array<exi::occurs, 7> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}}};
    static constexpr std::array<exi::state, 8> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 4, 5, 6, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_ChargeParameterDiscoveryRes> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryRes::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryRes::response_code, exi::required, exi::enumeration<40, 6>>,
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryRes::bpt_dc_cpd_res_energy_transfer_mode, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_ChargeParameterDiscoveryRes::dc_cpd_res_energy_transfer_mode, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "ResponseCode", "BPT_DC_CPDResEnergyTransferMode", "DC_CPDResEnergyTransferMode"}};
    static constexpr std::array<exi::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_PreChargeReq> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_PreChargeReq::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_PreChargeReq::ev_processing, exi::required, exi::enumeration<3, 2>>,
        exi::field<&v2g::iso20::dc::DC_PreChargeReq::ev_present_voltage, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_PreChargeReq::ev_target_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "EVProcessing", "EVPresentVoltage", "EVTargetVoltage"}};
    static constexpr std::array<exi::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<exi::state, 5> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_PreChargeRes> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_PreChargeRes::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_PreChargeRes::response_code, exi::required, exi::enumeration<40, 6>>,
        exi::field<&v2g::iso20::dc::DC_PreChargeRes::evse_present_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEPresentVoltage"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_WeldingDetectionReq> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_WeldingDetectionReq::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_WeldingDetectionReq::ev_processing, exi::required, exi::enumeration<3, 2>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "EVProcessing"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::dc::DC_WeldingDetectionRes> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::dc::DC_WeldingDetectionRes::header, exi::required, exi::structure>,
        exi::field<&v2g::iso20::dc::DC_WeldingDetectionRes::response_code, exi::required, exi::enumeration<40, 6>>,
        exi::field<&v2g::iso20::dc::DC_WeldingDetectionRes::evse_present_voltage, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEPresentVoltage"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, exi::end_element}};
};

}  // namespace v2g
