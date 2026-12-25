#pragma once

// EXI compression (EXI 9) puts the values behind the structure of a block, grouped by the element
// or attribute that they belong to.

#include <cstddef>
#include <map>
#include <utility>
#include <vector>

#include "schema/xsd.hpp"

namespace mexido {

/// The values of a block. `T` is what is known about a value that is not written or read yet.
template <class T>
class value_channels {
public:
    struct channel {
        schema::qname name;
        std::vector<T> values{};
    };

    void add(const schema::qname& name, T value) {
        const auto [at, is_new] = numbers_.try_emplace(name, channels_.size());
        if (is_new) channels_.push_back({name});
        channels_[at->second].values.push_back(std::move(value));
        ++count_;
    }

    std::size_t count() const { return count_; }

    /// Whether the structure has a compressed stream of its own.
    bool is_split() const { return count_ > few; }

    /// The channels of each compressed stream. If the block is not split, there is only one, which
    /// starts with the structure.
    std::vector<std::vector<const channel*>> streams() const {
        std::vector<std::vector<const channel*>> out(1);
        for (const auto& c : channels_) {
            if (!is_split() || c.values.size() <= few) out[0].push_back(&c);
        }
        for (const auto& c : channels_) {
            if (is_split() && c.values.size() > few) out.push_back({&c});
        }
        return out;
    }

private:
    static constexpr std::size_t few = 100;

    std::vector<channel> channels_{};
    std::map<schema::qname, std::size_t> numbers_{};
    std::size_t count_ = 0;
};

}  // namespace mexido
