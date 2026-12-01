# 0001. Develop on the desk first

- **Status:** accepted
- **Date:** 2026-12-01

## Context

The real car needs a flight controller, radio, GPS and a hobby-grade RC car
(about 20–30k UAH). Buying everything at once is not possible right now.
At the same time ArduPilot can run as SITL on a computer, and I already own
an STM32 board, servos, a motor driver, sensors and an ESP32.

## Decision

Build every stage on the desk first: ArduPilot SITL replaces the car, and my
real hardware connects to it over the same MAVLink interfaces it will use in
the car. Buy real parts gradually and move each stage to the car when its
parts arrive.

## Consequences

- Progress does not wait for purchases; most of the software is ready before the car.
- Bugs are found in the simulator, where nothing can crash or burn.
- Missions, parameters and Lua scripts written for SITL are reused in the car.
- Not covered on the desk: real GPS reception, compass calibration, tuning on a
  real chassis. These are done in the "real" half of each stage.

## Alternatives considered

- **Wait until all parts are bought** — months without progress.
- **Use only a toy car** — no proportional steering, no space for electronics,
  does not reflect a real rover.
