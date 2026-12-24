// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#pragma once

#include "v2g/exi/grammar.hpp"
#include "v2g/xmldsig.hpp"

namespace v2g {

template <>
struct exi::grammar<v2g::xmldsig::CanonicalizationMethod> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::CanonicalizationMethod::algorithm, exi::required, exi::direct<exi::string<0, exi::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, exi::opaque_element, exi::end_element, exi::opaque_element, exi::end_element, exi::opaque_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::SignatureMethod> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::SignatureMethod::algorithm, exi::required, exi::direct<exi::string<0, exi::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<exi::state, 4> states{{{1, 1, 0}, {3, 4, 1}, {2, 3, 5}, {2, 2, 8}}};
    static constexpr std::array<std::int16_t, 10> symbols{{0, exi::opaque_element, exi::opaque_element, exi::end_element, exi::opaque_element, exi::opaque_element, exi::end_element, exi::opaque_element, exi::end_element, exi::opaque_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::Transform> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::Transform::algorithm, exi::required, exi::direct<exi::string<0, exi::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {3, 4, 1}, {2, 2, 5}}};
    static constexpr std::array<std::int16_t, 7> symbols{{0, exi::opaque_element, exi::opaque_element, exi::end_element, exi::opaque_element, exi::end_element, exi::opaque_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::Transforms> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::Transforms::transform, exi::list, exi::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"Transform"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, exi::unbounded, 1, 2, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, exi::end_element, 0, exi::end_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::DigestMethod> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::DigestMethod::algorithm, exi::required, exi::direct<exi::string<0, exi::unbounded>>>>;
    static constexpr std::array<std::string_view, 1> names{{"Algorithm"}};
    static constexpr std::array<exi::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, exi::opaque_element, exi::end_element, exi::opaque_element, exi::end_element, exi::opaque_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::Reference> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::Reference::id, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::Reference::type, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::Reference::uri, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::Reference::transforms, exi::optional, exi::structure>,
        exi::field<&v2g::xmldsig::Reference::digest_method, exi::required, exi::structure>,
        exi::field<&v2g::xmldsig::Reference::digest_value, exi::required, exi::binary<exi::text::base64, 0, exi::unbounded>>>;
    static constexpr std::array<std::string_view, 6> names{{"Id", "Type", "URI", "Transforms", "DigestMethod", "DigestValue"}};
    static constexpr std::array<exi::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<exi::state, 7> states{{{3, 5, 0}, {3, 4, 5}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}, {1, 1, 15}, {1, 1, 16}}};
    static constexpr std::array<std::int16_t, 17> symbols{{0, 1, 2, 3, 4, 1, 2, 3, 4, 2, 3, 4, 3, 4, 4, 5, exi::end_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::SignedInfo> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::SignedInfo::id, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::SignedInfo::canonicalization_method, exi::required, exi::structure>,
        exi::field<&v2g::xmldsig::SignedInfo::signature_method, exi::required, exi::structure>,
        exi::field<&v2g::xmldsig::SignedInfo::reference, exi::list, exi::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Id", "CanonicalizationMethod", "SignatureMethod", "Reference"}};
    static constexpr std::array<exi::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, exi::unbounded, 4, 5, 4}}};
    static constexpr std::array<exi::state, 6> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {2, 2, 6}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 1, 2, 3, exi::end_element, 3, exi::end_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::SignatureValue> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::SignatureValue::id, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::SignatureValue::value, exi::required, exi::direct<exi::binary<exi::text::base64, 1, exi::unbounded>>>>;
    static constexpr std::array<std::string_view, 2> names{{"Id", "value"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 1, exi::end_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::Signature> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::Signature::id, exi::optional, exi::direct<exi::string<0, exi::unbounded>>>,
        exi::field<&v2g::xmldsig::Signature::signed_info, exi::required, exi::structure>,
        exi::field<&v2g::xmldsig::Signature::signature_value, exi::required, exi::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Id", "SignedInfo", "SignatureValue"}};
    static constexpr std::array<exi::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<exi::state, 6> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {2, 3, 4}, {2, 2, 7}, {1, 1, 9}}};
    static constexpr std::array<std::int16_t, 10> symbols{{0, 1, 1, 2, exi::opaque_element, exi::opaque_element, exi::end_element, exi::opaque_element, exi::end_element, exi::end_element}};
};

template <>
struct exi::grammar<v2g::xmldsig::X509IssuerSerial> {
    using fields = exi::field_list<
        exi::field<&v2g::xmldsig::X509IssuerSerial::x509_issuer_name, exi::required, exi::string<0, exi::unbounded>>,
        exi::field<&v2g::xmldsig::X509IssuerSerial::x509_serial_number, exi::required, exi::unbounded_integer>>;
    static constexpr std::array<std::string_view, 2> names{{"X509IssuerName", "X509SerialNumber"}};
    static constexpr std::array<exi::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<exi::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, exi::end_element}};
};

}  // namespace v2g
