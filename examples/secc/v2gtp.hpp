#pragma once

// The V2G Transfer Protocol: an 8-byte header in front of every message, over UDP and TCP.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace secc::v2gtp {

inline constexpr std::size_t header_size = 8;
/// Far above any message this charger accepts; stops a peer from making us buffer 4 GiB.
inline constexpr std::uint32_t max_payload = 64 * 1024;

enum : std::uint16_t {
    handshake = 0x8001,
    common = 0x8002,
    ac = 0x8003,
    dc = 0x8004,
    discovery_request = 0x9000,
    discovery_response = 0x9001,
};

struct header {
    std::uint16_t type;
    std::uint32_t size;
};

constexpr std::array<std::uint8_t, header_size> pack(header h) {
    const auto byte = [](std::uint32_t v, int shift) { return static_cast<std::uint8_t>(v >> shift); };
    return {0x01, 0xfe, byte(h.type, 8), byte(h.type, 0),
            byte(h.size, 24), byte(h.size, 16), byte(h.size, 8), byte(h.size, 0)};
}

/// Needs at least header_size bytes. Returns nothing if this is not V2GTP version 1.
constexpr std::optional<header> parse(std::span<const std::uint8_t> in) {
    if (in[0] != 0x01 || in[1] != 0xfe) return std::nullopt;
    return header{static_cast<std::uint16_t>(in[2] << 8 | in[3]),
                  std::uint32_t{in[4]} << 24 | std::uint32_t{in[5]} << 16 | std::uint32_t{in[6]} << 8 | in[7]};
}

}  // namespace secc::v2gtp
