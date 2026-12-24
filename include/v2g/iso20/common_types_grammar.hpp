// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:std:iso:15118:-20:CommonTypes
#pragma once

#include "v2g/exi/grammar.hpp"
#include "v2g/iso20/common_types.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g {

template <>
struct exi::grammar<v2g::iso20::types::MessageHeader> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::MessageHeader::session_id, exi::required, exi::binary<exi::text::hex, 8, 8>>,
        exi::field<&v2g::iso20::types::MessageHeader::time_stamp, exi::required, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::MessageHeader::signature, exi::optional, exi::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"SessionID", "TimeStamp", "Signature"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::ListOfRootCertificateIDs> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::ListOfRootCertificateIDs::root_certificate_id, exi::list, exi::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"RootCertificateID"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 20, 1, 2, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, exi::end_element, 0, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::MeterInfo> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::MeterInfo::meter_id, exi::required, exi::string<0, 32>>,
        exi::field<&v2g::iso20::types::MeterInfo::charged_energy_reading_wh, exi::required, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::MeterInfo::bpt_discharged_energy_reading_wh, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::MeterInfo::capacitive_energy_reading_va_rh, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::MeterInfo::bpt_inductive_energy_reading_va_rh, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::MeterInfo::meter_signature, exi::optional, exi::binary<exi::text::base64, 0, 64>>,
        exi::field<&v2g::iso20::types::MeterInfo::meter_status, exi::optional, exi::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        exi::field<&v2g::iso20::types::MeterInfo::meter_timestamp, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>>;
    static constexpr std::array<std::string_view, 8> names{{"MeterID", "ChargedEnergyReadingWh", "BPT_DischargedEnergyReadingWh", "CapacitiveEnergyReadingVARh", "BPT_InductiveEnergyReadingVARh", "MeterSignature", "MeterStatus", "MeterTimestamp"}};
    static constexpr std::array<exi::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<exi::state, 9> states{{{1, 1, 0}, {1, 1, 1}, {3, 7, 2}, {3, 6, 9}, {3, 5, 15}, {3, 4, 20}, {2, 3, 24}, {2, 2, 27}, {1, 1, 29}}};
    static constexpr std::array<std::int16_t, 30> symbols{{0, 1, 2, 3, 4, 5, 6, 7, exi::end_element, 3, 4, 5, 6, 7, exi::end_element, 4, 5, 6, 7, exi::end_element, 5, 6, 7, exi::end_element, 6, 7, exi::end_element, 7, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::RationalNumber> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::RationalNumber::exponent, exi::required, exi::ranged<-128, 127, 8>>,
        exi::field<&v2g::iso20::types::RationalNumber::value, exi::required, exi::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>>;
    static constexpr std::array<std::string_view, 2> names{{"Exponent", "Value"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::DetailedCost> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::DetailedCost::amount, exi::required, exi::structure>,
        exi::field<&v2g::iso20::types::DetailedCost::cost_per_unit, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Amount", "CostPerUnit"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::DetailedTax> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::DetailedTax::tax_rule_id, exi::required, exi::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::types::DetailedTax::amount, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"TaxRuleID", "Amount"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::Receipt> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::Receipt::time_anchor, exi::required, exi::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        exi::field<&v2g::iso20::types::Receipt::energy_costs, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::types::Receipt::occupancy_costs, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::types::Receipt::additional_services_costs, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::types::Receipt::overstay_costs, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::types::Receipt::tax_costs, exi::list, exi::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"TimeAnchor", "EnergyCosts", "OccupancyCosts", "AdditionalServicesCosts", "OverstayCosts", "TaxCosts"}};
    static constexpr std::array<exi::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 10, 6, 5, 6}}};
    static constexpr std::array<exi::state, 7> states{{{1, 1, 0}, {3, 6, 1}, {3, 5, 7}, {3, 4, 12}, {2, 3, 16}, {2, 2, 19}, {1, 1, 21}}};
    static constexpr std::array<std::int16_t, 22> symbols{{0, 1, 2, 3, 4, 5, exi::end_element, 2, 3, 4, 5, exi::end_element, 3, 4, 5, exi::end_element, 4, 5, exi::end_element, 5, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::EVSEStatus> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::EVSEStatus::notification_max_delay, exi::required, exi::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        exi::field<&v2g::iso20::types::EVSEStatus::evse_notification, exi::required, exi::enumeration<6, 3>>>;
    static constexpr std::array<std::string_view, 2> names{{"NotificationMaxDelay", "EVSENotification"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::iso20::types::DisplayParameters> {
    using fields = exi::field_list<
        exi::field<&v2g::iso20::types::DisplayParameters::present_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::types::DisplayParameters::minimum_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::types::DisplayParameters::target_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::types::DisplayParameters::maximum_soc, exi::optional, exi::ranged<0, 100, 7>>,
        exi::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_minimum_soc, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_target_soc, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::types::DisplayParameters::remaining_time_to_maximum_soc, exi::optional, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::iso20::types::DisplayParameters::charging_complete, exi::optional, exi::boolean>,
        exi::field<&v2g::iso20::types::DisplayParameters::battery_energy_capacity, exi::optional, exi::structure>,
        exi::field<&v2g::iso20::types::DisplayParameters::inlet_hot, exi::optional, exi::boolean>>;
    static constexpr std::array<std::string_view, 10> names{{"PresentSOC", "MinimumSOC", "TargetSOC", "MaximumSOC", "RemainingTimeToMinimumSOC", "RemainingTimeToTargetSOC", "RemainingTimeToMaximumSOC", "ChargingComplete", "BatteryEnergyCapacity", "InletHot"}};
    static constexpr std::array<exi::occurs, 10> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}}};
    static constexpr std::array<exi::state, 11> states{{{4, 11, 0}, {4, 10, 11}, {4, 9, 21}, {4, 8, 30}, {3, 7, 38}, {3, 6, 45}, {3, 5, 51}, {3, 4, 56}, {2, 3, 60}, {2, 2, 63}, {1, 1, 65}}};
    static constexpr std::array<std::int16_t, 66> symbols{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, exi::end_element, 1, 2, 3, 4, 5, 6, 7, 8, 9, exi::end_element, 2, 3, 4, 5, 6, 7, 8, 9, exi::end_element, 3, 4, 5, 6, 7, 8, 9, exi::end_element, 4, 5, 6, 7, 8, 9, exi::end_element, 5, 6, 7, 8, 9, exi::end_element, 6, 7, 8, 9, exi::end_element, 7, 8, 9, exi::end_element, 8, 9, exi::end_element, 9, exi::end_element, exi::end_element}};
};

}  // namespace v2g
