// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#pragma once

#include "v2g/exi/grammar.hpp"
#include "v2g/sap.hpp"

namespace v2g {

template <>
struct exi::grammar<v2g::sap::AppProtocol> {
    using fields = exi::field_list<
        exi::field<&v2g::sap::AppProtocol::protocol_namespace, exi::required, exi::string<0, 100>>,
        exi::field<&v2g::sap::AppProtocol::version_number_major, exi::required, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::sap::AppProtocol::version_number_minor, exi::required, exi::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        exi::field<&v2g::sap::AppProtocol::schema_id, exi::required, exi::ranged<0, 255, 8>>,
        exi::field<&v2g::sap::AppProtocol::priority, exi::required, exi::ranged<1, 20, 5>>>;
    static constexpr std::array<std::string_view, 5> names{{"ProtocolNamespace", "VersionNumberMajor", "VersionNumberMinor", "SchemaID", "Priority"}};
    static constexpr std::array<exi::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<exi::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, 1, 2, 3, 4, exi::end_element}};
};

template <>
struct exi::grammar<v2g::sap::SupportedAppProtocolReq> {
    using fields = exi::field_list<
        exi::field<&v2g::sap::SupportedAppProtocolReq::app_protocol, exi::list, exi::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"AppProtocol"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 20, 1, 2, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, exi::end_element, 0, exi::end_element}};
};

template <>
struct exi::grammar<v2g::sap::SupportedAppProtocolRes> {
    using fields = exi::field_list<
        exi::field<&v2g::sap::SupportedAppProtocolRes::response_code, exi::required, exi::enumeration<3, 2>>,
        exi::field<&v2g::sap::SupportedAppProtocolRes::schema_id, exi::optional, exi::ranged<0, 255, 8>>>;
    static constexpr std::array<std::string_view, 2> names{{"ResponseCode", "SchemaID"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, exi::end_element, exi::end_element}};
};

}  // namespace v2g
