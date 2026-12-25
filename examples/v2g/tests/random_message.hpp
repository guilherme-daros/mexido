#pragma once

// Builds random valid messages by walking the generated grammar tables, so new messages
// are covered as soon as they are generated.

#include <algorithm>
#include <cstdlib>
#include <random>

#include "library.hpp"
#include "mexido/engine/grammar.hpp"
#include "v2g/iso20/ac_grammar.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"
#include "v2g/iso20/dc_grammar.hpp"
#include "v2g/sap_grammar.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace v2g::testing {

struct source {
    std::mt19937_64 engine;
    mexido::arena& memory;
    bool ascii = false;  // plain text only, for codecs that support nothing else
    unsigned depth = 0;  // nesting of the struct being filled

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
void random_value(source& s, T& out, mexido::structure) { random_struct(s, out); }
inline void random_value(source& s, bool& out, mexido::boolean) { out = s.below(2) != 0; }
template <class T, std::uint32_t N, unsigned B>
void random_value(source& s, T& out, mexido::enumeration<N, B>) { out = static_cast<T>(s.below(N)); }
template <class T, std::int64_t Lo, std::int64_t Hi, unsigned B>
void random_value(source& s, T& out, mexido::ranged<Lo, Hi, B>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}
template <class T, std::uint64_t Lo, std::uint64_t Hi>
void random_value(source& s, T& out, mexido::uinteger<Lo, Hi>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}
template <class T, std::int64_t Lo, std::int64_t Hi>
void random_value(source& s, T& out, mexido::integer<Lo, Hi>) {
    out = random_integer<T>(s, static_cast<T>(Lo), static_cast<T>(Hi));
}

inline std::size_t random_length(source& s, std::uint32_t min, std::uint32_t max) {
    const std::uint32_t top = std::min(max, min + 300);
    if (s.below(10) == 0) return top;
    return min + s.below(std::min<std::uint64_t>(top - min, 24) + 1);
}

template <class T>
void push(mexido::list_builder<T>& list, const T& item) {
    if (!list.push(item)) {
        std::fputs("random message does not fit the arena\n", stderr);
        std::abort();
    }
}

/// Deeply nested lists stay short, or a few messages would take all the time.
inline std::size_t random_count(source& s, std::uint32_t max) {
    if (s.depth <= 3) return random_length(s, 1, max);
    return max <= 10 && s.below(10) == 0 ? max : 1 + s.below(std::min(max, 3u));
}

inline void random_value(source& s, mexido::big_integer& out, mexido::unbounded_integer) {
    mexido::list_builder<std::uint8_t> data(s.memory);
    for (std::size_t n = s.below(24); n > 0; --n) {
        // Zeros and ones make carries and borrows likely.
        const std::uint64_t r = s.engine();
        const auto b = static_cast<std::uint8_t>(r % 4 == 0 ? 0 : r % 4 == 1 ? 0xff : r >> 8);
        push(data, data.size() == 0 && b == 0 ? std::uint8_t{1} : b);
    }
    out = {data.view(), data.size() != 0 && s.below(4) == 0};
}

template <std::uint32_t Min, std::uint32_t Max>
void random_value(source& s, std::string_view& out, mexido::string<Min, Max>) {
    // One to four UTF-8 bytes per character, and characters JSON must escape.
    static constexpr std::string_view pool[]{"a", "Z", "0", "*", ":", "\"", "\\", "<", "&",
                                             "\u00e9", "\u07ff", "\u20ac", "\uffe5", "\U0001f50c"};
    mexido::list_builder<char> text(s.memory);
    for (std::size_t n = random_length(s, Min, Max); n > 0; --n) {
        for (const char c : pool[s.below(s.ascii ? 9 : std::size(pool))]) push(text, c);
    }
    out = {text.view().data(), text.size()};
}

template <class T, mexido::text X, std::uint32_t Min, std::uint32_t Max>
void random_value(source& s, T& out, mexido::binary<X, Min, Max>) {
    if constexpr (std::is_same_v<T, mexido::bytes>) {
        mexido::list_builder<std::uint8_t> data(s.memory);
        for (std::size_t n = random_length(s, Min, Max); n > 0; --n) {
            push(data, static_cast<std::uint8_t>(s.engine()));
        }
        out = data.view();
    } else {
        for (auto& b : out) b = static_cast<std::uint8_t>(s.engine());
    }
}

template <class T, class Codec>
void random_value(source& s, T& out, mexido::direct<Codec>) {
    random_value(s, out, Codec{});
}

template <class T>
void random_struct(source& s, T& out) {
    using G = mexido::grammar<T>;
    ++s.depth;
    std::uint16_t current = 0;
    const auto choose = [&] {
        for (;;) {
            const mexido::state& at = G::states[current];
            const std::int16_t symbol = G::symbols[at.first + s.below(at.count)];
            if (symbol != mexido::opaque_element) return symbol;
        }
    };
    std::int16_t symbol = choose();
    while (symbol != mexido::end_element) {
        mexido::visit_field<T>(static_cast<std::size_t>(symbol), [&]<std::size_t I> {
            using F = typename G::fields::template at<I>;
            using value_type = mexido::occurrence_t<T, F>;
            auto& member = out.*F::member;
            if constexpr (std::is_same_v<typename F::shape, mexido::list>) {
                mexido::list_builder<value_type> items(s.memory);
                const std::size_t wanted = random_count(s, G::occurrences[I].max);
                do {
                    value_type item{};
                    random_value(s, item, typename F::codec{});
                    push(items, item);
                    current = G::occurrences[I].next(static_cast<std::uint32_t>(items.size()));
                    symbol = items.size() < wanted ? symbol : choose();
                } while (symbol == static_cast<std::int16_t>(I) &&
                         items.size() < G::occurrences[I].max);
                member = items.view();
            } else {
                if constexpr (std::is_same_v<typename F::shape, mexido::optional>) {
                    random_value(s, member.emplace(), typename F::codec{});
                } else {
                    random_value(s, member, typename F::codec{});
                }
                current = G::occurrences[I].next(1);
                symbol = choose();
            }
        });
    }
    --s.depth;
}

template <class Schema>
typename Schema::message random_message(source& s) {
    typename Schema::message out;
    s.depth = is_fragment<Schema> ? 2 : 0;  // a fragment is a part from deep inside a message
    const std::size_t index = s.below(std::variant_size_v<typename Schema::message>);
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (void)((index == I && (random_struct(s, out.template emplace<I>()), true)) || ...);
    }(std::make_index_sequence<std::variant_size_v<typename Schema::message>>{});
    return out;
}

}  // namespace v2g::testing
