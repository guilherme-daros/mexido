// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: http://www.w3.org/2000/09/xmldsig#
#pragma once

#include <expected>
#include <variant>

#include "v2g/exi/arena.hpp"
#include "v2g/exi/error.hpp"
#include "v2g/exi/types.hpp"

namespace v2g::xmldsig {

namespace exi = ::v2g::exi;

struct CanonicalizationMethod {
    std::string_view algorithm{};
};

struct SignatureMethod {
    std::string_view algorithm{};
};

struct Transform {
    std::string_view algorithm{};
};

struct Transforms {
    std::span<const Transform> transform{};
};

struct DigestMethod {
    std::string_view algorithm{};
};

struct Reference {
    std::optional<std::string_view> id{};
    std::optional<std::string_view> type{};
    std::optional<std::string_view> uri{};
    std::optional<Transforms> transforms{};
    DigestMethod digest_method{};
    exi::bytes digest_value{};
};

struct SignedInfo {
    std::optional<std::string_view> id{};
    CanonicalizationMethod canonicalization_method{};
    SignatureMethod signature_method{};
    std::span<const Reference> reference{};
};

/// Elements encoded on their own, for signatures.
struct fragment {
    static constexpr std::string_view uri = "http://www.w3.org/2000/09/xmldsig#";
    using message = std::variant<
        SignedInfo>;
    static constexpr unsigned root_bits = 6;
    static constexpr std::array<std::uint16_t, 1> root_codes{{
        32}};
    static constexpr std::array<std::string_view, 1> root_names{{
        "SignedInfo"}};
    static constexpr std::uint16_t end_code = 46;
};

struct SignatureValue {
    std::optional<std::string_view> id{};
    exi::bytes value{};
};

struct Signature {
    std::optional<std::string_view> id{};
    SignedInfo signed_info{};
    SignatureValue signature_value{};
};

struct X509IssuerSerial {
    std::string_view x509_issuer_name{};
    exi::big_integer x509_serial_number{};
};

/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.
/// A fragment is the form in which an element is hashed for a signature.
std::expected<std::size_t, exi::failure> encode_fragment(const SignedInfo& message, std::span<std::uint8_t> out);

/// Strings, binary values and lists in the result point into `memory`.
std::expected<fragment::message, exi::failure> decode_fragment(
    std::span<const std::uint8_t> in, exi::arena& memory);

}  // namespace v2g::xmldsig
