#pragma once

// What the session logic needs from the hardware, and a simulated version of it.
// Units are volts, amperes and watts. Negative current or power flows from the car to the grid.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string_view>

namespace secc {

struct limits {
    double max_voltage = 920, min_voltage = 150;
    double max_current = 500, min_current = 1;
    double max_dc_power = 150'000, min_dc_power = 1'000;
    double max_ac_power = 22'000, min_ac_power = 1'400;
    double max_discharge_current = 100, max_dc_discharge_power = 30'000, max_ac_discharge_power = 11'000;
    double nominal_ac_voltage = 230, nominal_frequency = 50;
};

class charger {
public:
    virtual ~charger() = default;

    virtual std::string_view id() const = 0;
    virtual const limits& ratings() const = 0;
    /// True once the driver has paid or shown a card.
    virtual bool authorized() = 0;
    /// Starts the insulation test on the first call; true once it has passed.
    virtual bool cable_check_passed() = 0;
    /// The session logic never passes values outside ratings().
    virtual void set_dc(double voltage, double current) = 0;
    virtual void set_ac(double power) = 0;
    virtual void power_on() = 0;
    /// Must be safe to call at any time, and more than once.
    virtual void power_off() = 0;
    virtual double voltage() = 0;
    virtual double current() = 0;
    virtual double ac_power() = 0;
    virtual double energy_wh() = 0;
    /// True when the charger wants the car to stop.
    virtual bool wants_to_stop() = 0;
};

/// Reacts a little on every request instead of instantly, so that the car has to wait for it.
class simulated_charger : public charger {
public:
    /// Asks the car to stop after this many charge loops; 0 leaves that to the car.
    explicit simulated_charger(int stop_after = 0) : stop_after_(stop_after) {}

    std::string_view id() const override { return "DE*V2G*E0001"; }
    const limits& ratings() const override { return limits_; }
    bool authorized() override { return ++authorization_polls_ >= 3; }
    bool cable_check_passed() override { return ++cable_checks_ >= 3; }

    void set_dc(double voltage, double current) override {
        voltage_ += (voltage - voltage_) / 2;
        if (std::abs(voltage - voltage_) < 1) voltage_ = voltage;
        track_energy(on_ ? voltage_ * current : 0);
        current_ = on_ ? current : 0;
        loops_ += on_;
    }
    void set_ac(double power) override {
        track_energy(on_ ? power : 0);
        loops_ += on_;
    }
    void power_on() override {
        on_ = true;
        track_energy(0);
    }
    void power_off() override {
        track_energy(0);
        on_ = false;
        current_ = 0;
        discharging_ = true;
    }
    double voltage() override {
        if (discharging_) voltage_ = voltage_ < 5 ? 0 : voltage_ / 4;  // the cable discharges
        return voltage_;
    }
    double current() override { return current_; }
    double ac_power() override { return power_; }
    double energy_wh() override { return energy_; }
    bool wants_to_stop() override { return stop_ || (stop_after_ > 0 && loops_ >= stop_after_); }

    void request_stop() { stop_ = true; }
    bool on() const { return on_; }
    int loops() const { return loops_; }

private:
    using clock = std::chrono::steady_clock;

    void track_energy(double next_power) {
        const auto now = clock::now();
        energy_ += power_ * std::chrono::duration<double>(now - since_).count() / 3600;
        since_ = now;
        power_ = next_power;
    }

    limits limits_;
    int stop_after_;
    int authorization_polls_ = 0, cable_checks_ = 0, loops_ = 0;
    bool on_ = false, stop_ = false, discharging_ = false;
    double voltage_ = 0, current_ = 0, power_ = 0, energy_ = 0;
    clock::time_point since_ = clock::now();
};

}  // namespace secc
