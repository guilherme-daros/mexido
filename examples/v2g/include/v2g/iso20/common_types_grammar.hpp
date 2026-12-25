// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:CommonTypes
#pragma once

#include "mexido/engine/grammar.hpp"
#include "v2g/iso20/common_types.hpp"
#include "v2g/xmldsig_grammar.hpp"

template <>
struct mexido::grammar<v2g::iso20::types::MessageHeader> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::MessageHeader::session_id, mexido::required, mexido::binary<mexido::text::hex, 8, 8>>,
        mexido::field<&v2g::iso20::types::MessageHeader::time_stamp, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::MessageHeader::signature, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"SessionID", "TimeStamp", "Signature"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::ListOfRootCertificateIDs> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::ListOfRootCertificateIDs::root_certificate_id, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"RootCertificateID"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 20, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::MeterInfo> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::MeterInfo::meter_id, mexido::required, mexido::string<0, 32>>,
        mexido::field<&v2g::iso20::types::MeterInfo::charged_energy_reading_wh, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::MeterInfo::bpt_discharged_energy_reading_wh, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::MeterInfo::capacitive_energy_reading_va_rh, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::MeterInfo::bpt_inductive_energy_reading_va_rh, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::MeterInfo::meter_signature, mexido::optional, mexido::binary<mexido::text::base64, 0, 64>>,
        mexido::field<&v2g::iso20::types::MeterInfo::meter_status, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::types::MeterInfo::meter_timestamp, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>>;
    static constexpr std::array<std::string_view, 8> names{{"MeterID", "ChargedEnergyReadingWh", "BPT_DischargedEnergyReadingWh", "CapacitiveEnergyReadingVARh", "BPT_InductiveEnergyReadingVARh", "MeterSignature", "MeterStatus", "MeterTimestamp"}};
    static constexpr std::array<mexido::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<mexido::state, 9> states{{{1, 1, 0}, {1, 1, 1}, {3, 7, 2}, {3, 6, 9}, {3, 5, 15}, {3, 4, 20}, {2, 3, 24}, {2, 2, 27}, {1, 1, 29}}};
    static constexpr std::array<std::int16_t, 30> symbols{{0, 1, 2, 3, 4, 5, 6, 7, mexido::end_element, 3, 4, 5, 6, 7, mexido::end_element, 4, 5, 6, 7, mexido::end_element, 5, 6, 7, mexido::end_element, 6, 7, mexido::end_element, 7, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::RationalNumber> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::RationalNumber::exponent, mexido::required, mexido::ranged<-128, 127, 8>>,
        mexido::field<&v2g::iso20::types::RationalNumber::value, mexido::required, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>>;
    static constexpr std::array<std::string_view, 2> names{{"Exponent", "Value"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::DetailedCost> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::DetailedCost::amount, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::types::DetailedCost::cost_per_unit, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Amount", "CostPerUnit"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::DetailedTax> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::DetailedTax::tax_rule_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::types::DetailedTax::amount, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"TaxRuleID", "Amount"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::Receipt> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::Receipt::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::types::Receipt::energy_costs, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::types::Receipt::occupancy_costs, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::types::Receipt::additional_services_costs, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::types::Receipt::overstay_costs, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::types::Receipt::tax_costs, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"TimeAnchor", "EnergyCosts", "OccupancyCosts", "AdditionalServicesCosts", "OverstayCosts", "TaxCosts"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 10, 6, 5, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {3, 6, 1}, {3, 5, 7}, {3, 4, 12}, {2, 3, 16}, {2, 2, 19}, {1, 1, 21}}};
    static constexpr std::array<std::int16_t, 22> symbols{{0, 1, 2, 3, 4, 5, mexido::end_element, 2, 3, 4, 5, mexido::end_element, 3, 4, 5, mexido::end_element, 4, 5, mexido::end_element, 5, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::EVSEStatus> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::EVSEStatus::notification_max_delay, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::types::EVSEStatus::evse_notification, mexido::required, mexido::enumeration<6, 3>>>;
    static constexpr std::array<std::string_view, 2> names{{"NotificationMaxDelay", "EVSENotification"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::types::DisplayParameters> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::types::DisplayParameters::present_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::minimum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::target_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::maximum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_minimum_soc, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_target_soc, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_maximum_soc, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::types::DisplayParameters::charging_complete, mexido::optional, mexido::boolean>,
        mexido::field<&v2g::iso20::types::DisplayParameters::battery_energy_capacity, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::types::DisplayParameters::inlet_hot, mexido::optional, mexido::boolean>>;
    static constexpr std::array<std::string_view, 10> names{{"PresentSOC", "MinimumSOC", "TargetSOC", "MaximumSOC", "RemainingTimeToMinimumSOC", "RemainingTimeToTargetSOC", "RemainingTimeToMaximumSOC", "ChargingComplete", "BatteryEnergyCapacity", "InletHot"}};
    static constexpr std::array<mexido::occurs, 10> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}}};
    static constexpr std::array<mexido::state, 11> states{{{4, 11, 0}, {4, 10, 11}, {4, 9, 21}, {4, 8, 30}, {3, 7, 38}, {3, 6, 45}, {3, 5, 51}, {3, 4, 56}, {2, 3, 60}, {2, 2, 63}, {1, 1, 65}}};
    static constexpr std::array<std::int16_t, 66> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, mexido::end_element, 1, 2, 3, 4, 5, 6, 7, 8, 9, mexido::end_element, 2, 3, 4, 5, 6, 7, 8, 9, mexido::end_element, 3, 4, 5, 6, 7, 8, 9, mexido::end_element, 4, 5, 6, 7, 8, 9, mexido::end_element, 5, 6, 7, 8, 9, mexido::end_element, 6, 7, 8, 9, mexido::end_element, 7, 8, 9, mexido::end_element, 8, 9, mexido::end_element, 9, mexido::end_element, mexido::end_element}};
};
