#pragma once

// Lets generic tests reach the compiled library through a schema type.

#include <type_traits>

#include "v2g/iso20/ac.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/sap.hpp"

namespace v2g::testing {

template <class Schema>
std::expected<typename Schema::message, exi::failure> decode(std::span<const std::uint8_t> in,
                                                             exi::arena& memory) {
    if constexpr (std::is_same_v<Schema, sap::schema>) {
        return sap::decode(in, memory);
    } else if constexpr (std::is_same_v<Schema, iso20::dc::schema>) {
        return iso20::dc::decode(in, memory);
    } else if constexpr (std::is_same_v<Schema, iso20::ac::schema>) {
        return iso20::ac::decode(in, memory);
    } else {
        static_assert(std::is_same_v<Schema, iso20::common::schema>);
        return iso20::common::decode(in, memory);
    }
}

template <class Message>
std::expected<std::size_t, exi::failure> encode_any(const Message& message,
                                                    std::span<std::uint8_t> out) {
    return std::visit([&](const auto& m) { return encode(m, out); }, message);
}

/// Calls f.template operator()<Schema>() for every generated schema.
template <class F>
void for_each_schema(F&& f) {
    f.template operator()<sap::schema>();
    f.template operator()<iso20::common::schema>();
    f.template operator()<iso20::dc::schema>();
    f.template operator()<iso20::ac::schema>();
}

}  // namespace v2g::testing
