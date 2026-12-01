# 0002. Use ArduPilot Rover as the autopilot

- **Status:** accepted
- **Date:** 2026-12-01

## Context

The rover needs navigation, waypoint missions, failsafes, logging and a ground
station. Writing all of this from scratch would take years.

## Decision

Use **ArduPilot Rover** on a standard flight controller. My own code lives
around it: Lua scripts inside ArduPilot and a separate STM32 module over MAVLink.

## Consequences

- Proven navigation, EKF, failsafes and logs from day one.
- Works with QGroundControl and Mission Planner out of the box.
- Same code runs in SITL and on hardware thanks to AP_HAL.
- I learn a large professional C++ codebase instead of a toy one.
- Custom behaviour has to fit ArduPilot's extension points (parameters, Lua, MAVLink).

## Alternatives considered

- **PX4** — also strong, but ArduPilot Rover is more mature for ground vehicles.
- **Own firmware on STM32** — great for learning, but navigation and
  safety would never reach ArduPilot's level.
