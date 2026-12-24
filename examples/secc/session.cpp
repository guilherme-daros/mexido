#include "session.hpp"

#include <chrono>
#include <cmath>
#include <format>
#include <random>
#include <type_traits>

#include "v2g/exi/json.hpp"
#include "v2g/iso20/ac_grammar.hpp"
#include "v2g/iso20/common_messages_grammar.hpp"
#include "v2g/iso20/dc_grammar.hpp"
#include "v2g/sap_grammar.hpp"
#include "v2gtp.hpp"

namespace secc {

namespace common = v2g::iso20::common;
namespace types = v2g::iso20::types;
namespace dc = v2g::iso20::dc;
namespace ac = v2g::iso20::ac;
namespace sap = v2g::sap;
using types::Processing;
using types::RationalNumber;
using types::ResponseCode;

namespace {

// --- which request may come when ---------------------------------------------

enum step : std::uint32_t {
    app_protocol = 1u << 0,
    session_setup = 1u << 1,
    authorization_setup = 1u << 2,
    authorization = 1u << 3,
    service_discovery = 1u << 4,
    service_detail = 1u << 5,
    service_selection = 1u << 6,
    dc_parameters = 1u << 7,
    ac_parameters = 1u << 8,
    schedule_exchange = 1u << 9,
    cable_check = 1u << 10,
    pre_charge = 1u << 11,
    power_delivery = 1u << 12,
    dc_loop = 1u << 13,
    ac_loop = 1u << 14,
    welding_detection = 1u << 15,
    session_stop = 1u << 16,
};

/// 0 for messages that a car must not send, or that this charger does not offer.
template <class Request>
inline constexpr std::uint32_t step_of = 0;
template <> inline constexpr std::uint32_t step_of<common::SessionSetupReq> = session_setup;
template <> inline constexpr std::uint32_t step_of<common::AuthorizationSetupReq> = authorization_setup;
template <> inline constexpr std::uint32_t step_of<common::AuthorizationReq> = authorization;
template <> inline constexpr std::uint32_t step_of<common::ServiceDiscoveryReq> = service_discovery;
template <> inline constexpr std::uint32_t step_of<common::ServiceDetailReq> = service_detail;
template <> inline constexpr std::uint32_t step_of<common::ServiceSelectionReq> = service_selection;
template <> inline constexpr std::uint32_t step_of<common::ScheduleExchangeReq> = schedule_exchange;
template <> inline constexpr std::uint32_t step_of<common::PowerDeliveryReq> = power_delivery;
template <> inline constexpr std::uint32_t step_of<common::SessionStopReq> = session_stop;
template <> inline constexpr std::uint32_t step_of<dc::DC_ChargeParameterDiscoveryReq> = dc_parameters;
template <> inline constexpr std::uint32_t step_of<dc::DC_CableCheckReq> = cable_check;
template <> inline constexpr std::uint32_t step_of<dc::DC_PreChargeReq> = pre_charge;
template <> inline constexpr std::uint32_t step_of<dc::DC_ChargeLoopReq> = dc_loop;
template <> inline constexpr std::uint32_t step_of<dc::DC_WeldingDetectionReq> = welding_detection;
template <> inline constexpr std::uint32_t step_of<ac::AC_ChargeParameterDiscoveryReq> = ac_parameters;
template <> inline constexpr std::uint32_t step_of<ac::AC_ChargeLoopReq> = ac_loop;

// --- values ------------------------------------------------------------------

enum service_id : std::uint16_t { ac_service = 1, dc_service = 2, ac_bpt_service = 5, dc_bpt_service = 6 };

constexpr bool is_bpt(std::uint16_t service) {
    return service == ac_bpt_service || service == dc_bpt_service;
}
constexpr bool failed(ResponseCode c) { return c >= ResponseCode::FAILED; }

double value(RationalNumber r) { return r.value * std::pow(10.0, r.exponent); }

/// The most precise form with an exponent from -3 to 3, without trailing zeros.
RationalNumber rational(double v) {
    int exponent = -3;
    double scaled = std::round(v * 1000);
    while (std::abs(scaled) > 32767 && exponent < 3) {
        ++exponent;
        scaled = std::round(v / std::pow(10.0, exponent));
    }
    auto digits = static_cast<int>(std::clamp(scaled, -32767.0, 32767.0));
    while (digits != 0 && digits % 10 == 0 && exponent < 3) {
        digits /= 10;
        ++exponent;
    }
    if (digits == 0) exponent = 0;
    return {static_cast<std::int8_t>(exponent), static_cast<std::int16_t>(digits)};
}

std::uint64_t now() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                          std::chrono::system_clock::now().time_since_epoch())
                                          .count());
}

/// Which of the four control mode elements a charge loop message carries.
struct loop_mode {
    bool bpt;
    control_mode mode;
    friend bool operator==(const loop_mode&, const loop_mode&) = default;
};

}  // namespace

// ============================================================================
// Receiving and sending
// ============================================================================

session::session(charger& hardware, session_config config)
    : charger_(hardware), config_(std::move(config)), expected_(app_protocol),
      request_memory_(256 * 1024), reply_memory_(16 * 1024), reply_arena_(reply_memory_),
      out_(16 * 1024) {}

session::~session() { charger_.power_off(); }

reply session::handle(std::uint16_t type, std::span<const std::uint8_t> payload) {
    reply_arena_.reset();
    switch (type) {
        case v2gtp::handshake: return receive<sap::schema>(type, payload, sap::decode);
        case v2gtp::common: return receive<common::schema>(type, payload, common::decode);
        case v2gtp::dc: return receive<dc::schema>(type, payload, dc::decode);
        case v2gtp::ac: return receive<ac::schema>(type, payload, ac::decode);
        default:
            log(std::format("unsupported payload type 0x{:04x}", type));
            charger_.power_off();
            return {.close = true};
    }
}

template <class Schema, class Decode>
reply session::receive(std::uint16_t type, std::span<const std::uint8_t> payload, Decode decode) {
    v2g::exi::arena memory(request_memory_);
    const auto message = decode(payload, memory);
    if (!message) {
        log(std::format("cannot decode the request: {} at bit {}", to_string(message.error().code),
                        message.error().bit));
        charger_.power_off();
        return {.close = true};
    }
    log(std::format("<- {}", Schema::root_names[message->index()]));
    if (config_.log_messages) log("   " + v2g::exi::to_json<Schema>(*message));
    return std::visit(
        [&]<class Request>(const Request& request) -> reply {
            if constexpr (std::is_same_v<Request, sap::SupportedAppProtocolReq>) {
                return handshake(request);
            } else if constexpr (step_of<Request> != 0) {
                return respond<Schema>(type, request);
            } else {
                log("this message is not supported");
                charger_.power_off();
                return {.close = true};
            }
        },
        *message);
}

template <class Schema, class Response>
reply session::send(std::uint16_t type, const Response& response, bool close) {
    const typename Schema::message message = response;
    log(std::format("-> {} {}", Schema::root_names[message.index()], to_string(response.response_code)));
    if (config_.log_messages) log("   " + v2g::exi::to_json<Schema>(message));
    const auto size = encode(response, out_);
    if (!size) {
        log(std::format("cannot encode the response: {}", to_string(size.error().code)));
        charger_.power_off();
        return {.close = true};
    }
    return {type, std::span(out_).first(*size), close};
}

template <class Schema, class Request>
reply session::respond(std::uint16_t type, const Request& request) {
    code result = ResponseCode::OK;
    if ((expected_ & step_of<Request>) == 0) {
        result = ResponseCode::FAILED_SequenceError;
    } else if (!std::is_same_v<Request, common::SessionSetupReq> && request.header.session_id != id_) {
        result = ResponseCode::FAILED_UnknownSession;
    }
    auto response = answer(request, result);
    response.header.session_id = id_;
    response.header.time_stamp = now();
    response.response_code = result;
    if (failed(result)) {
        expected_ = 0;
        charger_.power_off();
    }
    return send<Schema>(type, response, failed(result) || completed_);
}

template <class T>
std::span<const T> session::keep(std::initializer_list<T> items) {
    v2g::exi::list_builder<T> list(reply_arena_);
    for (const T& item : items) list.push(item);
    return list.view();
}

// ============================================================================
// Setting up
// ============================================================================

reply session::handshake(const sap::SupportedAppProtocolReq& request) {
    // Priority 1 is the car's favourite.
    const sap::AppProtocol* best = nullptr;
    for (const sap::AppProtocol& p : request.app_protocol) {
        const bool known = p.protocol_namespace == dc::schema::uri || p.protocol_namespace == ac::schema::uri;
        if (known && p.version_number_major == 1 && (best == nullptr || p.priority < best->priority)) best = &p;
    }
    if (expected_ != app_protocol || best == nullptr) {
        expected_ = 0;
        charger_.power_off();
        return send<sap::schema>(v2gtp::handshake,
                                 sap::SupportedAppProtocolRes{sap::ResponseCode::Failed_NoNegotiation, {}}, true);
    }
    dc_ = best->protocol_namespace == dc::schema::uri;
    expected_ = session_setup;
    const auto result = best->version_number_minor == 0
                            ? sap::ResponseCode::OK_SuccessfulNegotiation
                            : sap::ResponseCode::OK_SuccessfulNegotiationWithMinorDeviation;
    return send<sap::schema>(v2gtp::handshake, sap::SupportedAppProtocolRes{result, best->schema_id}, false);
}

auto session::answer(const common::SessionSetupReq&, code& result) {
    if (!failed(result)) {
        std::random_device random;
        for (std::uint8_t& b : id_) b = static_cast<std::uint8_t>(random());
        result = ResponseCode::OK_NewSessionEstablished;
        expected_ = authorization_setup | session_stop;
    }
    return common::SessionSetupRes{.header = {}, .response_code = {}, .evseid = charger_.id()};
}

auto session::answer(const common::AuthorizationSetupReq&, code& result) {
    if (!failed(result)) expected_ = authorization | session_stop;
    return common::AuthorizationSetupRes{.header = {},
                                         .response_code = {},
                                         .authorization_services = keep({common::Authorization::EIM}),
                                         .certificate_installation_service = false,
                                         .eim_as_res_authorization_mode = common::EIM_ASResAuthorizationMode{},
                                         .pn_c_as_res_authorization_mode = {}};
}

auto session::answer(const common::AuthorizationReq& request, code& result) {
    Processing processing = Processing::Finished;
    if (!failed(result)) {
        if (request.selected_authorization_service != common::Authorization::EIM) {
            result = ResponseCode::WARNING_AuthorizationSelectionInvalid;
        } else if (charger_.authorized()) {
            expected_ = service_discovery | session_stop;
        } else {
            processing = Processing::Ongoing_WaitingForCustomerInteraction;
        }
    }
    return common::AuthorizationRes{.header = {}, .response_code = {}, .evse_processing = processing};
}

// ============================================================================
// Choosing a service
// ============================================================================

bool session::offers(std::uint16_t service) const {
    return service == (dc_ ? dc_service : ac_service) ||
           (config_.bidirectional && service == (dc_ ? dc_bpt_service : ac_bpt_service));
}

auto session::answer(const common::ServiceDiscoveryReq&, code& result) {
    if (!failed(result)) expected_ = service_detail | session_stop;
    const common::Service plain{dc_ ? dc_service : ac_service, false};
    const common::Service bpt{dc_ ? dc_bpt_service : ac_bpt_service, false};
    return common::ServiceDiscoveryRes{
        .header = {},
        .response_code = {},
        .service_renegotiation_supported = false,
        .energy_transfer_service_list = {config_.bidirectional ? keep({plain, bpt}) : keep({plain})},
        .vas_list = {}};
}

/// Set 1 has the preferred control mode, set 2 the other one.
std::span<const common::ParameterSet> session::parameter_sets(std::uint16_t service) {
    const auto parameter = [](std::string_view name, std::int32_t v) {
        common::Parameter p{};
        p.name = name;
        p.int_value = v;
        return p;
    };
    const auto set = [&](std::uint16_t id, control_mode mode) {
        v2g::exi::list_builder<common::Parameter> list(reply_arena_);
        list.push(parameter("Connector", 2));  // DC: extended pins, AC: three phases
        list.push(parameter("ControlMode", static_cast<std::int32_t>(mode)));
        if (!dc_) {
            list.push(parameter("EVSENominalVoltage", static_cast<std::int32_t>(charger_.ratings().nominal_ac_voltage)));
        }
        list.push(parameter("MobilityNeedsMode", 1));  // the car says what it needs
        list.push(parameter("Pricing", 0));            // no price information
        if (is_bpt(service)) {
            list.push(parameter("BPTChannel", 1));     // one channel for both directions
            list.push(parameter("GeneratorMode", 1));  // follows the grid
            if (!dc_) list.push(parameter("GridCodeIslandingDetectionMethod", 1));
        }
        return common::ParameterSet{id, list.view()};
    };
    const auto other = config_.preferred == control_mode::scheduled ? control_mode::dynamic : control_mode::scheduled;
    return keep({set(1, config_.preferred), set(2, other)});
}

auto session::answer(const common::ServiceDetailReq& request, code& result) {
    if (!failed(result)) {
        if (offers(request.service_id)) {
            expected_ = service_detail | service_selection | session_stop;
        } else {
            result = ResponseCode::FAILED_ServiceIDInvalid;
        }
    }
    return common::ServiceDetailRes{.header = {},
                                    .response_code = {},
                                    .service_id = request.service_id,
                                    .service_parameter_list = {parameter_sets(request.service_id)}};
}

auto session::answer(const common::ServiceSelectionReq& request, code& result) {
    if (!failed(result)) {
        const auto [service, set] = request.selected_energy_transfer_service;
        if (!offers(service)) {
            result = ResponseCode::FAILED_NoEnergyTransferServiceSelected;
        } else if (set < 1 || set > 2 || request.selected_vas_list) {
            result = ResponseCode::FAILED_ServiceSelectionInvalid;
        } else {
            service_ = service;
            const bool preferred = set == 1;
            mode_ = preferred == (config_.preferred == control_mode::scheduled) ? control_mode::scheduled
                                                                                : control_mode::dynamic;
            expected_ = (dc_ ? dc_parameters : ac_parameters) | session_stop;
            log(std::format("   service {}, {} control", service,
                            mode_ == control_mode::scheduled ? "scheduled" : "dynamic"));
        }
    }
    return common::ServiceSelectionRes{};
}

// ============================================================================
// Limits and schedules
// ============================================================================

auto session::answer(const dc::DC_ChargeParameterDiscoveryReq& request, code& result) {
    const limits& own = charger_.ratings();
    if (!failed(result)) {
        const auto check = [&](const auto& car) {
            car_max_voltage_ = std::min(value(car.ev_maximum_voltage), own.max_voltage);
            car_max_current_ = std::min(value(car.ev_maximum_charge_current), own.max_current);
            car_max_power_ = std::min(value(car.ev_maximum_charge_power), own.max_dc_power);
            return car_max_voltage_ >= own.min_voltage && value(car.ev_minimum_voltage) <= own.max_voltage &&
                   car_max_current_ >= own.min_current && car_max_power_ > 0;
        };
        const bool fits = is_bpt(service_) ? request.bpt_dc_cpd_req_energy_transfer_mode &&
                                                 check(*request.bpt_dc_cpd_req_energy_transfer_mode)
                                           : request.dc_cpd_req_energy_transfer_mode &&
                                                 check(*request.dc_cpd_req_energy_transfer_mode);
        if (fits) {
            expected_ = schedule_exchange | session_stop;
        } else {
            result = ResponseCode::FAILED_WrongChargeParameter;
        }
    }
    dc::DC_ChargeParameterDiscoveryRes res{};
    const auto fill = [&](auto& mode) {
        mode.evse_maximum_charge_power = rational(own.max_dc_power);
        mode.evse_minimum_charge_power = rational(own.min_dc_power);
        mode.evse_maximum_charge_current = rational(own.max_current);
        mode.evse_minimum_charge_current = rational(own.min_current);
        mode.evse_maximum_voltage = rational(own.max_voltage);
        mode.evse_minimum_voltage = rational(own.min_voltage);
    };
    if (is_bpt(service_)) {
        auto& mode = res.bpt_dc_cpd_res_energy_transfer_mode.emplace();
        fill(mode);
        mode.evse_maximum_discharge_power = rational(own.max_dc_discharge_power);
        mode.evse_minimum_discharge_power = rational(0);
        mode.evse_maximum_discharge_current = rational(own.max_discharge_current);
        mode.evse_minimum_discharge_current = rational(0);
    } else {
        fill(res.dc_cpd_res_energy_transfer_mode.emplace());
    }
    return res;
}

auto session::answer(const ac::AC_ChargeParameterDiscoveryReq& request, code& result) {
    const limits& own = charger_.ratings();
    if (!failed(result)) {
        const auto check = [&](const auto& car) {
            car_max_power_ = std::min(value(car.ev_maximum_charge_power), own.max_ac_power);
            return car_max_power_ >= own.min_ac_power;
        };
        const bool fits = is_bpt(service_) ? request.bpt_ac_cpd_req_energy_transfer_mode &&
                                                 check(*request.bpt_ac_cpd_req_energy_transfer_mode)
                                           : request.ac_cpd_req_energy_transfer_mode &&
                                                 check(*request.ac_cpd_req_energy_transfer_mode);
        if (fits) {
            expected_ = schedule_exchange | session_stop;
        } else {
            result = ResponseCode::FAILED_WrongChargeParameter;
        }
    }
    ac::AC_ChargeParameterDiscoveryRes res{};
    const auto fill = [&](auto& mode) {
        mode.evse_maximum_charge_power = rational(own.max_ac_power);
        mode.evse_minimum_charge_power = rational(own.min_ac_power);
        mode.evse_nominal_frequency = rational(own.nominal_frequency);
    };
    if (is_bpt(service_)) {
        auto& mode = res.bpt_ac_cpd_res_energy_transfer_mode.emplace();
        fill(mode);
        mode.evse_maximum_discharge_power = rational(own.max_ac_discharge_power);
        mode.evse_minimum_discharge_power = rational(0);
    } else {
        fill(res.ac_cpd_res_energy_transfer_mode.emplace());
    }
    return res;
}

auto session::answer(const common::ScheduleExchangeReq& request, code& result) {
    if (!failed(result)) {
        const bool same_mode = mode_ == control_mode::scheduled ? request.scheduled_se_req_control_mode.has_value()
                                                                : request.dynamic_se_req_control_mode.has_value();
        if (same_mode) {
            expected_ = (dc_ ? cable_check : power_delivery) | session_stop;
        } else {
            result = ResponseCode::FAILED;
        }
    }
    common::ScheduleExchangeRes res{};
    res.evse_processing = Processing::Finished;
    if (mode_ == control_mode::dynamic) {
        res.dynamic_se_res_control_mode.emplace();
        return res;
    }
    // One offer: full power for a day, at a single price level. The schema makes prices
    // optional, but JosEV's car refuses a schedule without them.
    const limits& own = charger_.ratings();
    const auto day = [&](double power) {
        const common::PowerScheduleEntry entry{86'400, rational(power), {}, {}};
        return common::ChargingSchedule{.power_schedule = {.time_anchor = now(),
                                                           .available_energy = {},
                                                           .power_tolerance = {},
                                                           .power_schedule_entries = {keep({entry})}},
                                        .absolute_price_schedule = {},
                                        .price_level_schedule = common::PriceLevelSchedule{
                                            .id = {},
                                            .time_anchor = now(),
                                            .price_schedule_id = 1,
                                            .price_schedule_description = {},
                                            .number_of_price_levels = 1,
                                            .price_level_schedule_entries = {
                                                keep({common::PriceLevelScheduleEntry{86'400, 0}})}}};
    };
    common::ScheduleTuple offer{1, day(dc_ ? own.max_dc_power : own.max_ac_power), {}};
    if (is_bpt(service_)) {
        offer.discharging_schedule = day(-(dc_ ? own.max_dc_discharge_power : own.max_ac_discharge_power));
    }
    res.scheduled_se_res_control_mode = common::Scheduled_SEResControlMode{keep({offer})};
    return res;
}

// ============================================================================
// Power
// ============================================================================

auto session::answer(const dc::DC_CableCheckReq&, code& result) {
    Processing processing = Processing::Ongoing;
    if (!failed(result) && charger_.cable_check_passed()) {
        processing = Processing::Finished;
        expected_ = pre_charge | session_stop;
    }
    return dc::DC_CableCheckRes{.header = {}, .response_code = {}, .evse_processing = processing};
}

auto session::answer(const dc::DC_PreChargeReq& request, code& result) {
    if (!failed(result)) {
        // Match the battery's voltage before the contactors close, whatever the car asks for.
        charger_.set_dc(std::clamp(value(request.ev_target_voltage), 0.0, car_max_voltage_), 0);
        expected_ = pre_charge | power_delivery | session_stop;
    }
    return dc::DC_PreChargeRes{
        .header = {}, .response_code = {}, .evse_present_voltage = rational(charger_.voltage())};
}

auto session::answer(const common::PowerDeliveryReq& request, code& result) {
    const auto start = [&] {
        if (request.ev_processing != Processing::Finished) return;  // the car is still planning
        if (request.ev_power_profile) {
            const double most = dc_ ? charger_.ratings().max_dc_power : charger_.ratings().max_ac_power;
            for (const auto& entry : request.ev_power_profile->ev_power_profile_entries.ev_power_profile_entry) {
                if (value(entry.power) > most) {
                    result = ResponseCode::FAILED_EVPowerProfileInvalid;
                    return;
                }
            }
        }
        charger_.power_on();
        expected_ = (dc_ ? dc_loop : ac_loop) | power_delivery;
    };
    if (!failed(result)) {
        switch (request.charge_progress) {
            case common::ChargeProgress::Start:
                start();
                break;
            case common::ChargeProgress::Stop:
                charger_.power_off();
                expected_ = (dc_ ? welding_detection : 0u) | session_stop;
                break;
            case common::ChargeProgress::Standby:
                result = ResponseCode::WARNING_StandbyNotAllowed;
                break;
            case common::ChargeProgress::ScheduleRenegotiation:
                result = ResponseCode::FAILED_ScheduleRenegotiation;
                break;
        }
    }
    return common::PowerDeliveryRes{};
}

std::optional<types::EVSEStatus> session::status() {
    if (!charger_.wants_to_stop()) return std::nullopt;
    return types::EVSEStatus{.notification_max_delay = 0, .evse_notification = types::EvseNotification::Terminate};
}

auto session::answer(const dc::DC_ChargeLoopReq& request, code& result) {
    const limits& own = charger_.ratings();
    const loop_mode agreed{is_bpt(service_), mode_};
    double voltage = 0, current = 0;
    bool power_limited = false, current_limited = false, voltage_limited = false;

    // Scheduled: the car sets the targets. Dynamic: it sets limits, and the charger decides.
    const auto apply = [&](double wanted_voltage, double wanted_current) {
        voltage = std::clamp(wanted_voltage, 0.0, car_max_voltage_);
        const double lowest = agreed.bpt ? -own.max_discharge_current : 0;
        current = std::clamp(wanted_current, lowest, car_max_current_);
        voltage_limited = wanted_voltage > voltage;
        current_limited = wanted_current != current;
        const double most = car_max_power_, least = agreed.bpt ? -own.max_dc_discharge_power : 0;
        const double power = std::clamp(voltage * current, least, most);
        if (power != voltage * current) {
            power_limited = true;
            current = power / voltage;
        }
        charger_.set_dc(voltage, current);
    };
    const auto scheduled = [&](const auto& m) { apply(value(m.ev_target_voltage), value(m.ev_target_current)); };
    const auto dynamic = [&](const auto& m) {
        const double v = std::clamp(value(m.ev_maximum_voltage), 0.0, car_max_voltage_);
        const double by_power = v > 0 ? value(m.ev_maximum_charge_power) / v : 0;
        apply(v, std::max(0.0, std::min(value(m.ev_maximum_charge_current), by_power)));
    };

    if (!failed(result)) {
        loop_mode sent{};
        if (const auto& m = request.scheduled_dc_cl_req_control_mode) {
            sent = {false, control_mode::scheduled};
            if (sent == agreed) scheduled(*m);
        } else if (const auto& bm = request.bpt_scheduled_dc_cl_req_control_mode) {
            sent = {true, control_mode::scheduled};
            if (sent == agreed) scheduled(*bm);
        } else if (const auto& d = request.dynamic_dc_cl_req_control_mode) {
            sent = {false, control_mode::dynamic};
            if (sent == agreed) dynamic(*d);
        } else if (const auto& bd = request.bpt_dynamic_dc_cl_req_control_mode) {
            sent = {true, control_mode::dynamic};
            if (sent == agreed) dynamic(*bd);
        }
        if (sent != agreed) result = ResponseCode::FAILED_WrongChargeParameter;
    }

    dc::DC_ChargeLoopRes res{};
    res.evse_status = status();
    if (request.meter_info_requested) {
        res.meter_info = types::MeterInfo{};
        res.meter_info->meter_id = "SIM-1";
        res.meter_info->charged_energy_reading_wh = static_cast<std::uint64_t>(std::max(0.0, charger_.energy_wh()));
    }
    res.evse_present_current = rational(charger_.current());
    res.evse_present_voltage = rational(charger_.voltage());
    res.evse_power_limit_achieved = power_limited;
    res.evse_current_limit_achieved = current_limited;
    res.evse_voltage_limit_achieved = voltage_limited;
    const auto fill = [&](auto& m) {
        m.evse_maximum_charge_power = rational(own.max_dc_power);
        m.evse_minimum_charge_power = rational(own.min_dc_power);
        m.evse_maximum_charge_current = rational(own.max_current);
        m.evse_maximum_voltage = rational(own.max_voltage);
        if constexpr (requires { m.evse_maximum_discharge_power; }) {
            m.evse_maximum_discharge_power = rational(own.max_dc_discharge_power);
            m.evse_minimum_discharge_power = rational(0);
            m.evse_maximum_discharge_current = rational(own.max_discharge_current);
            m.evse_minimum_voltage = rational(own.min_voltage);
        }
    };
    if (mode_ == control_mode::scheduled) {
        agreed.bpt ? fill(res.bpt_scheduled_dc_cl_res_control_mode.emplace())
                   : fill(res.scheduled_dc_cl_res_control_mode.emplace());
    } else {
        agreed.bpt ? fill(res.bpt_dynamic_dc_cl_res_control_mode.emplace())
                   : fill(res.dynamic_dc_cl_res_control_mode.emplace());
    }
    if (!failed(result)) {
        log(std::format("   {:.0f} V, {:.1f} A, {:.1f} kW", charger_.voltage(), charger_.current(),
                        charger_.voltage() * charger_.current() / 1000));
    }
    return res;
}

auto session::answer(const ac::AC_ChargeLoopReq& request, code& result) {
    const loop_mode agreed{is_bpt(service_), mode_};
    if (!failed(result)) {
        const bool matches =
            mode_ == control_mode::scheduled
                ? (agreed.bpt ? request.bpt_scheduled_ac_cl_req_control_mode.has_value()
                              : request.scheduled_ac_cl_req_control_mode.has_value())
                : (agreed.bpt ? request.bpt_dynamic_ac_cl_req_control_mode.has_value()
                              : request.dynamic_ac_cl_req_control_mode.has_value());
        if (matches) {
            charger_.set_ac(car_max_power_);
        } else {
            result = ResponseCode::FAILED_WrongChargeParameter;
        }
    }
    ac::AC_ChargeLoopRes res{};
    res.evse_status = status();
    if (request.meter_info_requested) {
        res.meter_info = types::MeterInfo{};
        res.meter_info->meter_id = "SIM-1";
        res.meter_info->charged_energy_reading_wh = static_cast<std::uint64_t>(std::max(0.0, charger_.energy_wh()));
    }
    const auto fill = [&](auto& m) {
        m.evse_target_active_power = rational(car_max_power_);
        m.evse_present_active_power = rational(charger_.ac_power());
    };
    if (mode_ == control_mode::scheduled) {
        agreed.bpt ? fill(res.bpt_scheduled_ac_cl_res_control_mode.emplace())
                   : fill(res.scheduled_ac_cl_res_control_mode.emplace());
    } else {
        agreed.bpt ? fill(res.bpt_dynamic_ac_cl_res_control_mode.emplace())
                   : fill(res.dynamic_ac_cl_res_control_mode.emplace());
    }
    if (!failed(result)) log(std::format("   {:.1f} kW", charger_.ac_power() / 1000));
    return res;
}

// ============================================================================
// Ending
// ============================================================================

auto session::answer(const dc::DC_WeldingDetectionReq&, code&) {
    return dc::DC_WeldingDetectionRes{
        .header = {}, .response_code = {}, .evse_present_voltage = rational(charger_.voltage())};
}

auto session::answer(const common::SessionStopReq& request, code& result) {
    if (!failed(result)) {
        switch (request.charging_session) {
            case common::ChargingSession::Terminate:
                charger_.power_off();
                expected_ = 0;
                completed_ = true;
                break;
            case common::ChargingSession::Pause:
                result = ResponseCode::FAILED_PauseNotAllowed;
                break;
            case common::ChargingSession::ServiceRenegotiation:
                result = ResponseCode::FAILED_NoServiceRenegotiationSupported;
                break;
        }
    }
    return common::SessionStopRes{};
}

}  // namespace secc
