// Written by `mexido generate`. Do not edit.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#pragma once

#include "mexido/engine/grammar.hpp"
#include "v2g/xmldsig.hpp"

template <>
struct mexido::grammar<v2g::xmldsig::CanonicalizationMethod> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::CanonicalizationMethod::algorithm, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::SignatureMethod> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::SignatureMethod::algorithm, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {3, 4, 1}, {2, 3, 5}, {2, 2, 8}}};
    static constexpr std::array<std::int16_t, 10> symbols{{0, mexido::opaque_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::Transform> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::Transform::algorithm, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {3, 4, 1}, {2, 2, 5}}};
    static constexpr std::array<std::int16_t, 7> symbols{{0, mexido::opaque_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::Transforms> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::Transforms::transform, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"Transform"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, mexido::unbounded, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::DigestMethod> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::DigestMethod::algorithm, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::Reference> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::Reference::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::Reference::type, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::Reference::uri, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::Reference::transforms, mexido::optional, mexido::structure>,
        mexido::field<&v2g::xmldsig::Reference::digest_method, mexido::required, mexido::structure>,
        mexido::field<&v2g::xmldsig::Reference::digest_value, mexido::required, mexido::binary<mexido::text::base64, 0, mexido::unbounded>>>;
    static constexpr std::array<std::string_view, 6> names{{"Id", "Type", "URI", "Transforms", "DigestMethod", "DigestValue"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {1, 1, 15}, {1, 1, 16}}};
    static constexpr std::array<std::int16_t, 17> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::SignedInfo> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::SignedInfo::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::SignedInfo::canonicalization_method, mexido::required, mexido::structure>,
        mexido::field<&v2g::xmldsig::SignedInfo::signature_method, mexido::required, mexido::structure>,
        mexido::field<&v2g::xmldsig::SignedInfo::reference, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Id", "CanonicalizationMethod", "SignatureMethod", "Reference"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, mexido::unbounded, 4, 5, 4}}};
    static constexpr std::array<mexido::state, 6> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 1, 2, 3, mexido::end_element, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::SignatureValue> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::SignatureValue::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::SignatureValue::value, mexido::required, mexido::direct<mexido::binary<mexido::text::base64, 1, mexido::unbounded>>>>;
    static constexpr std::array<std::string_view, 2> names{{"Id", "value"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::Signature> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::Signature::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::xmldsig::Signature::signed_info, mexido::required, mexido::structure>,
        mexido::field<&v2g::xmldsig::Signature::signature_value, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Id", "SignedInfo", "SignatureValue"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 6> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {2, 3, 4}, {2, 2, 7}, {1, 1, 9}}};
    static constexpr std::array<std::int16_t, 10> symbols{{0, 1, 1, 2, mexido::opaque_element, mexido::opaque_element, mexido::end_element, mexido::opaque_element, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::xmldsig::X509IssuerSerial> {
    using fields = mexido::field_list<
        mexido::field<&v2g::xmldsig::X509IssuerSerial::x509_issuer_name, mexido::required, mexido::string<0, mexido::unbounded>>,
        mexido::field<&v2g::xmldsig::X509IssuerSerial::x509_serial_number, mexido::required, mexido::unbounded_integer>>;
    static constexpr std::array<std::string_view, 2> names{{"X509IssuerName", "X509SerialNumber"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};
