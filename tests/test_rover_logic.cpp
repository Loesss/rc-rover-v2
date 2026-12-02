// Host tests for the desk module logic. Run on the Mac and in CI.

#include <cassert>
#include <cstdio>
#include <cstring>
#include "rover_logic.hpp"

using namespace rover;

static void test_clamp_pwm()
{
    assert(clamp_pwm(900) == 1000);
    assert(clamp_pwm(1500) == 1500);
    assert(clamp_pwm(2100) == 2000);
}

static void test_throttle()
{
    // neutral and deadband -> stopped
    ThrottleOutput o = throttle_to_output(1500, 999);
    assert(o.duty == 0 && o.direction == 0);
    o = throttle_to_output(1515, 999);
    assert(o.duty == 0 && o.direction == 0);

    // full forward / full reverse
    o = throttle_to_output(2000, 999);
    assert(o.duty == 999 && o.direction == 1);
    o = throttle_to_output(1000, 999);
    assert(o.duty == 999 && o.direction == -1);

    // half forward: 250 of 500 us -> half of 999
    o = throttle_to_output(1750, 999);
    assert(o.duty == 499 && o.direction == 1);

    // 0 means "output disabled" -> stopped
    o = throttle_to_output(0, 999);
    assert(o.duty == 0 && o.direction == 0);
}

static void test_modes()
{
    assert(std::strcmp(mode_name(MODE_AUTO), "AUTO") == 0);
    assert(std::strcmp(mode_name(MODE_HOLD), "HOLD") == 0);
    assert(std::strcmp(mode_name(99), "?") == 0);
    assert(is_armed(0x89));      // armed + auto, seen in SITL HEARTBEAT
    assert(!is_armed(0x01));
}

static void test_watchdog()
{
    LinkWatchdog w(1500);
    assert(w.is_lost(0));                // nothing seen yet
    w.on_heartbeat(1000);
    assert(!w.is_lost(2000));
    assert(!w.is_lost(2500));
    assert(w.is_lost(2501));

    // the tick counter wraps after ~49 days: unsigned subtraction still works
    LinkWatchdog wrap(1500);
    wrap.on_heartbeat(0xFFFFFF00U);
    assert(!wrap.is_lost(0x00000100U));  // 512 ms later, across the wrap
}

static void test_debouncer()
{
    Debouncer d(3);
    assert(!d.update(true));             // 1 sample: not yet
    assert(!d.update(true));             // 2 samples: not yet
    assert(d.update(true));              // 3 samples: stable
    assert(d.update(false));             // a single glitch is ignored
    assert(d.update(true));
}

static void test_obstacle_policy()
{
    assert(should_request_hold(true, true, MODE_AUTO));
    assert(!should_request_hold(true, false, MODE_AUTO));   // disarmed
    assert(!should_request_hold(true, true, MODE_HOLD));    // already holding
    assert(!should_request_hold(false, true, MODE_AUTO));   // no new obstacle
}

int main()
{
    test_clamp_pwm();
    test_throttle();
    test_modes();
    test_watchdog();
    test_debouncer();
    test_obstacle_policy();
    std::printf("All rover_logic tests passed\n");
    return 0;
}
