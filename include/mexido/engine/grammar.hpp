#pragma once

// The vocabulary used by generated grammar tables. Nothing here has behaviour: codec.hpp
// interprets these descriptions.

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "mexido/engine/types.hpp"

namespace mexido {

// --- how a value is encoded --------------------------------------------------

struct structure {};  // a nested complex type
struct nested {};     // the same, for a type that may contain itself
struct boolean {};
struct patterned_boolean {};  // with a pattern, EXI tells "1" from "true"; we write the latter

template <std::uint32_t Count, unsigned Bits>
struct enumeration {};

/// Integers with at most 4096 possible values: an n-bit offset from Min.
template <std::int64_t Min, std::int64_t Max, unsigned Bits>
struct ranged {};

template <std::uint64_t Min, std::uint64_t Max>
struct uinteger {};

template <std::int64_t Min, std::int64_t Max>
struct integer {};

/// xs:integer, held in a big_integer.
struct unbounded_integer {};
/// xs:nonNegativeInteger or xs:positiveInteger, likewise.
template <std::uint32_t Min>
struct unbounded_uinteger {};

struct decimal_number {};
struct floating_number {};

/// Which parts a date_time has.
enum class date_form : std::uint8_t { date_time, date, time, year, year_month, month, month_day, day };
template <date_form Form>
struct date_value {};

/// Lengths count Unicode characters, not bytes.
template <std::uint32_t MinLength, std::uint32_t MaxLength>
struct string {};

/// Characters in the order of their code points. Written as a literal.
template <std::size_t Size>
struct characters {
    consteval characters(const char16_t (&text)[Size]) {  // NOLINT: implicit on purpose
        for (std::size_t i = 0; i < Size; ++i) list[i] = text[i];
    }
    constexpr std::span<const char16_t> view() const { return {list, Size - 1}; }
    char16_t list[Size]{};
};

/// A string whose pattern only allows a few characters, which take fewer bits then.
template <std::uint32_t MinLength, std::uint32_t MaxLength, characters Allowed>
struct restricted_string {};

/// xs:list: std::span<const T>.
template <class Item, std::uint32_t MinLength, std::uint32_t MaxLength>
struct items {};

/// xs:hexBinary and xs:base64Binary are the same in EXI and differ only as text.
enum class text : std::uint8_t { hex, base64 };

template <text Text, std::uint32_t MinLength, std::uint32_t MaxLength>
struct binary {
    static constexpr text form = Text;
};

/// An attribute, the text of an element that has attributes, or in strict EXI any simple content:
/// the value follows the event code directly, without events of its own.
template <class Codec>
struct direct {};

/// Strict EXI, simple content whose type xsi:type could replace: one bit says that it does not.
template <class Codec>
struct replaceable {};

/// An element that may be nillable. `Attributes` is how many its type has.
template <class Codec, std::uint32_t Attributes>
struct or_nil {};

/// The same in strict EXI. `Replaceable`: xsi:type could be there too.
template <class Codec, std::uint32_t Attributes, bool Replaceable>
struct strict_or_nil {};

// --- how often an element appears --------------------------------------------

struct required {};  // T
struct optional {};  // std::optional<T>
struct list {};      // std::span<const T>
struct pointer {};   // const T*, or null if absent: for a type that contains itself

template <auto Member, class Shape, class Codec>
struct field {
    static constexpr auto member = Member;
    using shape = Shape;
    using codec = Codec;
};

template <class... Fields>
struct field_list {
    static constexpr std::size_t size = sizeof...(Fields);
    template <std::size_t I>
    using at = std::tuple_element_t<I, std::tuple<Fields...>>;
};

// --- grammar tables ----------------------------------------------------------

/// The state to enter after an occurrence, depending on how many there have been.
struct occurs {
    std::uint32_t min;
    std::uint32_t max;
    std::uint16_t again;  // fewer than min
    std::uint16_t more;   // may repeat
    std::uint16_t done;   // max reached

    constexpr std::uint16_t next(std::uint32_t count) const {
        return count < min ? again : count < max ? more : done;
    }
};

/// Event code n selects symbols[first + n]. Code `count` starts undeclared content.
struct state {
    std::uint8_t bits;
    std::uint8_t count;
    std::uint16_t first;
};

/// The same for tables that have more events than fit there.
struct wide_state {
    std::uint8_t bits;
    std::uint16_t count;
    std::uint32_t first;
};

// Symbols are field indices, or one of these.
inline constexpr std::int16_t end_element = -1;
inline constexpr std::int16_t opaque_element = -2;

/// For compression, `channels` has the element or attribute that the values of each field belong to, as
/// a number, or this: the text of an element belongs to the element that it is in.
inline constexpr std::uint16_t own_channel = 0xffff;

/// Specialised by the generated headers for every struct. In strict EXI, `first` is the state to
/// start with, and `first_if_nillable` the one for elements that may have xsi:nil.
template <class T>
struct grammar;

template <class T>
struct element_of { using type = T; };
template <class T>
struct element_of<std::optional<T>> { using type = T; };
template <class T>
struct element_of<std::span<const T>> { using type = T; };
template <class T>
struct element_of<const T*> { using type = T; };

/// The C++ type of a single occurrence of field F in T.
template <class T, class F>
using occurrence_t = typename std::conditional_t<
    std::is_same_v<typename F::shape, required>,
    std::type_identity<std::remove_cvref_t<decltype(std::declval<T&>().*F::member)>>,
    element_of<std::remove_cvref_t<decltype(std::declval<T&>().*F::member)>>>::type;

/// Compilers limit how long a fold expression can be. Large types take several.
inline constexpr std::size_t longest_fold = 128;

/// Calls f.template operator()<I>() for the field with run-time index `index`, from First to Last - 1.
template <std::size_t First, std::size_t Last, class F>
constexpr void visit_index(std::size_t index, F&& f) {
    if constexpr (Last - First > longest_fold) {
        constexpr std::size_t middle = First + (Last - First) / 2;
        if (index < middle) return visit_index<First, middle>(index, f);
        visit_index<middle, Last>(index, f);
    } else {
        [&]<std::size_t... I>(std::index_sequence<I...>) {
            (void)((index == First + I && (f.template operator()<First + I>(), true)) || ...);
        }(std::make_index_sequence<Last - First>{});
    }
}

template <class T, class F>
constexpr void visit_field(std::size_t index, F&& f) {
    visit_index<0, grammar<T>::fields::size>(index, f);
}

}  // namespace mexido
