#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#include "check.hpp"
#include "mexido/engine/codec.hpp"
#include "mexido/json/parse.hpp"
#include "mexido/json/write.hpp"
#include "random_message.hpp"

using namespace v2g;
using mexido::errc;

namespace {

std::array<std::byte, 1 << 20> storage;
std::array<std::uint8_t, 1 << 18> buffer;

template <class M>
std::string encoded(const M& m) {
    const auto size = encode(m, buffer);
    return size ? to_hex(std::span(buffer).first(*size)) : std::string(to_string(size.error().code));
}

template <class Schema>
errc decode_error(std::string_view hex, std::size_t memory = storage.size()) {
    mexido::arena arena{std::span(storage).first(memory)};
    const auto result = testing::decode<Schema>(from_hex(hex), arena);
    return result ? errc::none : result.error().code;
}

// Expected bytes in this function came from the Java codec.
void test_known_messages() {
    CHECK(encoded(sap::SupportedAppProtocolRes{
              .response_code = sap::ResponseCode::OK_SuccessfulNegotiation, .schema_id = 1}) ==
          "80400040");

    const std::array protocols{sap::AppProtocol{"urn:x", 1, 0, 1, 1}, sap::AppProtocol{"urn:x", 1, 0, 2, 2}};
    CHECK(encoded(sap::SupportedAppProtocolReq{std::span(protocols).first(1)}) ==
          "80003bab9371d3c0010000040040");
    // The repeated string must be written out again, not as a string table hit.
    CHECK(encoded(sap::SupportedAppProtocolReq{protocols}) ==
          "80003bab9371d3c0010000040000775726e3a780020000100880");

    // These two came from EXIficient itself, fed with XML: the JSON layer of the Java codec
    // cannot express an absent SchemaID.
    CHECK(encoded(sap::SupportedAppProtocolRes{
              .response_code = sap::ResponseCode::OK_SuccessfulNegotiation, .schema_id = {}}) == "804080");
    const sap::AppProtocol nameless{"", 1, 0, 1, 1};
    CHECK(encoded(sap::SupportedAppProtocolReq{std::span(&nameless, 1)}) == "8008004000010010");
    // The same empty string as a character event of length 0: not canonical, but legal.
    CHECK(decode_error<iso20::common::schema>("808c04471c24da048008000bbd9b8b7d90620100") == errc::none);

    const iso20::common::SessionSetupReq req{
        .header = {.session_id = {}, .time_stamp = 1'700'000'000}, .evccid = "ABC"};
    CHECK(encoded(req) == "808c040000000000000000080e2cfaa06202a0a12180");

    mexido::arena arena(storage);
    const auto back = iso20::common::decode(
        from_hex("808c040000000000000000080e2cfaa06202a0a12180"), arena);
    CHECK(back.has_value());
    const auto* decoded = back ? std::get_if<iso20::common::SessionSetupReq>(&*back) : nullptr;
    CHECK(decoded != nullptr && decoded->evccid == "ABC" &&
          decoded->header.time_stamp == 1'700'000'000);
}

template <class Schema>
void check_vector(const std::string& json, const std::string& hex) {
    mexido::arena arena(storage);
    const auto message = testing::decode<Schema>(from_hex(hex), arena);
    CHECK(message.has_value());
    if (!message) return;
    CHECK(mexido::to_json<Schema>(*message) == json);
    const auto size = testing::encode<Schema>(*message, buffer);
    CHECK(size && to_hex(std::span(buffer).first(*size)) == hex);

    arena.reset();
    const auto parsed = mexido::from_json<Schema>(json, arena);
    CHECK(parsed.has_value());
    if (parsed) CHECK(mexido::to_json<Schema>(*parsed) == json);
}

void test_vectors(const char* path) {
    std::ifstream file(path);
    int count = 0;
    for (std::string line; std::getline(file, line); ++count) {
        const auto a = line.find('\t'), b = line.rfind('\t');
        const std::string uri = line.substr(0, a), json = line.substr(a + 1, b - a - 1);
        const std::string hex = line.substr(b + 1);
        bool known = false;
        testing::for_each_schema([&]<class Schema> {
            const auto has_root = [&](std::string_view name) {
                return json.starts_with("{\"" + std::string(name) + '"');
            };
            if (uri != Schema::uri || std::ranges::none_of(Schema::root_names, has_root)) return;
            known = true;
            check_vector<Schema>(json, hex);
        });
        CHECK(known);
    }
    CHECK(count > 0);
    std::printf("%s: %d messages checked\n", path, count);
}

void test_encode_errors() {
    using sap::AppProtocol, sap::SupportedAppProtocolReq;
    const auto one = [](AppProtocol p) {
        return encoded(SupportedAppProtocolReq{std::span<const AppProtocol>(&p, 1)});
    };
    CHECK(encoded(SupportedAppProtocolReq{}) == "invalid_content");
    const std::vector<AppProtocol> many(21, AppProtocol{"u", 1, 0, 1, 1});
    CHECK(encoded(SupportedAppProtocolReq{std::span(many).first(20)}).starts_with("80"));
    CHECK(encoded(SupportedAppProtocolReq{many}) == "invalid_content");
    CHECK(one({"u", 1, 0, 1, 0}) == "value_out_of_range");
    CHECK(one({"u", 1, 0, 1, 21}) == "value_out_of_range");
    const std::string text(101, 'x');
    CHECK(one({std::string_view(text).substr(1), 1, 0, 1, 1}).starts_with("80"));
    CHECK(one({text, 1, 0, 1, 1}) == "length_out_of_range");
    for (const char* bad : {"\x80", "\xc0\x80", "\xe2\x82", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xff"}) {
        CHECK(one({bad, 1, 0, 1, 1}) == "invalid_utf8");
    }
    CHECK(encoded(sap::SupportedAppProtocolRes{static_cast<sap::ResponseCode>(3), {}}) ==
          "value_out_of_range");

    const sap::SupportedAppProtocolRes res{sap::ResponseCode::OK_SuccessfulNegotiation, 1};
    for (std::size_t size = 0; size < 4; ++size) {
        const auto result = encode(res, std::span(buffer).first(size));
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
}

void test_signatures() {
    namespace common = iso20::common;
    const xmldsig::Transform transform{"t"};
    const xmldsig::Reference reference{.uri = "#id1",
                                       .transforms = xmldsig::Transforms{std::span(&transform, 1)},
                                       .digest_method = {"d"},
                                       .digest_value = {}};
    const xmldsig::SignedInfo info{.canonicalization_method = {"k"}, .signature_method = {"s"},
                                   .reference = std::span(&reference, 1)};
    const auto size = encode_fragment(info, buffer);
    CHECK(size.has_value());
    auto stream = from_hex(to_hex(std::span(buffer).first(size.value_or(0))));
    CHECK(decode_error<xmldsig::fragment>(to_hex(stream)) == errc::none);

    // Bits 33 and 34 follow the canonicalization algorithm: 0 is a foreign element, 1 the end
    // of the element, 2 text. Only the end is supported.
    for (const auto& [code, expected] : {std::pair{1, errc::none}, {0, errc::opaque_content},
                                         {2, errc::opaque_content}, {3, errc::undeclared_content}}) {
        stream[4] = static_cast<std::uint8_t>((stream[4] & 0x9f) | code << 5);
        CHECK(decode_error<xmldsig::fragment>(to_hex(stream)) == expected);
    }

    // An empty signature value is refused both ways.
    const xmldsig::Signature empty{.signed_info = info, .signature_value = {}};
    CHECK(encoded(common::SessionStopReq{.header = {.session_id = {}, .time_stamp = 0, .signature = empty}}) ==
          "length_out_of_range");
}

void test_json_errors() {
    using mexido::json_errc;
    mexido::arena arena(storage);
    const auto parse = [&](std::string_view text) {
        arena.reset();
        const auto m = mexido::from_json<sap::schema>(text, arena);
        return m ? json_errc::none : m.error().code;
    };
    const auto res = [&](const char* body) { return parse(std::string("{\"supportedAppProtocolRes\":{") + body + "}}"); };
    CHECK(res(R"( "SchemaID" : 7 , "ResponseCode":"Failed_NoNegotiation" )") == json_errc::none);
    CHECK(res(R"("ResponseCode":"\u0046ailed_NoNegotiation")") == json_errc::none);
    CHECK(res(R"("SchemaID":7)") == json_errc::missing);
    CHECK(res("") == json_errc::missing);
    CHECK(res(R"("ResponseCode":"nope")") == json_errc::unknown_name);
    CHECK(res(R"("Nope":1)") == json_errc::unknown_name);
    CHECK(res(R"("SchemaID":1,"SchemaID":1)") == json_errc::duplicate);
    CHECK(res(R"("SchemaID":256)") == json_errc::bad_value);
    CHECK(res(R"("SchemaID":-1)") == json_errc::bad_value);
    for (const char* bad : {R"("SchemaID":1.0)", R"("SchemaID":1e1)", R"("SchemaID":01)", R"("SchemaID":-)",
                            R"("SchemaID":"1")", R"("SchemaID":null)", R"("SchemaID":1,)", R"("ResponseCode":"\x")",
                            R"("ResponseCode":"\ud83d")", R"("ResponseCode":"\udd0c")", R"("ResponseCode":"\u12")",
                            R"("ResponseCode")", R"("ResponseCode":")", "\"ResponseCode\":\"\n\""}) {
        CHECK(res(bad) == json_errc::syntax);
    }
    CHECK(parse("") != json_errc::none && parse("{") != json_errc::none && parse("[]") != json_errc::none);
    CHECK(parse(R"({"SessionSetupReq":{}})") == json_errc::unknown_name);
    CHECK(parse(R"({"supportedAppProtocolRes":{"ResponseCode":"Failed_NoNegotiation"}} x)") == json_errc::trailing_data);

    const auto text = mexido::from_json<sap::schema>(
        R"({"supportedAppProtocolReq":{"AppProtocol":[{"ProtocolNamespace":"\ud83d\udd0c\u20ac\n","VersionNumberMajor":1,)"
        R"("VersionNumberMinor":0,"SchemaID":1,"Priority":1}]}})", arena);
    CHECK(text && std::get<0>(*text).app_protocol[0].protocol_namespace == "\U0001f50c\u20ac\n");

    const auto binary = [&](std::string_view session, std::string_view challenge) {
        arena.reset();
        const auto m = mexido::from_json<iso20::common::fragment>(
            "{\"PnC_AReqAuthorizationMode\":{\"Id\":\"i\",\"GenChallenge\":\"" + std::string(challenge) +
            "\",\"ContractCertificateChain\":{\"Certificate\":\"" + std::string(session) +
            "\",\"SubCertificates\":{\"Certificate\":[]}}}}", arena);
        return m ? json_errc::none : m.error().code;
    };
    constexpr std::string_view sixteen = "AAAAAAAAAAAAAAAAAAAAAA==";
    CHECK(binary("AQID", sixteen) == json_errc::none);
    CHECK(binary("AQ==", sixteen) == json_errc::none);
    CHECK(binary("AQID", "AAAA") == json_errc::bad_value);  // must be 16 bytes
    for (const char* bad : {"A", "AQI", "A===", "AR==", "AQ=D", "A*ID", "===="}) {
        CHECK(binary(bad, sixteen) == json_errc::bad_value);
    }
}

void test_substitution_groups() {
    namespace dc = iso20::dc;
    dc::DC_ChargeLoopReq scheduled{}, dynamic{};
    CHECK(encoded(scheduled) == "invalid_content");  // no control mode
    scheduled.scheduled_dc_cl_req_control_mode.emplace();
    dynamic.dynamic_dc_cl_req_control_mode.emplace();
    auto a = from_hex(encoded(scheduled));
    const auto b = from_hex(encoded(dynamic));
    CHECK(decode_error<dc::schema>(to_hex(a)) == errc::none);

    // The two differ first in the event code: 4 and 3, in 3 bits. Code 2 is CLReqControlMode,
    // the head of the group, whose type is abstract.
    std::size_t at = 0;
    while (((a[at / 8] ^ b[at / 8]) >> (7 - at % 8) & 1) == 0) ++at;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto mask = static_cast<std::uint8_t>(0x80 >> (at + i) % 8);
        auto& byte = a[(at + i) / 8];
        byte = static_cast<std::uint8_t>(i == 1 ? byte | mask : byte & ~mask);
    }
    CHECK(decode_error<dc::schema>(to_hex(a)) == errc::opaque_content);

    scheduled.dynamic_dc_cl_req_control_mode.emplace();  // two control modes
    CHECK(encoded(scheduled) == "invalid_content");
}

void test_integers() {
    // Values and octets from the definition in EXI 7.1.6, and the 64-bit limits.
    std::array<std::uint8_t, 16> out{};
    for (const std::uint64_t v : {std::uint64_t{0}, std::uint64_t{127}, std::uint64_t{128}, std::uint64_t{16384},
                                  std::numeric_limits<std::uint64_t>::max()}) {
        mexido::bit_writer w(out);
        w.bits(1, 3);  // unaligned on purpose
        w.uinteger(v);
        mexido::bit_reader r{std::span(out).first(w.bytes_written())};
        CHECK(r.bits(3) == 1);
        CHECK(r.uinteger() == v && r.ok());
    }
    const auto overflow = from_hex("ffffffffffffffffff02");
    mexido::bit_reader r(overflow);
    CHECK(r.uinteger() == 0 && r.error().code == errc::value_out_of_range);

    // Signed integers are not used by the first messages, so they are checked directly.
    mexido::arena arena(storage);
    using codec = mexido::integer<std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()>;
    for (const std::int64_t v : {std::int64_t{0}, std::int64_t{-1}, std::int64_t{400}, std::int64_t{-400},
                                 std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()}) {
        mexido::bit_writer w(out);
        mexido::detail::encode_value(w, v, codec{});
        mexido::detail::decoder d{std::span(out).first(w.bytes_written()), arena};
        std::int64_t back = 1;
        mexido::detail::decode_value(d, back, codec{});
        CHECK(w.ok() && d.ok() && back == v);
    }
}

void test_big_integers() {
    // Must agree with the 64-bit codec wherever both apply; borrows and carries are the risk.
    using small = mexido::integer<std::numeric_limits<std::int64_t>::min(), std::numeric_limits<std::int64_t>::max()>;
    std::vector<std::int64_t> values{0, 1, -1, 127, 128, -127, -128, -129, 255, 256, -255, -256, -257, 65536, -65536,
                                     -65537, std::numeric_limits<std::int64_t>::max(),
                                     std::numeric_limits<std::int64_t>::min()};
    for (int shift = 1; shift < 63; ++shift) {
        for (const std::int64_t d : {-1, 0, 1}) values.insert(values.end(), {(1ll << shift) + d, -(1ll << shift) + d});
    }
    for (const std::int64_t v : values) {
        const std::uint64_t magnitude = v < 0 ? 0 - static_cast<std::uint64_t>(v) : static_cast<std::uint64_t>(v);
        std::array<std::uint8_t, 10> big{};  // two leading zero bytes, which must not matter
        for (std::size_t i = 0; i < 8; ++i) big[9 - i] = static_cast<std::uint8_t>(magnitude >> (8 * i));
        std::array<std::uint8_t, 16> expected{}, actual{};
        mexido::bit_writer w1(expected), w2(actual);
        mexido::detail::encode_value(w1, v, small{});
        mexido::detail::encode_value(w2, mexido::big_integer{big, v < 0}, mexido::unbounded_integer{});
        CHECK(w1.ok() && w2.ok() && w1.bytes_written() == w2.bytes_written() && expected == actual);

        mexido::arena arena(storage);
        mexido::detail::decoder d{std::span(actual).first(w2.bytes_written()), arena};
        mexido::big_integer back;
        mexido::detail::decode_value(d, back, mexido::unbounded_integer{});
        std::string text;
        mexido::detail::append_big_integer(text, back);
        CHECK(d.ok() && text == std::to_string(v));
        CHECK(back.magnitude.empty() || back.magnitude.front() != 0);
    }
}

// Encoding also works at compile time.
constexpr auto constant = [] {
    std::array<std::uint8_t, 4> out{};
    (void)mexido::encode<sap::schema>(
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
    test_substitution_groups();
    test_signatures();
    test_json_errors();
    test_big_integers();
    for (int i = 1; i < argc; ++i) test_vectors(argv[i]);
    std::printf("%d failures\n", failures);
    return failures != 0;
}
