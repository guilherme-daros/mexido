#pragma once

// The DEFLATE format (RFC 1951), which compressed EXI uses.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace mexido {

/// Appends the compressed input to `out`.
void deflate(std::span<const std::uint8_t> in, std::vector<std::uint8_t>& out);

/// Decompresses the stream that `in` starts with, and appends the result to `out`, which may grow by
/// up to `limit` bytes. Returns the size of the stream, or null if it is broken or too large.
std::optional<std::size_t> inflate(std::span<const std::uint8_t> in, std::vector<std::uint8_t>& out, std::size_t limit);

}  // namespace mexido
