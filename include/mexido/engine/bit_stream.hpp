#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "mexido/engine/error.hpp"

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

/// Writes most significant bit first, as EXI's bit-packed alignment requires. Or, after
/// align_to_bytes(), each number as whole bytes, least significant byte first (EXI 7.1.9).
class bit_writer : public sticky_failure {
public:
    constexpr explicit bit_writer(std::span<std::uint8_t> out) : out_(out) {}

    constexpr void fail(errc code) { set(code, position_); }

    /// Fills up the current byte. From then on nothing shares a byte with anything else.
    constexpr void align_to_bytes() {
        position_ = (position_ + 7) / 8 * 8;
        aligned_ = true;
    }

    /// Fills up the current byte, but goes on as before.
    constexpr void skip_to_byte() { position_ = (position_ + 7) / 8 * 8; }

    constexpr void bits(std::uint32_t value, unsigned count) {
        if (!ok()) return;
        if (aligned_) {
            for (; count > 8; count -= 8, value >>= 8) packed(value & 0xff, 8);
            if (count > 0) packed(value, 8);
        } else {
            packed(value, count);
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
    constexpr std::size_t bits_written() const { return position_; }

private:
    constexpr void packed(std::uint32_t value, unsigned count) {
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

    std::span<std::uint8_t> out_;
    std::size_t position_ = 0;
    bool aligned_ = false;
};

class bit_reader : public sticky_failure {
public:
    constexpr explicit bit_reader(std::span<const std::uint8_t> in) : in_(in) {}

    constexpr void fail(errc code) { set(code, position_); }

    constexpr std::size_t remaining() const { return in_.size() * 8 - position_; }

    /// The bytes that nothing has been read from yet.
    constexpr std::span<const std::uint8_t> rest() const { return in_.subspan((position_ + 7) / 8); }

    constexpr std::size_t bytes_read() const { return (position_ + 7) / 8; }

    /// Goes on at that byte, which may be anywhere in the stream.
    constexpr void move_to(std::size_t byte) { position_ = byte * 8; }

    /// Like that of bit_writer. The bits that get skipped may have any value.
    constexpr void align_to_bytes() {
        position_ = (position_ + 7) / 8 * 8;
        aligned_ = true;
    }

    constexpr void skip_to_byte() { position_ = (position_ + 7) / 8 * 8; }

    /// Returns 0 after a failure.
    constexpr std::uint32_t bits(unsigned count) {
        if (!aligned_) return packed(count);
        std::uint32_t value = 0;
        for (unsigned shift = 0; shift < count; shift += 8) value |= packed(8) << shift;
        if (count < 32 && value >> count != 0) fail(errc::value_out_of_range);
        return ok() ? value : 0;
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
    constexpr std::uint32_t packed(unsigned count) {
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

    std::span<const std::uint8_t> in_;
    std::size_t position_ = 0;
    bool aligned_ = false;
};

}  // namespace mexido
