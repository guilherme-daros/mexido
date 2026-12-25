// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#pragma once

#include "mexido/engine/grammar.hpp"
#include "v2g/sap.hpp"

template <>
struct mexido::grammar<v2g::sap::AppProtocol> {
    using fields = mexido::field_list<
        mexido::field<&v2g::sap::AppProtocol::protocol_namespace, mexido::required, mexido::string<0, 100>>,
        mexido::field<&v2g::sap::AppProtocol::version_number_major, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::sap::AppProtocol::version_number_minor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::sap::AppProtocol::schema_id, mexido::required, mexido::ranged<0, 255, 8>>,
        mexido::field<&v2g::sap::AppProtocol::priority, mexido::required, mexido::ranged<1, 20, 5>>>;
    static constexpr std::array<std::string_view, 5> names{{"ProtocolNamespace", "VersionNumberMajor", "VersionNumberMinor", "SchemaID", "Priority"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, 1, 2, 3, 4, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::sap::SupportedAppProtocolReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::sap::SupportedAppProtocolReq::app_protocol, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"AppProtocol"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 20, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::sap::SupportedAppProtocolRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::sap::SupportedAppProtocolRes::response_code, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::sap::SupportedAppProtocolRes::schema_id, mexido::optional, mexido::ranged<0, 255, 8>>>;
    static constexpr std::array<std::string_view, 2> names{{"ResponseCode", "SchemaID"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, mexido::end_element, mexido::end_element}};
};
