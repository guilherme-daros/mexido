#include <array>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#include "check.hpp"
#include "random_message.hpp"
#include "v2g/exi/json.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/sap.hpp"

using namespace v2g;
using exi::errc;

namespace {

std::array<std::byte, 1 << 16> storage;
std::array<std::uint8_t, 1 << 14> buffer;

template <class Schema, class M>
std::string encoded(const M& m) {
    const auto size = exi::encode<Schema>(m, buffer);
    return size ? to_hex(std::span(buffer).first(*size)) : std::string(to_string(size.error().code));
}

template <class Schema>
errc decode_error(std::string_view hex, std::size_t memory = storage.size()) {
    exi::arena arena{std::span(storage).first(memory)};
    const auto result = exi::decode<Schema>(from_hex(hex), arena);
    return result ? errc::none : result.error().code;
}

// Expected bytes in this function came from the Java codec.
void test_known_messages() {
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolRes{
              .response_code = sap::ResponseCode::OK_SuccessfulNegotiation, .schema_id = 1}) ==
          "80400040");

    const std::array protocols{sap::AppProtocol{"urn:x", 1, 0, 1, 1}, sap::AppProtocol{"urn:x", 1, 0, 2, 2}};
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolReq{std::span(protocols).first(1)}) ==
          "80003bab9371d3c0010000040040");
    // The repeated string must be written out again, not as a string table hit.
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolReq{protocols}) ==
          "80003bab9371d3c0010000040000775726e3a780020000100880");

    // These two came from EXIficient itself, fed with XML: the JSON layer of the Java codec
    // cannot express an absent SchemaID.
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolRes{
              .response_code = sap::ResponseCode::OK_SuccessfulNegotiation, .schema_id = {}}) == "804080");
    const sap::AppProtocol nameless{"", 1, 0, 1, 1};
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolReq{std::span(&nameless, 1)}) == "8008004000010010");
    // The same empty string as a character event of length 0: not canonical, but legal.
    CHECK(decode_error<iso20::common::schema>("808c04471c24da048008000bbd9b8b7d90620100") == errc::none);

    const iso20::common::SessionSetupReq req{
        .header = {.session_id = {}, .time_stamp = 1'700'000'000}, .evccid = "ABC"};
    CHECK(encoded<iso20::common::schema>(req) == "808c040000000000000000080e2cfaa06202a0a12180");

    exi::arena arena(storage);
    const auto back = exi::decode<iso20::common::schema>(
        from_hex("808c040000000000000000080e2cfaa06202a0a12180"), arena);
    CHECK(back.has_value());
    const auto* decoded = back ? std::get_if<iso20::common::SessionSetupReq>(&*back) : nullptr;
    CHECK(decoded != nullptr && decoded->evccid == "ABC" &&
          decoded->header.time_stamp == 1'700'000'000);
}

template <class Schema>
void check_vector(const std::string& json, const std::string& hex) {
    exi::arena arena(storage);
    const auto message = exi::decode<Schema>(from_hex(hex), arena);
    CHECK(message.has_value());
    if (!message) return;
    CHECK(exi::to_json<Schema>(*message) == json);
    const auto size = testing::encode_any<Schema>(*message, buffer);
    CHECK(size && to_hex(std::span(buffer).first(*size)) == hex);
}

void test_java_vectors(const char* path) {
    std::ifstream file(path);
    int count = 0;
    for (std::string line; std::getline(file, line); ++count) {
        const auto a = line.find('\t'), b = line.rfind('\t');
        const std::string uri = line.substr(0, a), json = line.substr(a + 1, b - a - 1);
        const std::string hex = line.substr(b + 1);
        if (uri == sap::schema::uri) {
            check_vector<sap::schema>(json, hex);
        } else {
            CHECK(uri == iso20::common::schema::uri);
            check_vector<iso20::common::schema>(json, hex);
        }
    }
    CHECK(count >= 100);
    std::printf("%d Java vectors checked\n", count);
}

void test_encode_errors() {
    using sap::AppProtocol, sap::SupportedAppProtocolReq;
    const auto one = [](AppProtocol p) {
        return encoded<sap::schema>(SupportedAppProtocolReq{std::span<const AppProtocol>(&p, 1)});
    };
    CHECK(encoded<sap::schema>(SupportedAppProtocolReq{}) == "invalid_content");
    const std::vector<AppProtocol> many(21, AppProtocol{"u", 1, 0, 1, 1});
    CHECK(encoded<sap::schema>(SupportedAppProtocolReq{std::span(many).first(20)}).starts_with("80"));
    CHECK(encoded<sap::schema>(SupportedAppProtocolReq{many}) == "invalid_content");
    CHECK(one({"u", 1, 0, 1, 0}) == "value_out_of_range");
    CHECK(one({"u", 1, 0, 1, 21}) == "value_out_of_range");
    const std::string text(101, 'x');
    CHECK(one({std::string_view(text).substr(1), 1, 0, 1, 1}).starts_with("80"));
    CHECK(one({text, 1, 0, 1, 1}) == "length_out_of_range");
    for (const char* bad : {"\x80", "\xc0\x80", "\xe2\x82", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xff"}) {
        CHECK(one({bad, 1, 0, 1, 1}) == "invalid_utf8");
    }
    CHECK(encoded<sap::schema>(sap::SupportedAppProtocolRes{static_cast<sap::ResponseCode>(3), {}}) ==
          "value_out_of_range");

    const sap::SupportedAppProtocolRes res{sap::ResponseCode::OK_SuccessfulNegotiation, 1};
    for (std::size_t size = 0; size < 4; ++size) {
        const auto result = exi::encode<sap::schema>(res, std::span(buffer).first(size));
        CHECK(!result && result.error().code == errc::output_full);
    }
}

void test_decode_errors() {
    using S = sap::schema;
    CHECK(decode_error<S>("80400040") == errc::none);
    CHECK(decode_error<S>("") == errc::truncated);
    CHECK(decode_error<S>("804000") == errc::truncated);
    CHECK(decode_error<S>("8040004000") == errc::trailing_data);
    CHECK(decode_error<S>("a0400040") == errc::bad_header);
    CHECK(decode_error<S>("80c00040") == errc::unknown_root);
    CHECK(decode_error<S>("80600040") == errc::undeclared_content);  // escape instead of ResponseCode
    CHECK(decode_error<S>("804c0040") == errc::value_out_of_range);  // enumeration index 3 of 3
    CHECK(decode_error<S>("80418040") == errc::invalid_event_code);  // code 3 of 3 after ResponseCode
    CHECK(decode_error<S>("8000000000") == errc::string_table_hit);
    CHECK(decode_error<S>("80003bab9371d3c0010000040040", 4) == errc::arena_full);
    // A header that continues with a Signature, which milestone 4 will decode.
    CHECK(decode_error<iso20::common::schema>("808c040000000000000000080e2cfaa06000") ==
          errc::opaque_content);
}

void test_integers() {
    // Values and octets from the definition in EXI 7.1.6, and the 64-bit limits.
    std::array<std::uint8_t, 16> out{};
    for (const std::uint64_t v : {std::uint64_t{0}, std::uint64_t{127}, std::uint64_t{128}, std::uint64_t{16384},
                                  std::numeric_limits<std::uint64_t>::max()}) {
        exi::bit_writer w(out);
        w.bits(1, 3);  // unaligned on purpose
        w.uinteger(v);
        exi::bit_reader r{std::span(out).first(w.bytes_written())};
        CHECK(r.bits(3) == 1);
        CHECK(r.uinteger() == v && r.ok());
    }
    const auto overflow = from_hex("ffffffffffffffffff02");
    exi::bit_reader r(overflow);
    CHECK(r.uinteger() == 0 && r.error().code == errc::value_out_of_range);

    // Signed integers are not used by the first messages, so they are checked directly.
    exi::arena arena(storage);
    using codec = exi::integer<std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()>;
    for (const std::int64_t v : {std::int64_t{0}, std::int64_t{-1}, std::int64_t{400}, std::int64_t{-400},
                                 std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()}) {
        exi::bit_writer w(out);
        exi::detail::encode_value(w, v, codec{});
        exi::detail::decoder d{std::span(out).first(w.bytes_written()), arena};
        std::int64_t back = 1;
        exi::detail::decode_value(d, back, codec{});
        CHECK(w.ok() && d.ok() && back == v);
    }
}

// Encoding also works at compile time.
constexpr auto constant = [] {
    std::array<std::uint8_t, 4> out{};
    (void)exi::encode<sap::schema>(
        sap::SupportedAppProtocolRes{sap::ResponseCode::OK_SuccessfulNegotiation, 1}, out);
    return out;
}();
static_assert(constant == std::array<std::uint8_t, 4>{0x80, 0x40, 0x00, 0x40});

}  // namespace

int main(int argc, char** argv) {
    test_known_messages();
    test_encode_errors();
    test_decode_errors();
    test_integers();
    if (argc > 1) test_java_vectors(argv[1]);
    std::printf("%d failures\n", failures);
    return failures != 0;
}
