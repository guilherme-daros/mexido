#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>

namespace mexido {

/// Hands out memory from a buffer the caller owns. Decoded strings, binary values and
/// lists point into it, so the buffer must outlive the decoded message.
class arena {
public:
    /// constexpr, so that a static arena needs no code before main.
    constexpr explicit arena(std::span<std::byte> buffer) : buffer_(buffer) {}

    void reset() { used_ = 0; }
    std::size_t used() const { return used_; }

    /// The free space. Write into it, then commit() what was used.
    std::span<std::byte> tail() const { return buffer_.subspan(used_); }
    void commit(std::size_t count) { used_ += count; }

    /// Returns nullptr when the buffer is too small.
    void* allocate(std::size_t size, std::size_t alignment) {
        void* p = buffer_.data() + used_;
        std::size_t space = buffer_.size() - used_;
        if (std::align(alignment, size, p, space) == nullptr) return nullptr;
        used_ = buffer_.size() - space + size;
        return p;
    }

private:
    std::span<std::byte> buffer_;
    std::size_t used_ = 0;
};

/// A growing array inside an arena. Outgrown storage stays allocated until reset(), which
/// keeps the total below about twice the final size.
template <class T>
class list_builder {
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>);

public:
    explicit list_builder(arena& memory) : memory_(memory) {}

    /// Returns false when the arena is full.
    bool push(const T& value) {
        if (size_ == capacity_ && !grow()) return false;
        std::construct_at(data_ + size_, value);
        ++size_;
        return true;
    }

    std::span<const T> view() const { return {data_, size_}; }
    std::size_t size() const { return size_; }

private:
    bool grow() {
        const std::size_t wanted = capacity_ == 0 ? 4 : capacity_ * 2;
        if (wanted > std::numeric_limits<std::size_t>::max() / sizeof(T)) return false;
        auto* p = static_cast<T*>(memory_.allocate(wanted * sizeof(T), alignof(T)));
        if (p == nullptr) return false;
        std::uninitialized_copy_n(data_, size_, p);
        data_ = p;
        capacity_ = wanted;
        return true;
    }

    arena& memory_;
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

}  // namespace mexido
