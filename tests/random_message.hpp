#pragma once

// Builds random valid messages by walking the generated grammar tables, so new messages
// are covered as soon as they are generated.

#include <random>

#include "v2g/exi/codec.hpp"

namespace v2g::testing {

struct source {
    std::mt19937_64 engine;
    exi::arena& memory;

    std::uint64_t below(std::uint64_t n) { return engine() % n; }
};

template <class T>
void random_struct(source& s, T& out);

template <class T>
T random_integer(source& s, T min, T max) {
    if (s.below(8) == 0) return min;
    if (s.below(8) == 0) return max;
    const std::uint64_t span = static_cast<std::uint64_t>(max) - static_cast<std::uint64_t>(min);
    // Shifting makes every encoded length likely, not only the longest ones.
    const std::uint64_t raw = s.engine() >> s.below(64);
    return static_cast<T>(static_cast<std::uint64_t>(min) + (span == ~0ull ? raw : raw % (span + 1)));
}

template <class T>
void random_value(source& s, T& out, exi::structure) { random_struct(s, out); }
inline void random_value(source& s, bool& out, exi::boolean) { out = s.below(2) != 0; }
template <class T, std::uint32_t N, unsigned B>
void random_value(source& s, T& out, exi::enumeration<N, B>) { out = static_cast<T>(s.below(N)); }
template <class T, std::int64_t Lo, std::int64_t Hi, unsigned B>
void random_value(source& s, T& out, exi::ranged<Lo, Hi, B>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}
template <class T, std::uint64_t Lo, std::uint64_t Hi>
void random_value(source& s, T& out, exi::uinteger<Lo, Hi>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}
template <class T, std::int64_t Lo, std::int64_t Hi>
void random_value(source& s, T& out, exi::integer<Lo, Hi>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}

inline std::size_t random_length(source& s, std::uint32_t min, std::uint32_t max) {
    const std::uint32_t top = std::min(max, min + 300);
    if (s.below(10) == 0) return top;
    return min + s.below(std::min<std::uint64_t>(top - min, 24) + 1);
}

template <std::uint32_t Min, std::uint32_t Max>
void random_value(source& s, std::string_view& out, exi::string<Min, Max>) {
    // One to four UTF-8 bytes per character, and characters JSON must escape.
    static constexpr std::string_view pool[]{"a", "Z", "0", "*", ":", "\"", "\\", "<", "&",
                                             "\u00e9", "\u07ff", "\u20ac", "\uffe5", "\U0001f50c"};
    exi::list_builder<char> text(s.memory);
    for (std::size_t n = random_length(s, Min, Max); n > 0; --n) {
        for (const char c : pool[s.below(std::size(pool))]) text.push(c);
    }
    out = {text.view().data(), text.size()};
}

template <class T, exi::text X, std::uint32_t Min, std::uint32_t Max>
void random_value(source& s, T& out, exi::binary<X, Min, Max>) {
    if constexpr (std::is_same_v<T, exi::bytes>) {
        exi::list_builder<std::uint8_t> data(s.memory);
        for (std::size_t n = random_length(s, Min, Max); n > 0; --n) {
            data.push(static_cast<std::uint8_t>(s.engine()));
        }
        out = data.view();
    } else {
        for (auto& b : out) b = static_cast<std::uint8_t>(s.engine());
    }
}

template <class T>
void random_struct(source& s, T& out) {
    using G = exi::grammar<T>;
    std::uint16_t current = 0;
    const auto choose = [&] {
        for (;;) {
            const exi::state& at = G::states[current];
            const std::int16_t symbol = G::symbols[at.first + s.below(at.count)];
            if (symbol != exi::opaque_element) return symbol;
        }
    };
    std::int16_t symbol = choose();
    while (symbol != exi::end_element) {
        exi::visit_field<T>(static_cast<std::size_t>(symbol), [&]<std::size_t I> {
            using F = typename G::fields::template at<I>;
            using value_type = exi::occurrence_t<T, F>;
            auto& member = out.*F::member;
            if constexpr (std::is_same_v<typename F::shape, exi::list>) {
                exi::list_builder<value_type> items(s.memory);
                const std::size_t wanted = random_length(s, 1, G::occurrences[I].max);
                do {
                    value_type item{};
                    random_value(s, item, typename F::codec{});
                    items.push(item);
                    current = G::occurrences[I].next(static_cast<std::uint32_t>(items.size()));
                    symbol = items.size() < wanted ? symbol : choose();
                } while (symbol == static_cast<std::int16_t>(I) &&
                         items.size() < G::occurrences[I].max);
                member = items.view();
            } else {
                if constexpr (std::is_same_v<typename F::shape, exi::optional>) {
                    random_value(s, member.emplace(), typename F::codec{});
                } else {
                    random_value(s, member, typename F::codec{});
                }
                current = G::occurrences[I].next(1);
                symbol = choose();
            }
        });
    }
}

template <class Schema>
typename Schema::message random_message(source& s) {
    typename Schema::message out;
    const std::size_t index = s.below(std::variant_size_v<typename Schema::message>);
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (void)((index == I && (random_struct(s, out.template emplace<I>()), true)) || ...);
    }(std::make_index_sequence<std::variant_size_v<typename Schema::message>>{});
    return out;
}

template <class Schema>
auto encode_any(const typename Schema::message& message, std::span<std::uint8_t> out) {
    return std::visit([&](const auto& m) { return exi::encode<Schema>(m, out); }, message);
}

}  // namespace v2g::testing
