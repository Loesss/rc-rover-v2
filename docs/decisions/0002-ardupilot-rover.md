# 0002. Use ArduPilot Rover as the autopilot

- **Status:** accepted
- **Date:** 2026-12-01

## Context

The rover needs navigation, missions, failsafes, logs and a ground station. Writing this from
scratch would take years.

## Decision

Use **ArduPilot Rover as is**, configured with parameters and missions. My own code lives around
it, in a separate STM32 module over MAVLink. ArduPilot's source is not modified.

## Consequences

- Proven navigation, EKF, failsafes and logs; works with QGroundControl.
- Same autopilot in SITL and on hardware.
- Custom behaviour goes through MAVLink and parameters.

## Alternatives considered

- **PX4** — strong, but ArduPilot Rover is more mature for ground vehicles.
- **Own firmware** — great for learning, but not at ArduPilot's level of navigation and safety.
