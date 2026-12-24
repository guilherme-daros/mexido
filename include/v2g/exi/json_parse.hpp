#pragma once

// Reads the JSON that json.hpp writes. Members may come in any order. Schema limits are not
// checked here: the encoder does that. Strings, binary values and lists point into the arena.

#include <array>
#include <charconv>
#include <cstdint>
#include <expected>
#include <string_view>
#include <type_traits>
#include <variant>

#include "v2g/exi/arena.hpp"
#include "v2g/exi/grammar.hpp"

namespace v2g::exi {

enum class json_errc : std::uint8_t {
    none,
    syntax,         // not JSON, or JSON of the wrong kind for this member
    unknown_name,   // no such message, member or enumeration value
    duplicate,      // a member appears twice
    missing,        // a required member is absent
    bad_value,      // a number that does not fit, or malformed hex or base64
    arena_full,     // the caller's arena is too small
    trailing_data,  // something follows the message
};

constexpr std::string_view to_string(json_errc e) {
    constexpr std::array<std::string_view, 8> names{"none",    "syntax",    "unknown_name", "duplicate",
                                                    "missing", "bad_value", "arena_full",   "trailing_data"};
    const auto i = static_cast<std::size_t>(e);
    return i < names.size() ? names[i] : "?";
}

struct json_failure {
    json_errc code{};
    std::size_t offset{};  // byte in the text where the problem was noticed
};

namespace detail {

/// After a failure nothing more is consumed, so callers check ok() in loops and at the end.
class json_reader {
public:
    json_reader(std::string_view text, arena& storage) : memory(storage), text_(text) {}

    arena& memory;

    bool ok() const { return failure_.code == json_errc::none; }
    const json_failure& error() const { return failure_; }
    void fail(json_errc code) {
        if (ok()) failure_ = {code, at_};
    }

    /// Skips white space and returns the next character, or 0 at the end.
    char peek() {
        while (at_ < text_.size() && std::string_view(" \t\r\n").contains(text_[at_])) ++at_;
        return ok() && at_ < text_.size() ? text_[at_] : '\0';
    }
    bool take(char c) {
        if (peek() != c || !ok()) return false;
        ++at_;
        return true;
    }
    void expect(char c) {
        if (!take(c)) fail(json_errc::syntax);
    }
    bool take_word(std::string_view word) {
        peek();
        if (!ok() || !text_.substr(at_).starts_with(word)) return false;
        at_ += word.size();
        return true;
    }

    /// The characters of an integer. Fractions and exponents are not integers.
    std::string_view number() {
        peek();
        const std::size_t start = at_;
        if (at_ < text_.size() && text_[at_] == '-') ++at_;
        const std::size_t digits = at_;
        while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9') ++at_;
        const bool leading_zero = at_ - digits > 1 && text_[digits] == '0';
        const bool fraction = at_ < text_.size() && std::string_view(".eE").contains(text_[at_]);
        if (at_ == digits || leading_zero || fraction) fail(json_errc::syntax);
        return ok() ? text_.substr(start, at_ - start) : std::string_view{};
    }

    /// A string with its escapes resolved, stored in the arena.
    std::string_view string() {
        expect('"');
        const std::span<std::byte> free = memory.tail();
        std::size_t size = 0;
        const auto put = [&](std::uint32_t b) {
            if (size == free.size()) return fail(json_errc::arena_full);
            free[size++] = static_cast<std::byte>(b);
        };
        while (ok()) {
            if (at_ == text_.size() || static_cast<unsigned char>(text_[at_]) < 0x20) {
                fail(json_errc::syntax);
                break;
            }
            const char c = text_[at_++];
            if (c == '"') {
                memory.commit(size);
                return {reinterpret_cast<const char*>(free.data()), size};
            }
            if (c != '\\') {
                put(static_cast<unsigned char>(c));
                continue;
            }
            const std::uint32_t e = escape();
            if (!ok()) break;
            const unsigned count = e < 0x80 ? 1 : e < 0x800 ? 2 : e < 0x10000 ? 3 : 4;
            constexpr std::uint32_t lead[]{0, 0, 0xc0, 0xe0, 0xf0};
            for (unsigned k = 0; k < count; ++k) {
                const std::uint32_t part = e >> (6 * (count - 1 - k));
                put(k == 0 ? part | lead[count] : (part & 0x3f) | 0x80);
            }
        }
        return {};
    }

private:
    std::uint32_t escape() {
        const char c = at_ < text_.size() ? text_[at_++] : '\0';
        switch (c) {
            case '"': case '\\': case '/': return static_cast<unsigned char>(c);
            case 'b': return '\b';
            case 'f': return '\f';
            case 'n': return '\n';
            case 'r': return '\r';
            case 't': return '\t';
            case 'u': break;
            default: fail(json_errc::syntax); return 0;
        }
        const std::uint32_t high = hex4();
        if (high < 0xd800 || high > 0xdfff) return high;
        if (high > 0xdbff || !text_.substr(at_).starts_with("\\u")) {
            fail(json_errc::syntax);  // half of a surrogate pair
            return 0;
        }
        at_ += 2;
        const std::uint32_t low = hex4();
        if (low < 0xdc00 || low > 0xdfff) fail(json_errc::syntax);
        return 0x10000 + ((high - 0xd800) << 10) + (low - 0xdc00);
    }

    std::uint32_t hex4() {
        std::uint32_t value = 0;
        const std::string_view digits = text_.substr(at_, 4);
        const auto end = std::from_chars(digits.data(), digits.data() + digits.size(), value, 16);
        if (digits.size() != 4 || end.ptr != digits.data() + 4) fail(json_errc::syntax);
        at_ += digits.size();
        return value;
    }

    std::string_view text_;
    std::size_t at_ = 0;
    json_failure failure_{};
};

template <class T>
void json_read_struct(json_reader& r, T& out);

/// Turns hex or base64 into bytes, in place: the result is never longer than the text.
inline bytes json_binary_value(json_reader& r, text form) {
    const std::string_view in = r.string();
    auto* out = reinterpret_cast<std::uint8_t*>(const_cast<char*>(in.data()));  // our own arena
    const auto digit = [&](char c) -> std::uint32_t {
        const std::uint32_t letter = static_cast<std::uint32_t>(c | 0x20) - 'a';
        if (form == text::hex) {
            if (c >= '0' && c <= '9') return static_cast<std::uint32_t>(c - '0');
            return letter < 6 ? letter + 10 : 256;
        }
        if (c >= '0' && c <= '9') return static_cast<std::uint32_t>(c - '0') + 52;
        if (letter < 26) return letter + (c & 0x20 ? 26 : 0);
        return c == '+' ? 62 : c == '/' ? 63 : 256;
    };
    const unsigned width = form == text::hex ? 4 : 6;
    std::string_view digits = in;
    if (form == text::base64) {
        for (int i = 0; i < 2 && digits.ends_with('='); ++i) digits.remove_suffix(1);
    }
    std::size_t size = 0;
    std::uint32_t pending = 0;
    unsigned count = 0;
    bool good = in.size() % (form == text::hex ? 2 : 4) == 0;
    for (const char c : digits) {
        const std::uint32_t d = digit(c);
        good = good && d < 256;
        pending = pending << width | (d & 63);
        count += width;
        if (count >= 8) {
            count -= 8;
            out[size++] = static_cast<std::uint8_t>(pending >> count);
            pending &= (1u << count) - 1;
        }
    }
    if (!good || pending != 0) r.fail(json_errc::bad_value);
    return r.ok() ? bytes{out, size} : bytes{};
}

inline big_integer json_big_integer_value(json_reader& r) {
    std::string_view digits = r.number();
    const bool negative = digits.starts_with('-');
    if (negative) digits.remove_prefix(1);
    // Grows from the end of a block that is large enough: a decimal digit needs under 4 bits.
    const std::size_t capacity = digits.size() / 2 + 1;
    auto* block = static_cast<std::uint8_t*>(r.memory.allocate(capacity, 1));
    if (block == nullptr) r.fail(json_errc::arena_full);
    if (!r.ok()) return {};
    std::size_t first = capacity;
    for (const char c : digits) {
        std::uint32_t carry = static_cast<std::uint32_t>(c - '0');
        for (std::size_t i = capacity; i > first || carry != 0;) {
            --i;
            const std::uint32_t v = (i < first ? 0 : block[i] * 10u) + carry;
            block[i] = static_cast<std::uint8_t>(v);
            carry = v >> 8;
            first = i < first ? i : first;
        }
    }
    return {{block + first, capacity - first}, negative && first != capacity};
}

template <class T, class Codec>
void json_read_value(json_reader& r, T& out, Codec) {
    if constexpr (std::is_same_v<Codec, structure>) {
        json_read_struct(r, out);
    } else if constexpr (std::is_same_v<T, bool>) {
        out = r.take_word("true");
        if (!out && !r.take_word("false")) r.fail(json_errc::syntax);
    } else if constexpr (std::is_enum_v<T>) {
        const std::string_view name = r.string();
        std::size_t i = 0;
        while (to_string(static_cast<T>(i)) != name && to_string(static_cast<T>(i)) != "?") ++i;
        if (to_string(static_cast<T>(i)) == "?") r.fail(json_errc::unknown_name);
        out = static_cast<T>(i);
    } else if constexpr (std::is_integral_v<T>) {
        const std::string_view digits = r.number();
        const auto end = std::from_chars(digits.data(), digits.data() + digits.size(), out);
        if (end.ec != std::errc{} || end.ptr != digits.data() + digits.size()) r.fail(json_errc::bad_value);
    } else if constexpr (std::is_same_v<T, std::string_view>) {
        out = r.string();
    } else if constexpr (std::is_same_v<T, big_integer>) {
        out = json_big_integer_value(r);
    } else {
        const bytes value = json_binary_value(r, Codec::form);
        if constexpr (std::is_same_v<T, bytes>) {
            out = value;
        } else {
            if (value.size() != out.size()) return r.fail(json_errc::bad_value);
            for (std::size_t i = 0; i < out.size(); ++i) out[i] = value[i];
        }
    }
}

template <class T, class Codec>
void json_read_value(json_reader& r, T& out, direct<Codec>) {
    json_read_value(r, out, Codec{});
}

template <std::size_t I, class T>
void json_read_field(json_reader& r, T& out) {
    using F = typename grammar<T>::fields::template at<I>;
    using value_type = occurrence_t<T, F>;
    auto& member = out.*F::member;
    if constexpr (std::is_same_v<typename F::shape, required>) {
        json_read_value(r, member, typename F::codec{});
    } else if constexpr (std::is_same_v<typename F::shape, optional>) {
        json_read_value(r, member.emplace(), typename F::codec{});
    } else {
        list_builder<value_type> items(r.memory);
        r.expect('[');
        if (r.take(']')) return;
        do {
            value_type item{};
            json_read_value(r, item, typename F::codec{});
            if (r.ok() && !items.push(item)) r.fail(json_errc::arena_full);
        } while (r.take(','));
        r.expect(']');
        member = items.view();
    }
}

template <class T>
void json_read_struct(json_reader& r, T& out) {
    using G = grammar<T>;
    std::array<bool, G::fields::size> seen{};
    r.expect('{');
    if (!r.take('}')) {
        do {
            const std::string_view name = r.string();
            r.expect(':');
            std::size_t index = 0;
            while (index < G::names.size() && G::names[index] != name) ++index;
            if (index == seen.size()) return r.fail(json_errc::unknown_name);
            if (!r.ok()) return;
            if (seen[index]) return r.fail(json_errc::duplicate);
            seen[index] = true;
            visit_field<T>(index, [&]<std::size_t I> { json_read_field<I>(r, out); });
        } while (r.take(','));
        r.expect('}');
    }
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        const bool complete =
            ((seen[I] || !std::is_same_v<typename G::fields::template at<I>::shape, required>) && ...);
        if (!complete) r.fail(json_errc::missing);
    }(std::make_index_sequence<G::fields::size>{});
}

}  // namespace detail

/// Reads {"MessageName": {...}}. Names are those of the XSD.
template <class Schema>
std::expected<typename Schema::message, json_failure> from_json(std::string_view text, arena& memory) {
    using message = typename Schema::message;
    detail::json_reader r(text, memory);
    r.expect('{');
    const std::string_view name = r.string();
    r.expect(':');
    message out;
    bool known = false;
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (void)((r.ok() && name == Schema::root_names[I] &&
                (detail::json_read_struct(r, out.template emplace<I>()), known = true)) ||
               ...);
    }(std::make_index_sequence<std::variant_size_v<message>>{});
    if (!known) r.fail(json_errc::unknown_name);
    r.expect('}');
    if (r.ok() && r.peek() != '\0') r.fail(json_errc::trailing_data);
    if (!r.ok()) return std::unexpected(r.error());
    return out;
}

}  // namespace v2g::exi
