#pragma once

// The types that generated message structs are made of.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace v2g::exi {

inline constexpr std::uint32_t unbounded = 0xffffffff;

using bytes = std::span<const std::uint8_t>;

/// xs:integer has no size limit; X.509 serial numbers use up to 20 bytes. The magnitude is
/// big-endian, as in DER. Decoded values have no leading zeros, and zero is empty.
struct big_integer {
    bytes magnitude{};
    bool negative{};
};

}  // namespace v2g::exi
