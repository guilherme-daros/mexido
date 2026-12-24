// Written by generator/mexido_gen. Change the generator, not this file.
// XML namespace: urn:iso:15118:2:2010:AppProtocol
#pragma once

#include <expected>
#include <variant>

#include "v2g/exi/arena.hpp"
#include "v2g/exi/error.hpp"
#include "v2g/exi/types.hpp"

namespace v2g::sap {

namespace exi = ::v2g::exi;

struct AppProtocol {
    std::string_view protocol_namespace{};
    std::uint32_t version_number_major{};
    std::uint32_t version_number_minor{};
    std::uint8_t schema_id{};
    std::uint8_t priority{};
};

struct SupportedAppProtocolReq {
    std::span<const AppProtocol> app_protocol{};
};

enum class ResponseCode : std::uint8_t {
    OK_SuccessfulNegotiation,
    OK_SuccessfulNegotiationWithMinorDeviation,
    Failed_NoNegotiation,
};

constexpr std::string_view to_string(ResponseCode v) {
    constexpr std::array<std::string_view, 3> names{
        "OK_SuccessfulNegotiation",
        "OK_SuccessfulNegotiationWithMinorDeviation",
        "Failed_NoNegotiation",
    };
    const auto i = static_cast<std::size_t>(v);
    return i < names.size() ? names[i] : "?";
}

struct SupportedAppProtocolRes {
    ResponseCode response_code{};
    std::optional<std::uint8_t> schema_id{};
};

/// Complete messages.
struct schema {
    static constexpr std::string_view uri = "urn:iso:15118:2:2010:AppProtocol";
    using message = std::variant<
        SupportedAppProtocolReq,
        SupportedAppProtocolRes>;
    static constexpr unsigned root_bits = 2;
    static constexpr std::array<std::uint16_t, 2> root_codes{{
        0, 1}};
    static constexpr std::array<std::string_view, 2> root_names{{
        "supportedAppProtocolReq",
        "supportedAppProtocolRes"}};
};

/// Writes a message to `out` and returns the number of bytes used. Allocates nothing.
std::expected<std::size_t, exi::failure> encode(const SupportedAppProtocolReq& message, std::span<std::uint8_t> out);
std::expected<std::size_t, exi::failure> encode(const SupportedAppProtocolRes& message, std::span<std::uint8_t> out);

/// Strings, binary values and lists in the result point into `memory`.
std::expected<schema::message, exi::failure> decode(
    std::span<const std::uint8_t> in, exi::arena& memory);

}  // namespace v2g::sap
