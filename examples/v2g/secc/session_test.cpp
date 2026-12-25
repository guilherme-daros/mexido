// Plays the car against secc::session, without a network: complete sessions, then every
// request at every wrong moment, wrong values, and random messages.

#include <functional>
#include <map>

#include "check.hpp"
#include "mexido/engine/codec.hpp"
#include "random_message.hpp"
#include "session.hpp"
#include "v2gtp.hpp"

using namespace v2g;
using secc::control_mode;
namespace common = iso20::common;
namespace types = iso20::types;
namespace dc = iso20::dc;
namespace ac = iso20::ac;
using types::Processing;
using types::ResponseCode;

namespace {

std::vector<std::byte> storage(1 << 20);

struct outcome {
    bool replied = false;
    bool valid = false;  // the reply decodes
    ResponseCode code{};
    bool closed = false;
};

struct car {
    secc::simulated_charger hardware;
    secc::session session;
    std::array<std::uint8_t, 8> id{};
    bool is_dc;

    car(bool with_dc, control_mode mode, int stop_after = 0)
        : hardware(stop_after), session(hardware, {.preferred = mode}), is_dc(with_dc) {}

    template <class Request>
    static constexpr std::uint16_t type_of() {
        if constexpr (mexido::detail::index_in<Request, common::schema::message>::found) return secc::v2gtp::common;
        if constexpr (mexido::detail::index_in<Request, dc::schema::message>::found) return secc::v2gtp::dc;
        return secc::v2gtp::ac;
    }

    void handshake() {
        const sap::AppProtocol p{is_dc ? dc::schema::uri : ac::schema::uri, 1, 0, 7, 1};
        std::array<std::uint8_t, 256> out;
        const auto n = encode(sap::SupportedAppProtocolReq{std::span(&p, 1)}, out);
        const auto r = session.handle(secc::v2gtp::handshake, std::span(out).first(n.value()));
        CHECK(!r.close && to_hex(r.payload) == "804001c0");  // schema 7 accepted
    }

    /// Sends a request with the current session ID, and checks and returns the response.
    template <class Response, class Request>
    std::pair<Response, bool> ask(Request request) {
        request.header.session_id = id;
        std::vector<std::uint8_t> out(1 << 16);
        const auto n = encode(request, out);
        CHECK(n.has_value());
        const auto r = session.handle(type_of<Request>(), std::span(out).first(n.value_or(0)));
        mexido::arena memory(storage);
        Response response{};
        std::array<bool, 2> found{};
        const auto extract = [&](const auto& message) {
            found[0] = message.has_value();
            if (!message) return;
            if (const auto* p = std::get_if<Response>(&*message)) {
                found[1] = true;
                response = *p;
            }
        };
        if constexpr (type_of<Request>() == secc::v2gtp::common) {
            extract(common::decode(r.payload, memory));
        } else if constexpr (type_of<Request>() == secc::v2gtp::dc) {
            extract(dc::decode(r.payload, memory));
        } else {
            extract(ac::decode(r.payload, memory));
        }
        CHECK(found[0]);
        CHECK(found[1]);
        CHECK(r.type == type_of<Request>());
        return {response, r.close};
    }
};

using step = std::function<outcome(car&)>;

template <class Response, class Request>
outcome run(car& c, const Request& request) {
    const auto [response, closed] = c.ask<Response>(request);
    if constexpr (std::is_same_v<Response, common::SessionSetupRes>) c.id = response.header.session_id;
    CHECK(response.header.session_id == c.id);
    return {true, true, response.response_code, closed};
}

constexpr types::RationalNumber r(std::int16_t v, std::int8_t e = 0) { return {e, v}; }

// Every request the charger knows, with sensible contents.
struct requests {
    bool bpt;
    control_mode mode;

    std::uint16_t service(bool is_dc) const { return static_cast<std::uint16_t>((is_dc ? 2 : 1) + (bpt ? 4 : 0)); }

    std::map<std::string, step> all() const {
        const auto delivery = [](common::ChargeProgress progress, Processing processing) {
            return [=](car& c) {
                common::PowerDeliveryReq q{};
                q.charge_progress = progress;
                q.ev_processing = processing;
                return run<common::PowerDeliveryRes>(c, q);
            };
        };
        return {
            {"setup", [](car& c) { return run<common::SessionSetupRes>(c, common::SessionSetupReq{{}, "CAR"}); }},
            {"auth_setup", [](car& c) { return run<common::AuthorizationSetupRes>(c, common::AuthorizationSetupReq{}); }},
            {"auth",
             [](car& c) {
                 common::AuthorizationReq q{};
                 q.eim_a_req_authorization_mode.emplace();
                 return run<common::AuthorizationRes>(c, q);
             }},
            {"discovery", [](car& c) { return run<common::ServiceDiscoveryRes>(c, common::ServiceDiscoveryReq{}); }},
            {"detail",
             [*this](car& c) { return run<common::ServiceDetailRes>(c, common::ServiceDetailReq{{}, service(c.is_dc)}); }},
            {"selection",
             [*this](car& c) {
                 return run<common::ServiceSelectionRes>(c, common::ServiceSelectionReq{{}, {service(c.is_dc), 1}, {}});
             }},
            {"dc_parameters",
             [*this](car& c) {
                 dc::DC_ChargeParameterDiscoveryReq q{};
                 const auto fill = [](auto& m) {
                     m.ev_maximum_charge_power = r(100, 3);
                     m.ev_maximum_charge_current = r(200);
                     m.ev_maximum_voltage = r(450);
                     m.ev_minimum_voltage = r(300);
                 };
                 bpt ? fill(q.bpt_dc_cpd_req_energy_transfer_mode.emplace())
                     : fill(q.dc_cpd_req_energy_transfer_mode.emplace());
                 return run<dc::DC_ChargeParameterDiscoveryRes>(c, q);
             }},
            {"ac_parameters",
             [*this](car& c) {
                 ac::AC_ChargeParameterDiscoveryReq q{};
                 const auto fill = [](auto& m) { m.ev_maximum_charge_power = r(11, 3); };
                 bpt ? fill(q.bpt_ac_cpd_req_energy_transfer_mode.emplace())
                     : fill(q.ac_cpd_req_energy_transfer_mode.emplace());
                 return run<ac::AC_ChargeParameterDiscoveryRes>(c, q);
             }},
            {"schedule",
             [*this](car& c) {
                 common::ScheduleExchangeReq q{};
                 q.maximum_supporting_points = 1024;
                 if (mode == control_mode::scheduled) {
                     q.scheduled_se_req_control_mode.emplace();
                 } else {
                     q.dynamic_se_req_control_mode.emplace();
                 }
                 return run<common::ScheduleExchangeRes>(c, q);
             }},
            {"cable_check", [](car& c) { return run<dc::DC_CableCheckRes>(c, dc::DC_CableCheckReq{}); }},
            {"pre_charge",
             [](car& c) { return run<dc::DC_PreChargeRes>(c, dc::DC_PreChargeReq{{}, {}, r(400), r(400)}); }},
            {"planning", delivery(common::ChargeProgress::Start, Processing::Ongoing)},
            {"start", delivery(common::ChargeProgress::Start, Processing::Finished)},
            {"stop", delivery(common::ChargeProgress::Stop, Processing::Finished)},
            {"dc_loop",
             [*this](car& c) {
                 dc::DC_ChargeLoopReq q{};
                 q.meter_info_requested = true;
                 const auto scheduled = [](auto& m) { m.ev_target_voltage = r(400), m.ev_target_current = r(150); };
                 const auto dynamic = [](auto& m) {
                     m.ev_maximum_voltage = r(400), m.ev_maximum_charge_current = r(150);
                     m.ev_maximum_charge_power = r(100, 3);
                 };
                 if (mode == control_mode::scheduled) {
                     bpt ? scheduled(q.bpt_scheduled_dc_cl_req_control_mode.emplace())
                         : scheduled(q.scheduled_dc_cl_req_control_mode.emplace());
                 } else {
                     bpt ? dynamic(q.bpt_dynamic_dc_cl_req_control_mode.emplace())
                         : dynamic(q.dynamic_dc_cl_req_control_mode.emplace());
                 }
                 return run<dc::DC_ChargeLoopRes>(c, q);
             }},
            {"ac_loop",
             [*this](car& c) {
                 ac::AC_ChargeLoopReq q{};
                 q.meter_info_requested = true;
                 if (mode == control_mode::scheduled) {
                     if (bpt) q.bpt_scheduled_ac_cl_req_control_mode.emplace();
                     else q.scheduled_ac_cl_req_control_mode.emplace();
                 } else {
                     if (bpt) q.bpt_dynamic_ac_cl_req_control_mode.emplace();
                     else q.dynamic_ac_cl_req_control_mode.emplace();
                 }
                 return run<ac::AC_ChargeLoopRes>(c, q);
             }},
            {"welding", [](car& c) { return run<dc::DC_WeldingDetectionRes>(c, dc::DC_WeldingDetectionReq{}); }},
            {"end",
             [](car& c) {
                 common::SessionStopReq q{};
                 q.charging_session = common::ChargingSession::Terminate;
                 return run<common::SessionStopRes>(c, q);
             }},
        };
    }
};

std::vector<std::string> script(bool is_dc) {
    if (is_dc) {
        return {"setup", "auth_setup", "auth", "auth", "auth", "discovery", "detail", "detail", "selection",
                "dc_parameters", "schedule", "cable_check", "cable_check", "cable_check", "pre_charge", "pre_charge",
                "planning", "start", "dc_loop", "dc_loop", "stop", "welding", "welding", "end"};
    }
    return {"setup", "auth_setup", "auth", "auth", "auth", "discovery", "detail", "selection", "ac_parameters",
            "schedule", "planning", "start", "ac_loop", "ac_loop", "stop", "end"};
}

template <class F>
void for_each_mode(F&& f) {
    for (const bool is_dc : {true, false}) {
        for (const bool bpt : {false, true}) {
            for (const control_mode mode : {control_mode::scheduled, control_mode::dynamic}) f(is_dc, requests{bpt, mode});
        }
    }
}

void test_complete_sessions() {
    for_each_mode([](bool is_dc, requests q) {
        car c(is_dc, q.mode);
        c.handshake();
        const auto all = q.all();
        for (const std::string& name : script(is_dc)) {
            const outcome o = all.at(name)(c);
            CHECK(o.code < ResponseCode::WARNING_AuthorizationSelectionInvalid);
            CHECK(o.closed == (name == "end"));
            const bool charging = name == "start" || name.ends_with("_loop");
            CHECK(c.hardware.on() == charging);
        }
        CHECK(c.session.completed());
    });
}

/// After every prefix of a good session, tries each request that does not belong there.
void test_wrong_order() {
    int refused = 0, allowed = 0;
    for_each_mode([&](bool is_dc, requests q) {
        const auto all = q.all();
        const auto good = script(is_dc);
        for (std::size_t length = 0; length < good.size(); ++length) {
            for (const auto& [name, send] : all) {
                car c(is_dc, q.mode);
                c.handshake();
                for (std::size_t i = 0; i < length; ++i) all.at(good[i])(c);
                const outcome o = send(c);
                if (o.code >= ResponseCode::FAILED) {
                    ++refused;
                    CHECK(o.closed && !c.hardware.on());
                    CHECK(o.code == ResponseCode::FAILED_SequenceError);
                    // Nothing is accepted after a refusal.
                    CHECK(all.at(good[length])(c).code == ResponseCode::FAILED_SequenceError);
                } else {
                    ++allowed;
                }
                // Power must only ever be on after a complete start.
                const bool started = std::ranges::find(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(length),
                                                       "start") != good.begin() + static_cast<std::ptrdiff_t>(length);
                if (c.hardware.on()) CHECK(started || name == "start");
            }
        }
    });
    CHECK(refused > 1000 && allowed > 100);
    std::printf("%d requests refused for their order, %d allowed\n", refused, allowed);
}

/// Runs a good session up to (not including) `until`.
void advance(car& c, const requests& q, const std::string& until) {
    c.handshake();
    const auto all = q.all();
    for (const std::string& name : script(c.is_dc)) {
        if (name == until) return;
        all.at(name)(c);
    }
}

void test_wrong_values() {
    const requests q{false, control_mode::scheduled};
    {
        car c(true, q.mode);
        advance(c, q, "discovery");
        c.id[0] ^= 1;
        const auto [res, closed] = c.ask<common::ServiceDiscoveryRes>(common::ServiceDiscoveryReq{});
        CHECK(res.response_code == ResponseCode::FAILED_UnknownSession && closed);
    }
    {
        car c(true, q.mode);
        advance(c, q, "detail");
        CHECK(run<common::ServiceDetailRes>(c, common::ServiceDetailReq{{}, 1}).code == ResponseCode::FAILED_ServiceIDInvalid);
    }
    for (const auto& [service, set, code] :
         {std::tuple{1, 1, ResponseCode::FAILED_NoEnergyTransferServiceSelected},
          std::tuple{2, 0, ResponseCode::FAILED_ServiceSelectionInvalid},
          std::tuple{2, 3, ResponseCode::FAILED_ServiceSelectionInvalid}}) {
        car c(true, q.mode);
        advance(c, q, "selection");
        const common::SelectedService s{static_cast<std::uint16_t>(service), static_cast<std::uint16_t>(set)};
        CHECK(run<common::ServiceSelectionRes>(c, common::ServiceSelectionReq{{}, s, {}}).code == code);
    }
    {   // a car whose battery needs more than this charger can give
        car c(true, q.mode);
        advance(c, q, "dc_parameters");
        dc::DC_ChargeParameterDiscoveryReq p{};
        auto& m = p.dc_cpd_req_energy_transfer_mode.emplace();
        m.ev_maximum_charge_power = r(100, 3), m.ev_maximum_charge_current = r(200);
        m.ev_maximum_voltage = r(1500), m.ev_minimum_voltage = r(1000);
        CHECK(run<dc::DC_ChargeParameterDiscoveryRes>(c, p).code == ResponseCode::FAILED_WrongChargeParameter);
    }
    {   // pre-charge to 20 kV, as JosEV's simulated car asks: stay within what both sides can take
        car c(true, q.mode);
        advance(c, q, "pre_charge");
        for (int i = 0; i < 20; ++i) {
            const auto [res, closed] = c.ask<dc::DC_PreChargeRes>(dc::DC_PreChargeReq{{}, {}, r(20, 3), r(20, 3)});
            CHECK(!closed && res.evse_present_voltage.value * std::pow(10, res.evse_present_voltage.exponent) <= 450);
        }
        CHECK(c.hardware.voltage() == 450);
    }
    {   // extreme targets, including the largest numbers the message can carry
        for (const auto& [volts, amps] : {std::pair{r(32767, 127), r(32767, 127)}, std::pair{r(-32768, 127), r(-32768, 127)},
                                          std::pair{r(400), r(-50)}, std::pair{r(0), r(100)}}) {
            for (const bool bpt : {false, true}) {
                const requests b{bpt, control_mode::scheduled};
                car c(true, b.mode);
                advance(c, b, "dc_loop");
                dc::DC_ChargeLoopReq p{};
                const auto fill = [&](auto& m) { m.ev_target_voltage = volts, m.ev_target_current = amps; };
                bpt ? fill(p.bpt_scheduled_dc_cl_req_control_mode.emplace())
                    : fill(p.scheduled_dc_cl_req_control_mode.emplace());
                CHECK(run<dc::DC_ChargeLoopRes>(c, p).code == ResponseCode::OK);
                CHECK(c.hardware.current() <= 200 && c.hardware.current() >= (bpt ? -100 : 0));
                CHECK(c.hardware.voltage() >= 0 && c.hardware.voltage() <= 450);
                CHECK(c.hardware.voltage() * c.hardware.current() <= 100'001);
            }
        }
    }
    {   // the wrong control mode in the loop
        car c(true, q.mode);
        advance(c, q, "dc_loop");
        dc::DC_ChargeLoopReq p{};
        p.dynamic_dc_cl_req_control_mode.emplace();
        CHECK(run<dc::DC_ChargeLoopRes>(c, p).code == ResponseCode::FAILED_WrongChargeParameter);
        CHECK(!c.hardware.on());
    }
    {   // garbage, an unknown payload type, and a message only a charger may send
        for (int kind = 0; kind < 3; ++kind) {
            car c(true, q.mode);
            advance(c, q, "dc_loop");
            std::array<std::uint8_t, 256> out{0x80, 0xff, 0xff};
            std::size_t size = 3;
            if (kind == 2) size = encode(common::SessionStopRes{}, out).value();
            const auto res = c.session.handle(kind == 1 ? 0x8005 : secc::v2gtp::common, std::span(out).first(size));
            CHECK(res.close && res.payload.empty() && !c.hardware.on());
        }
    }
    {   // the charger asks for the end
        car c(true, q.mode, 1);
        advance(c, q, "stop");
        const auto [res, closed] = c.ask<dc::DC_ChargeLoopRes>([] {
            dc::DC_ChargeLoopReq p{};
            p.scheduled_dc_cl_req_control_mode.emplace();
            return p;
        }());
        CHECK(!closed && res.evse_status && res.evse_status->evse_notification == types::EvseNotification::Terminate);
    }
    {   // a connection that drops while charging
        secc::simulated_charger hardware;
        {
            secc::session s(hardware, {});
            hardware.power_on();
        }
        CHECK(!hardware.on());
    }
    {   // no protocol in common
        secc::simulated_charger hardware;
        secc::session s(hardware, {});
        const sap::AppProtocol p{"urn:iso:15118:2:2013:MsgDef", 2, 0, 1, 1};
        std::array<std::uint8_t, 256> out;
        const auto n = encode(sap::SupportedAppProtocolReq{std::span(&p, 1)}, out);
        const auto res = s.handle(secc::v2gtp::handshake, std::span(out).first(n.value()));
        CHECK(res.close && to_hex(res.payload) == "804880");
    }
}

/// Valid messages with random contents, at random moments of otherwise good sessions.
void test_random_messages() {
    std::vector<std::byte> memory(1 << 24);
    std::vector<std::uint8_t> out(1 << 20);
    mexido::arena arena(memory);
    testing::source s{std::mt19937_64(5), arena};
    int replies = 0;
    for (int round = 0; round < 3000; ++round) {
        const bool is_dc = s.below(2) != 0;
        const requests q{s.below(2) != 0, s.below(2) != 0 ? control_mode::scheduled : control_mode::dynamic};
        car c(is_dc, q.mode);
        const auto steps = script(is_dc);
        advance(c, q, steps[s.below(steps.size())]);
        const auto feed = [&]<class Schema>(std::uint16_t type) {
            arena.reset();
            auto message = testing::random_message<Schema>(s);
            std::visit([&](auto& m) { if constexpr (requires { m.header; }) m.header.session_id = c.id; }, message);
            const auto n = testing::encode<Schema>(message, out);
            CHECK(n.has_value());
            const auto reply = c.session.handle(type, std::span(out).first(n.value_or(0)));
            replies += !reply.payload.empty();
            CHECK(!reply.payload.empty() || reply.close);
            CHECK(c.hardware.voltage() <= 450 && std::abs(c.hardware.current()) <= 200);
        };
        switch (s.below(3)) {
            case 0: feed.template operator()<common::schema>(secc::v2gtp::common); break;
            case 1: feed.template operator()<dc::schema>(secc::v2gtp::dc); break;
            default: feed.template operator()<ac::schema>(secc::v2gtp::ac); break;
        }
    }
    std::printf("%d replies to 3000 random messages\n", replies);
}

}  // namespace

int main() {
    test_complete_sessions();
    test_wrong_order();
    test_wrong_values();
    test_random_messages();
    std::printf("%d failures\n", failures);
    return failures != 0;
}
