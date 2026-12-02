#include "rover_logic.hpp"

namespace rover {

uint16_t clamp_pwm(uint16_t pulse_us)
{
    if (pulse_us < PWM_MIN) return PWM_MIN;
    if (pulse_us > PWM_MAX) return PWM_MAX;
    return pulse_us;
}

ThrottleOutput throttle_to_output(uint16_t throttle_us, uint16_t max_duty, uint16_t deadband_us)
{
    if (throttle_us == 0) {                       // autopilot output disabled
        return {0, 0};
    }
    const uint16_t t = clamp_pwm(throttle_us);
    const uint16_t offset = (t > PWM_MID) ? static_cast<uint16_t>(t - PWM_MID)
                                          : static_cast<uint16_t>(PWM_MID - t);
    if (offset <= deadband_us) {
        return {0, 0};
    }
    // 0..500 us away from neutral -> 0..max_duty; multiply first, in 32 bits
    const uint32_t duty = static_cast<uint32_t>(offset) * max_duty / (PWM_MAX - PWM_MID);
    const int8_t direction = (t > PWM_MID) ? 1 : -1;
    return {static_cast<uint16_t>(duty), direction};
}

const char *mode_name(uint32_t custom_mode)
{
    switch (custom_mode) {
    case MODE_MANUAL:    return "MANUAL";
    case MODE_ACRO:      return "ACRO";
    case MODE_STEERING:  return "STEERING";
    case MODE_HOLD:      return "HOLD";
    case MODE_LOITER:    return "LOITER";
    case MODE_AUTO:      return "AUTO";
    case MODE_RTL:       return "RTL";
    case MODE_SMART_RTL: return "SMART_RTL";
    case MODE_GUIDED:    return "GUIDED";
    default:             return "?";
    }
}

bool Debouncer::update(bool raw)
{
    if (raw == last_) {
        if (count_ < samples_) {
            count_++;
        }
    } else {
        last_ = raw;
        count_ = 1;
    }
    if (count_ >= samples_) {
        stable_ = last_;
    }
    return stable_;
}

} // namespace rover
