#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "mexido/error.hpp"

namespace mexido {

/// Remembers the first failure. Once failed, every later operation does nothing, so
/// callers only need to check before loops and at the end.
class sticky_failure {
public:
    constexpr bool ok() const { return failure_.code == errc::none; }
    constexpr const failure& error() const { return failure_; }

protected:
    constexpr void set(errc code, std::size_t bit) {
        if (ok()) failure_ = {code, bit};
    }

private:
    failure failure_{};
};

/// Writes most significant bit first, as EXI's bit-packed alignment requires.
class bit_writer : public sticky_failure {
public:
    constexpr explicit bit_writer(std::span<std::uint8_t> out) : out_(out) {}

    constexpr void fail(errc code) { set(code, position_); }

    constexpr void bits(std::uint32_t value, unsigned count) {
        if (!ok()) return;
        if (count > out_.size() * 8 - position_) return fail(errc::output_full);
        while (count > 0) {
            const unsigned used = position_ % 8;
            const unsigned take = std::min(8 - used, count);
            const std::uint32_t chunk = (value >> (count - take)) & ((1u << take) - 1);
            std::uint8_t& byte = out_[position_ / 8];
            if (used == 0) byte = 0;
            byte = static_cast<std::uint8_t>(byte | (chunk << (8 - used - take)));
            position_ += take;
            count -= take;
        }
    }

    /// EXI Unsigned Integer: 7 bits per octet, least significant group first.
    constexpr void uinteger(std::uint64_t value) {
        do {
            const std::uint32_t group = value & 0x7f;
            value >>= 7;
            bits(value != 0 ? group | 0x80 : group, 8);
        } while (value != 0);
    }

    constexpr std::size_t bytes_written() const { return (position_ + 7) / 8; }

private:
    std::span<std::uint8_t> out_;
    std::size_t position_ = 0;
};

class bit_reader : public sticky_failure {
public:
    constexpr explicit bit_reader(std::span<const std::uint8_t> in) : in_(in) {}

    constexpr void fail(errc code) { set(code, position_); }

    constexpr std::size_t remaining() const { return in_.size() * 8 - position_; }

    /// Returns 0 after a failure.
    constexpr std::uint32_t bits(unsigned count) {
        if (!ok()) return 0;
        if (count > remaining()) {
            fail(errc::truncated);
            return 0;
        }
        std::uint32_t value = 0;
        while (count > 0) {
            const unsigned used = position_ % 8;
            const unsigned take = std::min(8 - used, count);
            const std::uint32_t chunk = (in_[position_ / 8] >> (8 - used - take)) & ((1u << take) - 1);
            value = (value << take) | chunk;
            position_ += take;
            count -= take;
        }
        return value;
    }

    /// Consumes the next bits if they have this value.
    constexpr bool skip(std::uint32_t value, unsigned count) {
        if (!ok() || count > remaining()) return false;
        const std::size_t start = position_;
        if (bits(count) == value) return true;
        position_ = start;
        return false;
    }

    constexpr std::uint64_t uinteger() {
        std::uint64_t value = 0;
        for (unsigned shift = 0; ok(); shift += 7) {
            const std::uint64_t octet = bits(8);
            const std::uint64_t group = octet & 0x7f;
            if (shift > 63 || (shift == 63 && group > 1)) {
                fail(errc::value_out_of_range);
                break;
            }
            value |= group << shift;
            if ((octet & 0x80) == 0) break;
        }
        return ok() ? value : 0;
    }

private:
    std::span<const std::uint8_t> in_;
    std::size_t position_ = 0;
};

}  // namespace mexido
