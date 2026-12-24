#pragma once

// One ISO 15118-20 charging session, seen from the charger. Takes requests and returns
// replies; it knows nothing about sockets.

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "charger.hpp"
#include "v2g/iso20/ac.hpp"
#include "v2g/iso20/common_messages.hpp"
#include "v2g/iso20/dc.hpp"
#include "v2g/sap.hpp"

namespace secc {

enum class control_mode : std::int32_t { scheduled = 1, dynamic = 2 };

struct session_config {
    /// Most cars pick the first parameter set offered.
    control_mode preferred = control_mode::scheduled;
    bool bidirectional = true;
    /// Receives one line per event.
    std::function<void(const std::string&)> log = [](const std::string&) {};
    /// Also log every message as JSON.
    bool log_messages = false;
};

struct reply {
    std::uint16_t type = 0;
    std::span<const std::uint8_t> payload{};  // empty: say nothing. Valid until the next request
    bool close = false;                       // end the connection after sending
};

class session {
public:
    session(charger& hardware, session_config config);
    /// Always leaves the charger switched off.
    ~session();
    session(const session&) = delete;
    session& operator=(const session&) = delete;

    /// Handles one V2GTP payload.
    reply handle(std::uint16_t type, std::span<const std::uint8_t> payload);

    /// True once the car has ended the session in the regular way.
    bool completed() const { return completed_; }

private:
    using code = v2g::iso20::types::ResponseCode;

    template <class Schema, class Decode>
    reply receive(std::uint16_t type, std::span<const std::uint8_t> payload, Decode decode);
    template <class Schema, class Response>
    reply send(std::uint16_t type, const Response& response, bool close);
    template <class Schema, class Request>
    reply respond(std::uint16_t type, const Request& request);

    // Each builds the response and, while `result` stays OK, moves the session on. They run
    // with a failed `result` too, because even a refusal must be a complete, valid message.
    auto answer(const v2g::iso20::common::SessionSetupReq&, code& result);
    auto answer(const v2g::iso20::common::AuthorizationSetupReq&, code& result);
    auto answer(const v2g::iso20::common::AuthorizationReq&, code& result);
    auto answer(const v2g::iso20::common::ServiceDiscoveryReq&, code& result);
    auto answer(const v2g::iso20::common::ServiceDetailReq&, code& result);
    auto answer(const v2g::iso20::common::ServiceSelectionReq&, code& result);
    auto answer(const v2g::iso20::common::ScheduleExchangeReq&, code& result);
    auto answer(const v2g::iso20::common::PowerDeliveryReq&, code& result);
    auto answer(const v2g::iso20::common::SessionStopReq&, code& result);
    auto answer(const v2g::iso20::dc::DC_ChargeParameterDiscoveryReq&, code& result);
    auto answer(const v2g::iso20::dc::DC_CableCheckReq&, code& result);
    auto answer(const v2g::iso20::dc::DC_PreChargeReq&, code& result);
    auto answer(const v2g::iso20::dc::DC_ChargeLoopReq&, code& result);
    auto answer(const v2g::iso20::dc::DC_WeldingDetectionReq&, code& result);
    auto answer(const v2g::iso20::ac::AC_ChargeParameterDiscoveryReq&, code& result);
    auto answer(const v2g::iso20::ac::AC_ChargeLoopReq&, code& result);

    reply handshake(const v2g::sap::SupportedAppProtocolReq& request);
    std::optional<v2g::iso20::types::EVSEStatus> status();
    template <class T>
    std::span<const T> keep(std::initializer_list<T> items);
    std::span<const v2g::iso20::common::ParameterSet> parameter_sets(std::uint16_t service);
    bool offers(std::uint16_t service) const;
    void log(const std::string& line) const { config_.log(line); }

    charger& charger_;
    session_config config_;

    std::uint32_t expected_;  // which requests may come next, one bit each
    std::array<std::uint8_t, 8> id_{};
    bool dc_ = true;          // agreed in the handshake
    std::uint16_t service_ = 0;
    control_mode mode_ = control_mode::scheduled;
    bool completed_ = false;

    // What the car can take, from ChargeParameterDiscovery.
    double car_max_voltage_ = 0, car_max_current_ = 0, car_max_power_ = 0;

    std::vector<std::byte> request_memory_, reply_memory_;
    v2g::exi::arena reply_arena_;
    std::vector<std::uint8_t> out_;
};

}  // namespace secc
