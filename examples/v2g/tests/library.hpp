#pragma once

// Lets generic tests reach the compiled library through a schema type.

#include <type_traits>

#include "v2g/iso20/ac.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/sap.hpp"
#include "v2g/xmldsig.hpp"

namespace v2g::testing {

template <class Schema>
std::expected<typename Schema::message, mexido::failure> decode(std::span<const std::uint8_t> in,
                                                                mexido::arena& memory) {
    if constexpr (std::is_same_v<Schema, sap::schema>) {
        return sap::decode(in, memory);
    } else if constexpr (std::is_same_v<Schema, iso20::dc::schema>) {
        return iso20::dc::decode(in, memory);
    } else if constexpr (std::is_same_v<Schema, iso20::ac::schema>) {
        return iso20::ac::decode(in, memory);
    } else if constexpr (std::is_same_v<Schema, iso20::common::fragment>) {
        return iso20::common::decode_fragment(in, memory);
    } else if constexpr (std::is_same_v<Schema, xmldsig::fragment>) {
        return xmldsig::decode_fragment(in, memory);
    } else {
        static_assert(std::is_same_v<Schema, iso20::common::schema>);
        return iso20::common::decode(in, memory);
    }
}

/// Fragments are elements on their own, as signatures need them.
template <class Schema>
inline constexpr bool is_fragment = requires { Schema::end_code; };

template <class Schema>
std::expected<std::size_t, mexido::failure> encode(const typename Schema::message& message,
                                                   std::span<std::uint8_t> out) {
    return std::visit(
        [&](const auto& m) {
            if constexpr (is_fragment<Schema>) {
                return encode_fragment(m, out);
            } else {
                return encode(m, out);
            }
        },
        message);
}

/// Calls f.template operator()<Schema>() for every generated schema.
template <class F>
void for_each_schema(F&& f) {
    f.template operator()<sap::schema>();
    f.template operator()<iso20::common::schema>();
    f.template operator()<iso20::dc::schema>();
    f.template operator()<iso20::ac::schema>();
    f.template operator()<xmldsig::fragment>();
    f.template operator()<iso20::common::fragment>();
}

}  // namespace v2g::testing
