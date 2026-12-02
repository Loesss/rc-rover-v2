# RC Rover v2

An autonomous RC car built on **ArduPilot Rover**, with my own STM32 module that talks
MAVLink to the autopilot.

[![CI](https://github.com/OWNER/rc-rover-v2/actions/workflows/ci.yml/badge.svg)](https://github.com/OWNER/rc-rover-v2/actions/workflows/ci.yml)

> **Status:** desk version. ArduPilot runs as SITL on a Mac, my real hardware is
> connected to it over the same interfaces it will use in the car. Real parts are bought
> step by step and the same setup moves to the car.

## Goal

- Manual control from an ELRS radio, or from QGroundControl with video
- Speed hold, waypoint missions, return-to-launch on link loss, battery protection, logs
- My STM32 module adds sensors, lights and its own safety logic, visible in QGroundControl
- Everything on my own PCB; published as video, post and open repository

## How it works

| | On the desk (now) | In the car (after purchases) |
|---|---|---|
| Brain | ArduPilot Rover SITL on the Mac | ArduPilot Rover on a Matek H743 flight controller |
| Ground station | QGroundControl, virtual joystick | QGroundControl + ELRS radio |
| My module | Black Pill: display, IR obstacle sensor, link failsafe | the same firmware: display, sensors, lights |
| Steering / throttle | servo and two LEDs on the module mirror the autopilot outputs | servo and ESC on the flight controller |
| Position | simulated by SITL | GPS |

```mermaid
flowchart LR
    QGC["QGroundControl"] -- "MAVLink, UDP" --> AP["ArduPilot Rover<br/>(SITL now, flight controller later)"]
    AP -- "MAVLink 2, UART" --> BP["Black Pill module<br/>STM32F411 + FreeRTOS"]
    BP -- "HOLD request, obstacle, status" --> AP
    BP --> OUT["Servo, LEDs, OLED"]
    IR["IR sensor"] --> BP
```

Details: [architecture](docs/architecture.md) · [desk setup and wiring](docs/desk-setup.md) ·
[decisions](docs/decisions/)

## Quick start (desk)

```bash
git submodule update --init                     # MAVLink C library
./sitl/run_sitl.sh                              # simulator only
BLACKPILL_PORT=/dev/cu.usbserial-0001 ./sitl/run_sitl.sh   # with the Black Pill module
```

Open QGroundControl — it connects on UDP 14550. Build, wiring and acceptance checks:
[docs/desk-setup.md](docs/desk-setup.md).

Host tests (also run by CI):

```bash
cmake -S tests -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

## Stages

Each stage has a **desk** half and a **real** half.

| # | Stage | Desk | Real |
|---|---|---|---|
| 1 | Platform | ☐ servo/LED rig follows the autopilot | ☐ |
| 2 | Autonomy | ☑ missions, failsafes, geofence, params, logs — [report](docs/stages/02-autonomy.md) | ☐ |
| 3 | Video & Wi-Fi | ☐ | ☐ |
| 4 | ArduPilot developer | postponed | — |
| 5 | My module | ☐ MAVLink component, obstacle → HOLD | ☐ |
| 6 | Long range (4G) | ☐ | ☐ |
| 7 | Own PCB | ☐ | ☐ |

## Repository layout

| Path | Contents |
|---|---|
| `firmware/desk_module/` | Black Pill firmware: `core/` (tested logic), `app/` (FreeRTOS + MAVLink + HAL) |
| `tests/` | host unit tests for `core/` (CMake, CI) |
| `sitl/` | simulator launcher, parameters (`params/desk.parm`), missions |
| `docs/` | architecture, desk setup, stage reports, decision records |
| `third_party/mavlink/` | MAVLink C library (git submodule) |
| `hardware/` | KiCad (later) |
