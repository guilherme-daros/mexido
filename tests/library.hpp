#pragma once

// Lets generic tests reach the compiled library through a schema type.

#include <type_traits>

#include "v2g/iso20/common_messages.hpp"
#include "v2g/sap.hpp"

namespace v2g::testing {

template <class Schema>
std::expected<typename Schema::message, exi::failure> decode(std::span<const std::uint8_t> in,
                                                             exi::arena& memory) {
    if constexpr (std::is_same_v<Schema, sap::schema>) {
        return sap::decode(in, memory);
    } else {
        return iso20::common::decode(in, memory);
    }
}

template <class Message>
std::expected<std::size_t, exi::failure> encode_any(const Message& message,
                                                    std::span<std::uint8_t> out) {
    return std::visit([&](const auto& m) { return encode(m, out); }, message);
}

}  // namespace v2g::testing
