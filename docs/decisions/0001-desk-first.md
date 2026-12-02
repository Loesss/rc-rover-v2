# 0001. Develop on the desk first

- **Status:** accepted
- **Date:** 2026-12-01

## Context

The real car needs a flight controller, radio, GPS and a hobby-grade RC car (about 20–30k UAH).
ArduPilot runs as SITL on a computer, and I already own an STM32 board, servo, sensors and display.

## Decision

Build everything on the desk first: SITL replaces the car, my hardware connects to it over the
same MAVLink interfaces. Buy parts gradually and move each stage to the car when they arrive.

## Consequences

- Progress does not wait for purchases; software, parameters and missions are ready before the car.
- Bugs are found where nothing can crash or burn.
- Not covered on the desk: real GPS, compass calibration, tuning on a real chassis.

## Alternatives considered

- **Wait for all parts** — months without progress.
- **Toy car** — no proportional steering, no room for electronics.
