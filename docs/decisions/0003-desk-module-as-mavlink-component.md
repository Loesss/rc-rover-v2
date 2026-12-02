# 0003. The STM32 module is a MAVLink component of the vehicle

- **Status:** accepted
- **Date:** 2026-12-02

## Context

My Black Pill module needs the vehicle's state (mode, armed, outputs) and must be able
to act (ask for HOLD) and report its own sensors. It has to work the same way on the
desk (ArduPilot SITL on a Mac) and in the car (ArduPilot on a flight controller).

## Decision

The module speaks **MAVLink 2** over a UART as component 191 of system 1. It reads
`HEARTBEAT` and `SERVO_OUTPUT_RAW`, sends its own `HEARTBEAT`, `NAMED_VALUE_FLOAT` and
`STATUSTEXT`, and requests modes with `COMMAND_LONG DO_SET_MODE`. Logic that does not need
hardware sits in `core/` and is tested on the host.

## Consequences

- Same firmware on the desk and in the car: only the cable and `SERIALn_*` parameters change.
- ArduPilot routes the module's messages to every ground station; QGroundControl sees them.
- On the desk the module also mirrors steering/throttle to a servo and LEDs. In the car
  the flight controller drives the servo and ESC itself; that part of the module is unused there.
- ArduPilot keeps authority: the module can only *ask* for a mode, ArduPilot decides.

## Alternatives considered

- **Own protocol (module 5)** — works, but ArduPilot and QGroundControl do not understand it.
- **Wire sensors straight to the flight controller** — no own firmware, nothing to learn or show.
- **Lua script on the flight controller** — no separate hardware, but not the embedded C/C++ I am building.
