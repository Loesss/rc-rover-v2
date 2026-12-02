// rover_logic.hpp — hardware-independent logic of the desk module.
//
// Everything here is plain C++ with no HAL and no RTOS, so it is unit-tested
// on the Mac (tests/) and in CI. The STM32 glue in app/ only calls these.

#ifndef ROVER_LOGIC_HPP
#define ROVER_LOGIC_HPP

#include <cstdint>

namespace rover {

// ---------- PWM ranges used by ArduPilot Rover outputs ----------
constexpr uint16_t PWM_MIN = 1000;
constexpr uint16_t PWM_MID = 1500;
constexpr uint16_t PWM_MAX = 2000;

// ArduPilot Rover flight mode numbers (HEARTBEAT.custom_mode)
constexpr uint32_t MODE_MANUAL    = 0;
constexpr uint32_t MODE_ACRO      = 1;
constexpr uint32_t MODE_STEERING  = 3;
constexpr uint32_t MODE_HOLD      = 4;
constexpr uint32_t MODE_LOITER    = 5;
constexpr uint32_t MODE_AUTO      = 10;
constexpr uint32_t MODE_RTL       = 11;
constexpr uint32_t MODE_SMART_RTL = 12;
constexpr uint32_t MODE_GUIDED    = 15;

// Keep a pulse inside 1000..2000 us (a 0 from the autopilot means "no output")
uint16_t clamp_pwm(uint16_t pulse_us);

// Throttle pulse -> LED brightness and direction.
// direction: +1 forward, -1 reverse, 0 stopped (inside the deadband).
struct ThrottleOutput {
    uint16_t duty;       // 0..max_duty
    int8_t   direction;
};
ThrottleOutput throttle_to_output(uint16_t throttle_us, uint16_t max_duty,
                                  uint16_t deadband_us = 20);

// Short display name of a Rover mode, "?" if unknown
const char *mode_name(uint32_t custom_mode);

// MAV_MODE_FLAG_SAFETY_ARMED is bit 7 of HEARTBEAT.base_mode
constexpr bool is_armed(uint8_t base_mode) { return (base_mode & 0x80U) != 0; }

// The autopilot is "lost" if no HEARTBEAT came for timeout_ms.
class LinkWatchdog {
public:
    explicit LinkWatchdog(uint32_t timeout_ms) : timeout_ms_(timeout_ms) {}
    void on_heartbeat(uint32_t now_ms) { last_ms_ = now_ms; seen_ = true; }
    bool is_lost(uint32_t now_ms) const { return !seen_ || (now_ms - last_ms_ > timeout_ms_); }

private:
    uint32_t timeout_ms_;
    uint32_t last_ms_ = 0;
    bool     seen_    = false;
};

// A noisy input becomes "stable" only after `samples` equal readings in a row.
class Debouncer {
public:
    explicit Debouncer(uint8_t samples) : samples_(samples) {}
    // Returns the stable state after this sample
    bool update(bool raw);
    bool state() const { return stable_; }

private:
    uint8_t samples_;
    uint8_t count_  = 0;
    bool    last_   = false;
    bool    stable_ = false;
};

// Obstacle policy: ask for HOLD on the moment the obstacle appears,
// only if the vehicle is armed and not already holding.
constexpr bool should_request_hold(bool obstacle_appeared, bool armed, uint32_t mode)
{
    return obstacle_appeared && armed && mode != MODE_HOLD;
}

} // namespace rover

#endif
