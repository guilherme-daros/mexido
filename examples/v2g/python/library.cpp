// A C interface that converts between EXI and JSON with the names of the XSD. The Python
// package loads it with ctypes, so it works with every Python version without a rebuild.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "v2g/iso20/ac.hpp"
#include "v2g/iso20/ac_grammar.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/iso20/dc_grammar.hpp"
#include "v2g/sap.hpp"
#include "v2g/sap_grammar.hpp"
#include "v2g/xmldsig.hpp"
#include "v2g/xmldsig_grammar.hpp"

namespace {

using namespace v2g;

constexpr std::size_t first_memory = std::size_t{1} << 16;
constexpr std::size_t memory_limit = std::size_t{1} << 28;

struct result {
    bool ok;
    std::string data;  // the output, or what went wrong
};

/// Calls `attempt` with ever larger buffers until it no longer runs out of space.
template <class T, class F>
result with_memory(F&& attempt) {
    for (std::size_t size = first_memory;; size *= 4) {
        std::vector<T> memory(size);
        result out{};
        if (attempt(std::span<T>(memory), out) || size >= memory_limit) return out;
    }
}

template <class Schema>
result encode_as(std::string_view json) {
    return with_memory<std::byte>([&](std::span<std::byte> storage, result& out) {
        mexido::arena arena(storage);
        const auto message = mexido::from_json<Schema>(json, arena);
        if (!message) {
            const auto [code, offset] = message.error();
            out = {false, "JSON: " + std::string(to_string(code)) + " at character " + std::to_string(offset)};
            return code != mexido::json_errc::arena_full;
        }
        out = with_memory<std::uint8_t>([&](std::span<std::uint8_t> buffer, result& encoded) {
            const auto size = std::visit(
                [&](const auto& m) {
                    if constexpr (requires { encode_fragment(m, buffer); }) {
                        return encode_fragment(m, buffer);
                    } else {
                        return encode(m, buffer);
                    }
                },
                *message);
            if (!size) {
                encoded = {false, "EXI: " + std::string(to_string(size.error().code)) + " at bit " +
                                      std::to_string(size.error().bit)};
                return size.error().code != mexido::errc::output_full;
            }
            encoded = {true, {reinterpret_cast<const char*>(buffer.data()), *size}};
            return true;
        });
        return true;
    });
}

template <class Schema, class Decode>
result decode_as(std::span<const std::uint8_t> in, Decode decode) {
    return with_memory<std::byte>([&](std::span<std::byte> storage, result& out) {
        mexido::arena arena(storage);
        const auto message = decode(in, arena);
        if (!message) {
            const auto [code, bit] = message.error();
            out = {false, "EXI: " + std::string(to_string(code)) + " at bit " + std::to_string(bit)};
            return code != mexido::errc::arena_full;
        }
        out = {true, mexido::to_json<Schema>(*message)};
        return true;
    });
}

result convert(std::string_view uri, std::string_view json) {
    // The name of the root decides between complete messages and fragments.
    std::vector<std::byte> scratch(json.size() + 1);
    mexido::arena arena(scratch);
    mexido::detail::json_reader reader(json, arena);
    reader.expect('{');
    const std::string_view root = reader.string();
    if (!reader.ok()) return {false, "JSON: not an object"};

    result out{false, "no element " + std::string(root) + " in namespace " + std::string(uri)};
    const auto attempt = [&]<class Schema>(Schema) {
        if (uri == Schema::uri && std::ranges::contains(Schema::root_names, root)) out = encode_as<Schema>(json);
    };
    attempt(sap::schema{});
    attempt(iso20::common::schema{});
    attempt(iso20::common::fragment{});
    attempt(iso20::dc::schema{});
    attempt(iso20::ac::schema{});
    attempt(xmldsig::fragment{});
    return out;
}

result convert(std::string_view uri, std::span<const std::uint8_t> in, bool fragment) {
    if (fragment) {
        if (uri == xmldsig::fragment::uri) return decode_as<xmldsig::fragment>(in, xmldsig::decode_fragment);
        if (uri == iso20::common::fragment::uri) {
            return decode_as<iso20::common::fragment>(in, iso20::common::decode_fragment);
        }
    } else {
        if (uri == sap::schema::uri) return decode_as<sap::schema>(in, sap::decode);
        if (uri == iso20::common::schema::uri) return decode_as<iso20::common::schema>(in, iso20::common::decode);
        if (uri == iso20::dc::schema::uri) return decode_as<iso20::dc::schema>(in, iso20::dc::decode);
        if (uri == iso20::ac::schema::uri) return decode_as<iso20::ac::schema>(in, iso20::ac::decode);
    }
    return {false, "unsupported namespace " + std::string(uri)};
}

/// Copies a result to the caller, who must release it with mexido_free.
template <class F>
int hand_over(void** out, std::size_t* size, F&& make) noexcept {
    *out = nullptr;
    *size = 0;
    try {
        const result r = make();
        *out = std::malloc(r.data.size() + 1);
        if (*out == nullptr) return 1;
        std::memcpy(*out, r.data.data(), r.data.size());
        *size = r.data.size();
        return r.ok ? 0 : 1;
    } catch (const std::exception&) {
        return 1;  // out of memory; *out stays null
    }
}

}  // namespace

extern "C" {

#define MEXIDO_API __attribute__((visibility("default")))

/// Both return 0 and the output, or 1 and an error message.
MEXIDO_API int mexido_encode(const char* uri, const char* json, std::size_t length, void** out, std::size_t* size) {
    return hand_over(out, size, [&] { return convert(uri, std::string_view(json, length)); });
}

MEXIDO_API int mexido_decode(const char* uri, const std::uint8_t* in, std::size_t length, int fragment, void** out,
                             std::size_t* size) {
    return hand_over(out, size, [&] { return convert(uri, std::span(in, length), fragment != 0); });
}

MEXIDO_API void mexido_free(void* p) { std::free(p); }

}  // extern "C"
