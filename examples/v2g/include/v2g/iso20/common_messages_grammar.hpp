// Written by `mexido generate`. Do not edit.
// XML namespace: urn:iso:std:iso:15118:-20:CommonMessages
#pragma once

#include "mexido/engine/grammar.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/common_types_grammar.hpp"

template <>
struct mexido::grammar<v2g::iso20::common::EIM_AReqAuthorizationMode> {
    using fields = mexido::field_list<>;
    static constexpr std::array<std::string_view, 0> names{{}};
    static constexpr std::array<mexido::occurs, 0> occurrences{{}};
    static constexpr std::array<mexido::state, 1> states{{{1, 1, 0}}};
    static constexpr std::array<std::int16_t, 1> symbols{{mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SubCertificates> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SubCertificates::certificate, mexido::list, mexido::binary<mexido::text::base64, 0, 1600>>>;
    static constexpr std::array<std::string_view, 1> names{{"Certificate"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 3, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ContractCertificateChain> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ContractCertificateChain::certificate, mexido::required, mexido::binary<mexido::text::base64, 0, 1600>>,
        mexido::field<&v2g::iso20::common::ContractCertificateChain::sub_certificates, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Certificate", "SubCertificates"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PnC_AReqAuthorizationMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PnC_AReqAuthorizationMode::id, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::PnC_AReqAuthorizationMode::gen_challenge, mexido::required, mexido::binary<mexido::text::base64, 16, 16>>,
        mexido::field<&v2g::iso20::common::PnC_AReqAuthorizationMode::contract_certificate_chain, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Id", "GenChallenge", "ContractCertificateChain"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AuthorizationReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AuthorizationReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::AuthorizationReq::selected_authorization_service, mexido::required, mexido::enumeration<2, 1>>,
        mexido::field<&v2g::iso20::common::AuthorizationReq::eim_a_req_authorization_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AuthorizationReq::pn_c_a_req_authorization_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "SelectedAuthorizationService", "EIM_AReqAuthorizationMode", "PnC_AReqAuthorizationMode"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AuthorizationRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AuthorizationRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::AuthorizationRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::AuthorizationRes::evse_processing, mexido::required, mexido::enumeration<3, 2>>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEProcessing"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AuthorizationSetupReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AuthorizationSetupReq::header, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"Header"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 2> states{{{1, 1, 0}, {1, 1, 1}}};
    static constexpr std::array<std::int16_t, 2> symbols{{0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EIM_ASResAuthorizationMode> {
    using fields = mexido::field_list<>;
    static constexpr std::array<std::string_view, 0> names{{}};
    static constexpr std::array<mexido::occurs, 0> occurrences{{}};
    static constexpr std::array<mexido::state, 1> states{{{1, 1, 0}}};
    static constexpr std::array<std::int16_t, 1> symbols{{mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SupportedProvidersList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SupportedProvidersList::provider_id, mexido::list, mexido::string<0, 80>>>;
    static constexpr std::array<std::string_view, 1> names{{"ProviderID"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 128, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PnC_ASResAuthorizationMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PnC_ASResAuthorizationMode::gen_challenge, mexido::required, mexido::binary<mexido::text::base64, 16, 16>>,
        mexido::field<&v2g::iso20::common::PnC_ASResAuthorizationMode::supported_providers, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"GenChallenge", "SupportedProviders"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AuthorizationSetupRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::authorization_services, mexido::list, mexido::enumeration<2, 1>>,
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::certificate_installation_service, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::eim_as_res_authorization_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AuthorizationSetupRes::pn_c_as_res_authorization_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"Header", "ResponseCode", "AuthorizationServices", "CertificateInstallationService", "EIM_ASResAuthorizationMode", "PnC_ASResAuthorizationMode"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 2, 3, 4, 3}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {2, 2, 4}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 2, 3, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SignedCertificateChain> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SignedCertificateChain::id, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::SignedCertificateChain::certificate, mexido::required, mexido::binary<mexido::text::base64, 0, 1600>>,
        mexido::field<&v2g::iso20::common::SignedCertificateChain::sub_certificates, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Id", "Certificate", "SubCertificates"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EMAIDList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EMAIDList::emaid, mexido::list, mexido::string<0, 255>>>;
    static constexpr std::array<std::string_view, 1> names{{"EMAID"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 8, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::CertificateInstallationReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::CertificateInstallationReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationReq::oem_provisioning_certificate_chain, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationReq::list_of_root_certificate_i_ds, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationReq::maximum_contract_certificate_chains, mexido::required, mexido::ranged<0, 255, 8>>,
        mexido::field<&v2g::iso20::common::CertificateInstallationReq::prioritized_emai_ds, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 5> names{{"Header", "OEMProvisioningCertificateChain", "ListOfRootCertificateIDs", "MaximumContractCertificateChains", "PrioritizedEMAIDs"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {2, 2, 4}, {1, 1, 6}}};
    static constexpr std::array<std::int16_t, 7> symbols{{0, 1, 2, 3, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::CertificateChain> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::CertificateChain::certificate, mexido::required, mexido::binary<mexido::text::base64, 0, 1600>>,
        mexido::field<&v2g::iso20::common::CertificateChain::sub_certificates, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Certificate", "SubCertificates"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SignedInstallationData> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SignedInstallationData::id, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::contract_certificate_chain, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::ecdh_curve, mexido::required, mexido::enumeration<2, 1>>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::dh_public_key, mexido::required, mexido::binary<mexido::text::base64, 133, 133>>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::secp521_encrypted_private_key, mexido::optional, mexido::binary<mexido::text::base64, 94, 94>>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::x448_encrypted_private_key, mexido::optional, mexido::binary<mexido::text::base64, 84, 84>>,
        mexido::field<&v2g::iso20::common::SignedInstallationData::tpm_encrypted_private_key, mexido::optional, mexido::binary<mexido::text::base64, 206, 206>>>;
    static constexpr std::array<std::string_view, 7> names{{"Id", "ContractCertificateChain", "ECDHCurve", "DHPublicKey", "SECP521_EncryptedPrivateKey", "X448_EncryptedPrivateKey", "TPM_EncryptedPrivateKey"}};
    static constexpr std::array<mexido::occurs, 7> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {2, 3, 4}, {1, 1, 7}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 2, 3, 4, 5, 6, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::CertificateInstallationRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::evse_processing, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::cps_certificate_chain, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::signed_installation_data, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::CertificateInstallationRes::remaining_contract_certificate_chains, mexido::required, mexido::ranged<0, 255, 8>>>;
    static constexpr std::array<std::string_view, 6> names{{"Header", "ResponseCode", "EVSEProcessing", "CPSCertificateChain", "SignedInstallationData", "RemainingContractCertificateChains"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}, {1, 1, 6}}};
    static constexpr std::array<std::int16_t, 7> symbols{{0, 1, 2, 3, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Dynamic_SMDTControlMode> {
    using fields = mexido::field_list<>;
    static constexpr std::array<std::string_view, 0> names{{}};
    static constexpr std::array<mexido::occurs, 0> occurrences{{}};
    static constexpr std::array<mexido::state, 1> states{{{1, 1, 0}}};
    static constexpr std::array<std::int16_t, 1> symbols{{mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Scheduled_SMDTControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Scheduled_SMDTControlMode::selected_schedule_tuple_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>>;
    static constexpr std::array<std::string_view, 1> names{{"SelectedScheduleTupleID"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1, 1, 1, 1}}};
    static constexpr std::array<mexido::state, 2> states{{{1, 1, 0}, {1, 1, 1}}};
    static constexpr std::array<std::int16_t, 2> symbols{{0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SignedMeteringData> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SignedMeteringData::id, mexido::required, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::SignedMeteringData::session_id, mexido::required, mexido::binary<mexido::text::hex, 8, 8>>,
        mexido::field<&v2g::iso20::common::SignedMeteringData::meter_info, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SignedMeteringData::receipt, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::SignedMeteringData::dynamic_smdt_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::SignedMeteringData::scheduled_smdt_control_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"Id", "SessionID", "MeterInfo", "Receipt", "Dynamic_SMDTControlMode", "Scheduled_SMDTControlMode"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 3, 3}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 4, 5, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::MeteringConfirmationReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::MeteringConfirmationReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::MeteringConfirmationReq::signed_metering_data, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "SignedMeteringData"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::MeteringConfirmationRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::MeteringConfirmationRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::MeteringConfirmationRes::response_code, mexido::required, mexido::enumeration<40, 6>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "ResponseCode"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Dynamic_EVPPTControlMode> {
    using fields = mexido::field_list<>;
    static constexpr std::array<std::string_view, 0> names{{}};
    static constexpr std::array<mexido::occurs, 0> occurrences{{}};
    static constexpr std::array<mexido::state, 1> states{{{1, 1, 0}}};
    static constexpr std::array<std::int16_t, 1> symbols{{mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Scheduled_EVPPTControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Scheduled_EVPPTControlMode::selected_schedule_tuple_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::Scheduled_EVPPTControlMode::power_tolerance_acceptance, mexido::optional, mexido::enumeration<2, 1>>>;
    static constexpr std::array<std::string_view, 2> names{{"SelectedScheduleTupleID", "PowerToleranceAcceptance"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PowerScheduleEntry> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PowerScheduleEntry::duration, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::PowerScheduleEntry::power, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerScheduleEntry::power_l2, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerScheduleEntry::power_l3, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Duration", "Power", "Power_L2", "Power_L3"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {1, 1, 1}, {2, 3, 2}, {2, 2, 5}, {1, 1, 7}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 2, 3, mexido::end_element, 3, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPowerProfileEntryList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPowerProfileEntryList::ev_power_profile_entry, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"EVPowerProfileEntry"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 2048, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPowerProfile> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPowerProfile::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::EVPowerProfile::dynamic_evppt_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::EVPowerProfile::scheduled_evppt_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::EVPowerProfile::ev_power_profile_entries, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"TimeAnchor", "Dynamic_EVPPTControlMode", "Scheduled_EVPPTControlMode", "EVPowerProfileEntries"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PowerDeliveryReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PowerDeliveryReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerDeliveryReq::ev_processing, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::PowerDeliveryReq::charge_progress, mexido::required, mexido::enumeration<4, 2>>,
        mexido::field<&v2g::iso20::common::PowerDeliveryReq::ev_power_profile, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerDeliveryReq::bpt_channel_selection, mexido::optional, mexido::enumeration<2, 1>>>;
    static constexpr std::array<std::string_view, 5> names{{"Header", "EVProcessing", "ChargeProgress", "EVPowerProfile", "BPT_ChannelSelection"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 3, 3}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 4, mexido::end_element, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PowerDeliveryRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PowerDeliveryRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerDeliveryRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::PowerDeliveryRes::evse_status, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEStatus"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Dynamic_SEReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::departure_time, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::minimum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::target_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::ev_target_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::ev_maximum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::ev_minimum_energy_request, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::ev_maximum_v2_x_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Dynamic_SEReqControlMode::ev_minimum_v2_x_energy_request, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 8> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVMaximumV2XEnergyRequest", "EVMinimumV2XEnergyRequest"}};
    static constexpr std::array<mexido::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<mexido::state, 9> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}, {2, 3, 9}, {2, 2, 12}, {1, 1, 14}}};
    static constexpr std::array<std::int16_t, 15> symbols{{0, 1, 2, 3, 2, 3, 3, 4, 5, 6, 7, mexido::end_element, 7, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPowerScheduleEntry> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPowerScheduleEntry::duration, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::EVPowerScheduleEntry::power, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Duration", "Power"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPowerScheduleEntryList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPowerScheduleEntryList::ev_power_schedule_entry, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"EVPowerScheduleEntry"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1024, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPowerSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPowerSchedule::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::EVPowerSchedule::ev_power_schedule_entries, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"TimeAnchor", "EVPowerScheduleEntries"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPriceRule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPriceRule::energy_fee, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::EVPriceRule::power_range_start, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"EnergyFee", "PowerRangeStart"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPriceRuleStack> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPriceRuleStack::duration, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::EVPriceRuleStack::ev_price_rule, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Duration", "EVPriceRule"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 8, 2, 3, 2}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 2, 3}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, mexido::end_element, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVPriceRuleStackList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVPriceRuleStackList::ev_price_rule_stack, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"EVPriceRuleStack"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1024, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVAbsolutePriceSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVAbsolutePriceSchedule::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::EVAbsolutePriceSchedule::currency, mexido::required, mexido::string<0, 3>>,
        mexido::field<&v2g::iso20::common::EVAbsolutePriceSchedule::price_algorithm, mexido::required, mexido::string<0, 255>>,
        mexido::field<&v2g::iso20::common::EVAbsolutePriceSchedule::ev_price_rule_stacks, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"TimeAnchor", "Currency", "PriceAlgorithm", "EVPriceRuleStacks"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::EVEnergyOffer> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::EVEnergyOffer::ev_power_schedule, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::EVEnergyOffer::ev_absolute_price_schedule, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"EVPowerSchedule", "EVAbsolutePriceSchedule"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Scheduled_SEReqControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Scheduled_SEReqControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::Scheduled_SEReqControlMode::ev_target_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Scheduled_SEReqControlMode::ev_maximum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Scheduled_SEReqControlMode::ev_minimum_energy_request, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Scheduled_SEReqControlMode::ev_energy_offer, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 5> names{{"DepartureTime", "EVTargetEnergyRequest", "EVMaximumEnergyRequest", "EVMinimumEnergyRequest", "EVEnergyOffer"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{3, 6, 0}, {3, 5, 6}, {3, 4, 11}, {2, 3, 15}, {2, 2, 18}, {1, 1, 20}}};
    static constexpr std::array<std::int16_t, 21> symbols{{0, 1, 2, 3, 4, mexido::end_element, 1, 2, 3, 4, mexido::end_element, 2, 3, 4, mexido::end_element, 3, 4, mexido::end_element, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ScheduleExchangeReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ScheduleExchangeReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeReq::maximum_supporting_points, mexido::required, mexido::ranged<12, 1024, 10>>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeReq::dynamic_se_req_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeReq::scheduled_se_req_control_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "MaximumSupportingPoints", "Dynamic_SEReqControlMode", "Scheduled_SEReqControlMode"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::TaxRule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::TaxRule::tax_rule_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::TaxRule::tax_rule_name, mexido::optional, mexido::string<0, 80>>,
        mexido::field<&v2g::iso20::common::TaxRule::tax_rate, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::TaxRule::tax_included_in_price, mexido::optional, mexido::boolean>,
        mexido::field<&v2g::iso20::common::TaxRule::applies_to_energy_fee, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::common::TaxRule::applies_to_parking_fee, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::common::TaxRule::applies_to_overstay_fee, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::common::TaxRule::applies_minimum_maximum_cost, mexido::required, mexido::boolean>>;
    static constexpr std::array<std::string_view, 8> names{{"TaxRuleID", "TaxRuleName", "TaxRate", "TaxIncludedInPrice", "AppliesToEnergyFee", "AppliesToParkingFee", "AppliesToOverstayFee", "AppliesMinimumMaximumCost"}};
    static constexpr std::array<mexido::occurs, 8> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}}};
    static constexpr std::array<mexido::state, 9> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}, {2, 2, 4}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}, {1, 1, 9}, {1, 1, 10}}};
    static constexpr std::array<std::int16_t, 11> symbols{{0, 1, 2, 2, 3, 4, 4, 5, 6, 7, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::TaxRuleList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::TaxRuleList::tax_rule, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"TaxRule"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 10, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceRule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceRule::energy_fee, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::PriceRule::parking_fee, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::PriceRule::parking_fee_period, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceRule::carbon_dioxide_emission, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceRule::renewable_generation_percentage, mexido::optional, mexido::ranged<0, 255, 8>>,
        mexido::field<&v2g::iso20::common::PriceRule::power_range_start, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"EnergyFee", "ParkingFee", "ParkingFeePeriod", "CarbonDioxideEmission", "RenewableGenerationPercentage", "PowerRangeStart"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {3, 5, 1}, {3, 4, 6}, {2, 3, 10}, {2, 2, 13}, {1, 1, 15}, {1, 1, 16}}};
    static constexpr std::array<std::int16_t, 17> symbols{{0, 1, 2, 3, 4, 5, 2, 3, 4, 5, 3, 4, 5, 4, 5, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceRuleStack> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceRuleStack::duration, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceRuleStack::price_rule, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Duration", "PriceRule"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 8, 2, 3, 2}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 2, 3}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, mexido::end_element, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceRuleStackList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceRuleStackList::price_rule_stack, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"PriceRuleStack"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1024, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::OverstayRule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::OverstayRule::overstay_rule_description, mexido::optional, mexido::string<0, 160>>,
        mexido::field<&v2g::iso20::common::OverstayRule::start_time, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::OverstayRule::overstay_fee, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::OverstayRule::overstay_fee_period, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>>;
    static constexpr std::array<std::string_view, 4> names{{"OverstayRuleDescription", "StartTime", "OverstayFee", "OverstayFeePeriod"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}, {1, 1, 5}}};
    static constexpr std::array<std::int16_t, 6> symbols{{0, 1, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::OverstayRuleList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::OverstayRuleList::overstay_time_threshold, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::OverstayRuleList::overstay_power_threshold, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::OverstayRuleList::overstay_rule, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"OverstayTimeThreshold", "OverstayPowerThreshold", "OverstayRule"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 5, 3, 4, 3}}};
    static constexpr std::array<mexido::state, 5> states{{{2, 3, 0}, {2, 2, 3}, {1, 1, 5}, {1, 1, 6}, {2, 2, 7}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 1, 2, 2, mexido::end_element, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AdditionalService> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AdditionalService::service_name, mexido::required, mexido::string<0, 80>>,
        mexido::field<&v2g::iso20::common::AdditionalService::service_fee, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"ServiceName", "ServiceFee"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AdditionalServiceList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AdditionalServiceList::additional_service, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"AdditionalService"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 5, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::AbsolutePriceSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::price_schedule_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::price_schedule_description, mexido::optional, mexido::string<0, 160>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::currency, mexido::required, mexido::string<0, 3>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::language, mexido::required, mexido::string<0, 3>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::price_algorithm, mexido::required, mexido::string<0, 255>>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::minimum_cost, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::maximum_cost, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::tax_rules, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::price_rule_stacks, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::overstay_rules, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::AbsolutePriceSchedule::additional_selected_services, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 13> names{{"Id", "TimeAnchor", "PriceScheduleID", "PriceScheduleDescription", "Currency", "Language", "PriceAlgorithm", "MinimumCost", "MaximumCost", "TaxRules", "PriceRuleStacks", "OverstayRules", "AdditionalSelectedServices"}};
    static constexpr std::array<mexido::occurs, 13> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}, {1, 1, 7, 7, 7}, {1, 1, 8, 8, 8}, {1, 1, 9, 9, 9}, {1, 1, 10, 10, 10}, {1, 1, 11, 11, 11}, {1, 1, 12, 12, 12}, {1, 1, 13, 13, 13}}};
    static constexpr std::array<mexido::state, 14> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {2, 2, 4}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}, {3, 4, 9}, {2, 3, 13}, {2, 2, 16}, {1, 1, 18}, {2, 3, 19}, {2, 2, 22}, {1, 1, 24}}};
    static constexpr std::array<std::int16_t, 25> symbols{{0, 1, 1, 2, 3, 4, 4, 5, 6, 7, 8, 9, 10, 8, 9, 10, 9, 10, 10, 11, 12, mexido::end_element, 12, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceLevelScheduleEntry> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceLevelScheduleEntry::duration, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceLevelScheduleEntry::price_level, mexido::required, mexido::ranged<0, 255, 8>>>;
    static constexpr std::array<std::string_view, 2> names{{"Duration", "PriceLevel"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceLevelScheduleEntryList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceLevelScheduleEntryList::price_level_schedule_entry, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"PriceLevelScheduleEntry"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1024, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PriceLevelSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::id, mexido::optional, mexido::direct<mexido::string<0, mexido::unbounded>>>,
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::price_schedule_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::price_schedule_description, mexido::optional, mexido::string<0, 160>>,
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::number_of_price_levels, mexido::required, mexido::ranged<0, 255, 8>>,
        mexido::field<&v2g::iso20::common::PriceLevelSchedule::price_level_schedule_entries, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"Id", "TimeAnchor", "PriceScheduleID", "PriceScheduleDescription", "NumberOfPriceLevels", "PriceLevelScheduleEntries"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{2, 2, 0}, {1, 1, 2}, {1, 1, 3}, {2, 2, 4}, {1, 1, 6}, {1, 1, 7}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 1, 2, 3, 4, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Dynamic_SEResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Dynamic_SEResControlMode::departure_time, mexido::optional, mexido::uinteger<0, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEResControlMode::minimum_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEResControlMode::target_soc, mexido::optional, mexido::ranged<0, 100, 7>>,
        mexido::field<&v2g::iso20::common::Dynamic_SEResControlMode::absolute_price_schedule, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Dynamic_SEResControlMode::price_level_schedule, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 5> names{{"DepartureTime", "MinimumSOC", "TargetSOC", "AbsolutePriceSchedule", "PriceLevelSchedule"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{3, 6, 0}, {3, 5, 6}, {3, 4, 11}, {2, 3, 15}, {1, 1, 18}}};
    static constexpr std::array<std::int16_t, 19> symbols{{0, 1, 2, 3, 4, mexido::end_element, 1, 2, 3, 4, mexido::end_element, 2, 3, 4, mexido::end_element, 3, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PowerScheduleEntryList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PowerScheduleEntryList::power_schedule_entry, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"PowerScheduleEntry"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 1024, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::PowerSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::PowerSchedule::time_anchor, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>,
        mexido::field<&v2g::iso20::common::PowerSchedule::available_energy, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerSchedule::power_tolerance, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::PowerSchedule::power_schedule_entries, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"TimeAnchor", "AvailableEnergy", "PowerTolerance", "PowerScheduleEntries"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {2, 3, 1}, {2, 2, 4}, {1, 1, 6}, {1, 1, 7}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 2, 3, 2, 3, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ChargingSchedule> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ChargingSchedule::power_schedule, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ChargingSchedule::absolute_price_schedule, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::ChargingSchedule::price_level_schedule, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"PowerSchedule", "AbsolutePriceSchedule", "PriceLevelSchedule"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 3, 1}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ScheduleTuple> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ScheduleTuple::schedule_tuple_id, mexido::required, mexido::uinteger<1, std::numeric_limits<std::uint32_t>::max()>>,
        mexido::field<&v2g::iso20::common::ScheduleTuple::charging_schedule, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ScheduleTuple::discharging_schedule, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"ScheduleTupleID", "ChargingSchedule", "DischargingSchedule"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Scheduled_SEResControlMode> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Scheduled_SEResControlMode::schedule_tuple, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"ScheduleTuple"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 3, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ScheduleExchangeRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::evse_processing, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::go_to_pause, mexido::optional, mexido::boolean>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::dynamic_se_res_control_mode, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::ScheduleExchangeRes::scheduled_se_res_control_mode, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 6> names{{"Header", "ResponseCode", "EVSEProcessing", "GoToPause", "Dynamic_SEResControlMode", "Scheduled_SEResControlMode"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 3, 3}, {2, 2, 6}, {1, 1, 8}}};
    static constexpr std::array<std::int16_t, 9> symbols{{0, 1, 2, 3, 4, 5, 4, 5, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceDetailReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceDetailReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceDetailReq::service_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "ServiceID"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Parameter> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Parameter::name, mexido::required, mexido::direct<mexido::string<0, 80>>>,
        mexido::field<&v2g::iso20::common::Parameter::bool_value, mexido::optional, mexido::boolean>,
        mexido::field<&v2g::iso20::common::Parameter::byte_value, mexido::optional, mexido::ranged<-128, 127, 8>>,
        mexido::field<&v2g::iso20::common::Parameter::short_value, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::common::Parameter::int_value, mexido::optional, mexido::integer<std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()>>,
        mexido::field<&v2g::iso20::common::Parameter::rational_number, mexido::optional, mexido::structure>,
        mexido::field<&v2g::iso20::common::Parameter::finite_string, mexido::optional, mexido::string<0, 80>>>;
    static constexpr std::array<std::string_view, 7> names{{"Name", "boolValue", "byteValue", "shortValue", "intValue", "rationalNumber", "finiteString"}};
    static constexpr std::array<mexido::occurs, 7> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {3, 6, 1}, {1, 1, 7}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 2, 3, 4, 5, 6, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ParameterSet> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ParameterSet::parameter_set_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::common::ParameterSet::parameter, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"ParameterSetID", "Parameter"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 32, 2, 3, 2}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {2, 2, 3}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, mexido::end_element, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceParameterList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceParameterList::parameter_set, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"ParameterSet"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 32, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceDetailRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceDetailRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceDetailRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::ServiceDetailRes::service_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::common::ServiceDetailRes::service_parameter_list, mexido::required, mexido::structure>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "ResponseCode", "ServiceID", "ServiceParameterList"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, 3, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceIDList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceIDList::service_id, mexido::list, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>>;
    static constexpr std::array<std::string_view, 1> names{{"ServiceID"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 16, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceDiscoveryReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceDiscoveryReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceDiscoveryReq::supported_service_i_ds, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "SupportedServiceIDs"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {2, 2, 1}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::Service> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::Service::service_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::common::Service::free_service, mexido::required, mexido::boolean>>;
    static constexpr std::array<std::string_view, 2> names{{"ServiceID", "FreeService"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceList::service, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"Service"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 8, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceDiscoveryRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceDiscoveryRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceDiscoveryRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::ServiceDiscoveryRes::service_renegotiation_supported, mexido::required, mexido::boolean>,
        mexido::field<&v2g::iso20::common::ServiceDiscoveryRes::energy_transfer_service_list, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceDiscoveryRes::vas_list, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 5> names{{"Header", "ResponseCode", "ServiceRenegotiationSupported", "EnergyTransferServiceList", "VASList"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}, {2, 2, 4}, {1, 1, 6}}};
    static constexpr std::array<std::int16_t, 7> symbols{{0, 1, 2, 3, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SelectedService> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SelectedService::service_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>,
        mexido::field<&v2g::iso20::common::SelectedService::parameter_set_id, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint16_t>::max()>>>;
    static constexpr std::array<std::string_view, 2> names{{"ServiceID", "ParameterSetID"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SelectedServiceList> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SelectedServiceList::selected_service, mexido::list, mexido::structure>>;
    static constexpr std::array<std::string_view, 1> names{{"SelectedService"}};
    static constexpr std::array<mexido::occurs, 1> occurrences{{{1, 16, 1, 2, 1}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, mexido::end_element, 0, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceSelectionReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceSelectionReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceSelectionReq::selected_energy_transfer_service, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceSelectionReq::selected_vas_list, mexido::optional, mexido::structure>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "SelectedEnergyTransferService", "SelectedVASList"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {2, 2, 2}, {1, 1, 4}}};
    static constexpr std::array<std::int16_t, 5> symbols{{0, 1, 2, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::ServiceSelectionRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::ServiceSelectionRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::ServiceSelectionRes::response_code, mexido::required, mexido::enumeration<40, 6>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "ResponseCode"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SessionSetupReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SessionSetupReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SessionSetupReq::evccid, mexido::required, mexido::string<0, 255>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "EVCCID"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SessionSetupRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SessionSetupRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SessionSetupRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::SessionSetupRes::evseid, mexido::required, mexido::string<0, 255>>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSEID"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SessionStopReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SessionStopReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SessionStopReq::charging_session, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::SessionStopReq::ev_termination_code, mexido::optional, mexido::string<0, 80>>,
        mexido::field<&v2g::iso20::common::SessionStopReq::ev_termination_explanation, mexido::optional, mexido::string<0, 160>>>;
    static constexpr std::array<std::string_view, 4> names{{"Header", "ChargingSession", "EVTerminationCode", "EVTerminationExplanation"}};
    static constexpr std::array<mexido::occurs, 4> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}}};
    static constexpr std::array<mexido::state, 5> states{{{1, 1, 0}, {1, 1, 1}, {2, 3, 2}, {2, 2, 5}, {1, 1, 7}}};
    static constexpr std::array<std::int16_t, 8> symbols{{0, 1, 2, 3, mexido::end_element, 3, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::SessionStopRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::SessionStopRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::SessionStopRes::response_code, mexido::required, mexido::enumeration<40, 6>>>;
    static constexpr std::array<std::string_view, 2> names{{"Header", "ResponseCode"}};
    static constexpr std::array<mexido::occurs, 2> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}}};
    static constexpr std::array<mexido::state, 3> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}}};
    static constexpr std::array<std::int16_t, 3> symbols{{0, 1, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::VehicleCheckInReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::ev_check_in_status, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::parking_method, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::vehicle_frame, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::device_offset, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInReq::vehicle_travel, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>>;
    static constexpr std::array<std::string_view, 6> names{{"Header", "EVCheckInStatus", "ParkingMethod", "VehicleFrame", "DeviceOffset", "VehicleTravel"}};
    static constexpr std::array<mexido::occurs, 6> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}, {1, 1, 6, 6, 6}}};
    static constexpr std::array<mexido::state, 7> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {3, 4, 3}, {2, 3, 7}, {2, 2, 10}, {1, 1, 12}}};
    static constexpr std::array<std::int16_t, 13> symbols{{0, 1, 2, 3, 4, 5, mexido::end_element, 4, 5, mexido::end_element, 5, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::VehicleCheckInRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::VehicleCheckInRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::VehicleCheckInRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInRes::parking_space, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInRes::device_location, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>,
        mexido::field<&v2g::iso20::common::VehicleCheckInRes::target_distance, mexido::optional, mexido::integer<std::numeric_limits<std::int16_t>::min(), std::numeric_limits<std::int16_t>::max()>>>;
    static constexpr std::array<std::string_view, 5> names{{"Header", "ResponseCode", "ParkingSpace", "DeviceLocation", "TargetDistance"}};
    static constexpr std::array<mexido::occurs, 5> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}, {1, 1, 4, 4, 4}, {1, 1, 5, 5, 5}}};
    static constexpr std::array<mexido::state, 6> states{{{1, 1, 0}, {1, 1, 1}, {3, 4, 2}, {2, 3, 6}, {2, 2, 9}, {1, 1, 11}}};
    static constexpr std::array<std::int16_t, 12> symbols{{0, 1, 2, 3, 4, mexido::end_element, 3, 4, mexido::end_element, 4, mexido::end_element, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::VehicleCheckOutReq> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::VehicleCheckOutReq::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::VehicleCheckOutReq::ev_check_out_status, mexido::required, mexido::enumeration<3, 2>>,
        mexido::field<&v2g::iso20::common::VehicleCheckOutReq::check_out_time, mexido::required, mexido::uinteger<0, std::numeric_limits<std::uint64_t>::max()>>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "EVCheckOutStatus", "CheckOutTime"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};

template <>
struct mexido::grammar<v2g::iso20::common::VehicleCheckOutRes> {
    using fields = mexido::field_list<
        mexido::field<&v2g::iso20::common::VehicleCheckOutRes::header, mexido::required, mexido::structure>,
        mexido::field<&v2g::iso20::common::VehicleCheckOutRes::response_code, mexido::required, mexido::enumeration<40, 6>>,
        mexido::field<&v2g::iso20::common::VehicleCheckOutRes::evse_check_out_status, mexido::required, mexido::enumeration<2, 1>>>;
    static constexpr std::array<std::string_view, 3> names{{"Header", "ResponseCode", "EVSECheckOutStatus"}};
    static constexpr std::array<mexido::occurs, 3> occurrences{{{1, 1, 1, 1, 1}, {1, 1, 2, 2, 2}, {1, 1, 3, 3, 3}}};
    static constexpr std::array<mexido::state, 4> states{{{1, 1, 0}, {1, 1, 1}, {1, 1, 2}, {1, 1, 3}}};
    static constexpr std::array<std::int16_t, 4> symbols{{0, 1, 2, mexido::end_element}};
};
