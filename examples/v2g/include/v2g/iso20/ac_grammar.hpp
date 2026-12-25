// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:AC
#pragma once

#include "mexido/engine/grammar.hpp"
#include "v2g/iso20/ac.hpp"
#include "v2g/iso20/common_types_grammar.hpp"

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_target_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_reactive_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_present_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_discharge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_discharge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_maximum_v2_x_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLReqControlMode::ev_minimum_v2_x_energy_request, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 24> names{{"DepartureTime", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3", "EVPresentActivePower", "EVPresentActivePower_L2", "EVPresentActivePower_L3", "EVPresentReactivePower", "EVPresentReactivePower_L2", "EVPresentReactivePower_L3", "EVMaximumDischargePower", "EVMaximumDischargePower_L2", "EVMaximumDischargePower_L3", "EVMinimumDischargePower", "EVMinimumDischargePower_L2", "EVMinimumDischargePower_L3", "EVMaximumV2XEnergyRequest", "EVMinimumV2XEnergyRequest"}};
    static constexpr std::array<mexido::occurs, 24> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}, {1, 1, 15, 15, 15}, {1, 1, 16, 16, 16}, {1, 1, 17, 17, 17}, {1, 1, 18, 18, 18}, {1, 1, 19, 19, 19}, {1, 1, 20, 20, 20}, {1, 1, 21, 21, 21}, {1, 1, 22, 22, 22}, {1, 1, 23, 23, 23}, {1, 1, 24, 24, 24}}};
    static constexpr std::array<mexido::state, 25> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 3, 6}, {2, 2, 9}, {1, 1, 11}, {2, 3, 12}, {2, 2, 15}, {1, 1, 17}, {2, 3, 18}, {2, 2, 21}, {1, 1, 23}, {2, 3, 24}, {2, 2, 27}, {1, 1, 29}, {2, 3, 30}, {2, 2, 33}, {1, 1, 35}, {3, 5, 36}, {3, 4, 41}, {2, 3, 45}, {2, 2, 48}, {1, 1, 50}}};
    static constexpr std::array<std::int16_t, 51> symbols{{0, 1, 1, 2, 3, 4, 5, 6, 7, 6, 7, 7, 8, 9, 10, 9, 10, 10, 11, 12, 13, 12, 13, 13, 14, 15, 16, 15, 16, 16, 17, 18, 19, 18, 19, 19, 20, 21, 22, 23, mexido::end_element, 21, 22, 23, mexido::end_element, 22, 23, mexido::end_element, 23, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_target_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_charge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_charge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_present_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_discharge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_maximum_discharge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_discharge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLReqControlMode::ev_minimum_discharge_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 21> names{{"EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3", "EVPresentActivePower", "EVPresentActivePower_L2", "EVPresentActivePower_L3", "EVPresentReactivePower", "EVPresentReactivePower_L2", "EVPresentReactivePower_L3", "EVMaximumDischargePower", "EVMaximumDischargePower_L2", "EVMaximumDischargePower_L3", "EVMinimumDischargePower", "EVMinimumDischargePower_L2", "EVMinimumDischargePower_L3"}};
    static constexpr std::array<mexido::occurs, 21> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}, {1, 1, 15, 15, 15}, {1, 1, 16, 16, 16}, {1, 1, 17, 17, 17}, {1, 1, 18, 18, 18}, {1, 1, 19, 19, 19}, {1, 1, 20, 20, 20}, {1, 1, 21, 21, 21}}};
    static constexpr std::array<mexido::state, 22> states{{{4, 10, 0}, {4, 9, 10}, {4, 8, 19}, {3, 7, 27}, {3, 6, 34}, {3, 5, 40}, {3, 4, 45}, {2, 3, 49}, {2, 2, 52}, {1, 1, 54}, {4, 12, 55}, {4, 11, 67}, {4, 10, 78}, {4, 9, 88}, {4, 8, 97}, {3, 7, 105}, {3, 6, 112}, {3, 5, 118}, {3, 4, 123}, {2, 3, 127}, {2, 2, 130}, {1, 1, 132}}};
    static constexpr std::array<std::int16_t, 133> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9, 2, 3, 4, 5, 6, 7, 8, 9, 3, 4, 5, 6, 7, 8, 9, 4, 5, 6, 7, 8, 9, 5, 6, 7, 8, 9, 6, 7, 8, 9, 7, 8, 9, 8, 9, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, mexido::end_element, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, mexido::end_element, 12, 13, 14, 15, 16, 17, 18, 19, 20, mexido::end_element, 13, 14, 15, 16, 17, 18, 19, 20, mexido::end_element, 14, 15, 16, 17, 18, 19, 20, mexido::end_element, 15, 16, 17, 18, 19, 20, mexido::end_element, 16, 17, 18, 19, 20, mexido::end_element, 17, 18, 19, 20, mexido::end_element, 18, 19, 20, mexido::end_element, 19, 20, mexido::end_element, 20, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::Dynamic_AC_CLReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_target_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_maximum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_minimum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_reactive_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLReqControlMode::ev_present_reactive_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 16> names{{"DepartureTime", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3", "EVPresentActivePower", "EVPresentActivePower_L2", "EVPresentActivePower_L3", "EVPresentReactivePower", "EVPresentReactivePower_L2", "EVPresentReactivePower_L3"}};
    static constexpr std::array<mexido::occurs, 16> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}, {1, 1, 15, 15, 15}, {1, 1, 16, 16, 16}}};
    static constexpr std::array<mexido::state, 17> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 3, 6}, {2, 2, 9}, {1, 1, 11}, {2, 3, 12}, {2, 2, 15}, {1, 1, 17}, {2, 3, 18}, {2, 2, 21}, {1, 1, 23}, {2, 3, 24}, {2, 2, 27}, {1, 1, 29}}};
    static constexpr std::array<std::int16_t, 30> symbols{{0, 1, 1, 2, 3, 4, 5, 6, 7, 6, 7, 7, 8, 9, 10, 9, 10, 10, 11, 12, 13, 12, 13, 13, 14, 15, mexido::end_element, 15, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::Scheduled_AC_CLReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_target_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_maximum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_minimum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_maximum_charge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_minimum_charge_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLReqControlMode::ev_present_reactive_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 15> names{{"EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3", "EVPresentActivePower", "EVPresentActivePower_L2", "EVPresentActivePower_L3", "EVPresentReactivePower", "EVPresentReactivePower_L2", "EVPresentReactivePower_L3"}};
    static constexpr std::array<mexido::occurs, 15> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}, {1, 1, 15, 15, 15}}};
    static constexpr std::array<mexido::state, 16> states{{{4, 10, 0}, {4, 9, 10}, {4, 8, 19}, {3, 7, 27}, {3, 6, 34}, {3, 5, 40}, {3, 4, 45}, {2, 3, 49}, {2, 2, 52}, {1, 1, 54}, {3, 6, 55}, {3, 5, 61}, {3, 4, 66}, {2, 3, 70}, {2, 2, 73}, {1, 1, 75}}};
    static constexpr std::array<std::int16_t, 76> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9, 2, 3, 4, 5, 6, 7, 8, 9, 3, 4, 5, 6, 7, 8, 9, 4, 5, 6, 7, 8, 9, 5, 6, 7, 8, 9, 6, 7, 8, 9, 7, 8, 9, 8, 9, 9, 10, 11, 12, 13, 14, mexido::end_element, 11, 12, 13, 14, mexido::end_element, 12, 13, 14, mexido::end_element, 13, 14, mexido::end_element, 14, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_ChargeLoopReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::display_parameters, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::meter_info_requested, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::bpt_dynamic_ac_cl_req_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::bpt_scheduled_ac_cl_req_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::dynamic_ac_cl_req_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopReq::scheduled_ac_cl_req_control_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 7> names{{"Header", "DisplayParameters", "MeterInfoRequested", "BPT_Dynamic_AC_CLReqControlMode", "BPT_Scheduled_AC_CLReqControlMode", "Dynamic_AC_CLReqControlMode", "Scheduled_AC_CLReqControlMode"}};
    static constexpr std::array<mexido::occurs, 7> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 4, 4, 4}, {1, 1, 4, 4, 4}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}, {3, 5, 4}, {1, 1, 9}}};
    static constexpr std::array<std::int16_t, 10> symbols{{0, 1, 2, 2, 3, 4, mexido::opaque_element, 5, 6, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::minimum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::target_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::ack_max_delay, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_target_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Dynamic_AC_CLResControlMode::evse_present_active_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 13> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "AckMaxDelay", "EVSETargetActivePower", "EVSETargetActivePower_L2", "EVSETargetActivePower_L3", "EVSETargetReactivePower", "EVSETargetReactivePower_L2", "EVSETargetReactivePower_L3", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3"}};
    static constexpr std::array<mexido::occurs, 13> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}}};
    static constexpr std::array<mexido::state, 14> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {4, 9, 15}, {4, 8, 24}, {3, 7, 32}, {3, 6, 39}, {3, 5, 45}, {3, 4, 50}, {2, 3, 54}, {2, 2, 57}, {1, 1, 59}}};
    static constexpr std::array<std::int16_t, 60> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, 6, 7, 8, 9, 10, 11, 12, mexido::end_element, 6, 7, 8, 9, 10, 11, 12, mexido::end_element, 7, 8, 9, 10, 11, 12, mexido::end_element, 8, 9, 10, 11, 12, mexido::end_element, 9, 10, 11, 12, mexido::end_element, 10, 11, 12, mexido::end_element, 11, 12, mexido::end_element, 12, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_target_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_Scheduled_AC_CLResControlMode::evse_present_active_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 9> names{{"EVSETargetActivePower", "EVSETargetActivePower_L2", "EVSETargetActivePower_L3", "EVSETargetReactivePower", "EVSETargetReactivePower_L2", "EVSETargetReactivePower_L3", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3"}};
    static constexpr std::array<mexido::occurs, 9> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}}};
    static constexpr std::array<mexido::state, 10> states{{{4, 10, 0}, {4, 9, 10}, {4, 8, 19}, {3, 7, 27}, {3, 6, 34}, {3, 5, 40}, {3, 4, 45}, {2, 3, 49}, {2, 2, 52}, {1, 1, 54}}};
    static constexpr std::array<std::int16_t, 55> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 1, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 3, 4, 5, 6, 7, 8, mexido::end_element, 4, 5, 6, 7, 8, mexido::end_element, 5, 6, 7, 8, mexido::end_element, 6, 7, 8, mexido::end_element, 7, 8, mexido::end_element, 8, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::Dynamic_AC_CLResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::minimum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::target_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::ack_max_delay, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_active_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_target_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Dynamic_AC_CLResControlMode::evse_present_active_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 13> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "AckMaxDelay", "EVSETargetActivePower", "EVSETargetActivePower_L2", "EVSETargetActivePower_L3", "EVSETargetReactivePower", "EVSETargetReactivePower_L2", "EVSETargetReactivePower_L3", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3"}};
    static constexpr std::array<mexido::occurs, 13> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}}};
    static constexpr std::array<mexido::state, 14> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {4, 9, 15}, {4, 8, 24}, {3, 7, 32}, {3, 6, 39}, {3, 5, 45}, {3, 4, 50}, {2, 3, 54}, {2, 2, 57}, {1, 1, 59}}};
    static constexpr std::array<std::int16_t, 60> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, 6, 7, 8, 9, 10, 11, 12, mexido::end_element, 6, 7, 8, 9, 10, 11, 12, mexido::end_element, 7, 8, 9, 10, 11, 12, mexido::end_element, 8, 9, 10, 11, 12, mexido::end_element, 9, 10, 11, 12, mexido::end_element, 10, 11, 12, mexido::end_element, 11, 12, mexido::end_element, 12, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::Scheduled_AC_CLResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_reactive_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_reactive_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_target_reactive_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::Scheduled_AC_CLResControlMode::evse_present_active_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 9> names{{"EVSETargetActivePower", "EVSETargetActivePower_L2", "EVSETargetActivePower_L3", "EVSETargetReactivePower", "EVSETargetReactivePower_L2", "EVSETargetReactivePower_L3", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3"}};
    static constexpr std::array<mexido::occurs, 9> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}}};
    static constexpr std::array<mexido::state, 10> states{{{4, 10, 0}, {4, 9, 10}, {4, 8, 19}, {3, 7, 27}, {3, 6, 34}, {3, 5, 40}, {3, 4, 45}, {2, 3, 49}, {2, 2, 52}, {1, 1, 54}}};
    static constexpr std::array<std::int16_t, 55> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 1, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 2, 3, 4, 5, 6, 7, 8, mexido::end_element, 3, 4, 5, 6, 7, 8, mexido::end_element, 4, 5, 6, 7, 8, mexido::end_element, 5, 6, 7, 8, mexido::end_element, 6, 7, 8, mexido::end_element, 7, 8, mexido::end_element, 8, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_ChargeLoopRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::evse_status, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::meter_info, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::receipt, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::evse_target_frequency, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::bpt_dynamic_ac_cl_res_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::bpt_scheduled_ac_cl_res_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::dynamic_ac_cl_res_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeLoopRes::scheduled_ac_cl_res_control_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 10> names{{"Header", "ResponseCode", "EVSEStatus", "MeterInfo", "Receipt", "EVSETargetFrequency", "BPT_Dynamic_AC_CLResControlMode", "BPT_Scheduled_AC_CLResControlMode", "Dynamic_AC_CLResControlMode", "Scheduled_AC_CLResControlMode"}};
    static constexpr std::array<mexido::occurs, 10> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 7, 7, 7}, {1, 1, 7, 7, 7}, {1, 1, 7, 7, 7}}};
    static constexpr std::array<mexido::state, 8> states{{{1, 1, 0}, {1, 1, 1}, {4, 9, 2}, {4, 8, 11}, {3, 7, 19}, {3, 6, 26}, {3, 5, 32}, {1, 1, 37}}};
    static constexpr std::array<std::int16_t, 38> symbols{{0, 1, 2, 3, 4, 5, 6, 7, mexido::opaque_element, 8, 9, 3, 4, 5, 6, 7, mexido::opaque_element, 8, 9, 4, 5, 6, 7, mexido::opaque_element, 8, 9, 5, 6, 7, mexido::opaque_element, 8, 9, 6, 7, mexido::opaque_element, 8, 9, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_CPDReqEnergyTransferMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDReqEnergyTransferMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {2, 3, 7}, {2, 2, 10}, {1, 1, 12}}};
    static constexpr std::array<std::int16_t, 13> symbols{{0, 1, 2, 3, 2, 3, 3, 4, 5, mexido::end_element, 5, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_maximum_discharge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDReqEnergyTransferMode::ev_minimum_discharge_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 12> names{{"EVMaximumChargePower", "EVMaximumChargePower_L2", "EVMaximumChargePower_L3", "EVMinimumChargePower", "EVMinimumChargePower_L2", "EVMinimumChargePower_L3", "EVMaximumDischargePower", "EVMaximumDischargePower_L2", "EVMaximumDischargePower_L3", "EVMinimumDischargePower", "EVMinimumDischargePower_L2", "EVMinimumDischargePower_L3"}};
    static constexpr std::array<mexido::occurs, 12> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}}};
    static constexpr std::array<mexido::state, 13> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {2, 3, 7}, {2, 2, 10}, {1, 1, 12}, {2, 3, 13}, {2, 2, 16}, {1, 1, 18}, {2, 3, 19}, {2, 2, 22}, {1, 1, 24}}};
    static constexpr std::array<std::int16_t, 25> symbols{{0, 1, 2, 3, 2, 3, 3, 4, 5, 6, 5, 6, 6, 7, 8, 9, 8, 9, 9, 10, 11, mexido::end_element, 11, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_ChargeParameterDiscoveryReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryReq::ac_cpd_req_energy_transfer_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryReq::bpt_ac_cpd_req_energy_transfer_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "AC_CPDReqEnergyTransferMode", "BPT_AC_CPDReqEnergyTransferMode"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_CPDResEnergyTransferMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_nominal_frequency, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::maximum_power_asymmetry, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_power_ramp_limitation, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_CPDResEnergyTransferMode::evse_present_active_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 12> names{{"EVSEMaximumChargePower", "EVSEMaximumChargePower_L2", "EVSEMaximumChargePower_L3", "EVSEMinimumChargePower", "EVSEMinimumChargePower_L2", "EVSEMinimumChargePower_L3", "EVSENominalFrequency", "MaximumPowerAsymmetry", "EVSEPowerRampLimitation", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3"}};
    static constexpr std::array<mexido::occurs, 12> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}}};
    static constexpr std::array<mexido::state, 13> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {2, 3, 7}, {2, 2, 10}, {1, 1, 12}, {3, 6, 13}, {3, 5, 19}, {3, 4, 24}, {2, 3, 28}, {2, 2, 31}, {1, 1, 33}}};
    static constexpr std::array<std::int16_t, 34> symbols{{0, 1, 2, 3, 2, 3, 3, 4, 5, 6, 5, 6, 6, 7, 8, 9, 10, 11, mexido::end_element, 8, 9, 10, 11, mexido::end_element, 9, 10, 11, mexido::end_element, 10, 11, mexido::end_element, 11, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_charge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_charge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_charge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_nominal_frequency, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::maximum_power_asymmetry, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_power_ramp_limitation, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_present_active_power, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_present_active_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_present_active_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_maximum_discharge_power_l3, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_discharge_power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_discharge_power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::BPT_AC_CPDResEnergyTransferMode::evse_minimum_discharge_power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 18> names{{"EVSEMaximumChargePower", "EVSEMaximumChargePower_L2", "EVSEMaximumChargePower_L3", "EVSEMinimumChargePower", "EVSEMinimumChargePower_L2", "EVSEMinimumChargePower_L3", "EVSENominalFrequency", "MaximumPowerAsymmetry", "EVSEPowerRampLimitation", "EVSEPresentActivePower", "EVSEPresentActivePower_L2", "EVSEPresentActivePower_L3", "EVSEMaximumDischargePower", "EVSEMaximumDischargePower_L2", "EVSEMaximumDischargePower_L3", "EVSEMinimumDischargePower", "EVSEMinimumDischargePower_L2", "EVSEMinimumDischargePower_L3"}};
    static constexpr std::array<mexido::occurs, 18> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}, {1, 1, 14, 14, 14}, {1, 1, 15, 15, 15}, {1, 1, 16, 16, 16}, {1, 1, 17, 17, 17}, {1, 1, 18, 18, 18}}};
    static constexpr std::array<mexido::state, 19> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {2, 3, 7}, {2, 2, 10}, {1, 1, 12}, {3, 6, 13}, {3, 5, 19}, {3, 4, 24}, {2, 3, 28}, {2, 2, 31}, {1, 1, 33}, {2, 3, 34}, {2, 2, 37}, {1, 1, 39}, {2, 3, 40}, {2, 2, 43}, {1, 1, 45}}};
    static constexpr std::array<std::int16_t, 46> symbols{{0, 1, 2, 3, 2, 3, 3, 4, 5, 6, 5, 6, 6, 7, 8, 9, 10, 11, 12, 8, 9, 10, 11, 12, 9, 10, 11, 12, 10, 11, 12, 11, 12, 12, 13, 14, 15, 14, 15, 15, 16, 17, mexido::end_element, 17, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::ac::AC_ChargeParameterDiscoveryRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryRes::ac_cpd_res_energy_transfer_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::ac::AC_ChargeParameterDiscoveryRes::bpt_ac_cpd_res_energy_transfer_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "ResponseCode", "AC_CPDResEnergyTransferMode", "BPT_AC_CPDResEnergyTransferMode"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};
