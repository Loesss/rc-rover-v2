# RC Rover v2

An autonomous RC car built on **ArduPilot Rover**, with my own STM32 module
that adds sensors and lights over MAVLink.

> Status: phase B, developed **on the desk first** (ArduPilot SITL + real
> hardware I own), then moved to a real car part by part.

## Goal

- Manual control from an ELRS radio, or from a phone/tablet in QGroundControl with video
- Speed hold, waypoint missions, return-to-launch on link loss, battery protection, detailed logs
- My STM32 module adds custom sensors and lights, visible in QGroundControl
- Everything on my own PCB; final result published as video, post and open repository

## Architecture (desk mode)

```mermaid
flowchart LR
    SITL["ArduPilot Rover SITL<br/>(virtual car on Mac)"] -- MAVLink UDP --> QGC["QGroundControl"]
    SITL -- MAVLink UART --> BP["Black Pill module<br/>(STM32F411, FreeRTOS)"]
    BP --> SERVO["Servo / motors / display"]
    SITL -- MAVLink UART --> ESP["ESP32 Wi-Fi bridge"] -- UDP --> PHONE["QGroundControl on phone"]
```

Details: [docs/architecture.md](docs/architecture.md)

## Stages

Each stage has two halves: **desk** (simulator + my hardware) and **real** (on the car).

| #   | Stage               | Desk | Real | Notes                                |
| --- | ------------------- | ---- | ---- | ------------------------------------ |
| 1   | Platform            | ☐    | ☐    |                                      |
| 2   | Autonomy            | ☑    | ☐    | [report](docs/stages/02-autonomy.md) |
| 3   | Video & Wi-Fi       | ☐    | ☐    |                                      |
| 4   | ArduPilot developer | ☐    | ☐    |                                      |
| 5   | My module           | ☐    | ☐    |                                      |
| 6   | Long range (4G)     | ☐    | ☐    |                                      |
| 7   | Own PCB             | ☐    | ☐    |                                      |

## Quick start

```bash
./sitl/run_sitl.sh        # start the simulator
# then open QGroundControl: it connects automatically on UDP 14550
```

## Repository layout

| Folder      | Contents                                      |
| ----------- | --------------------------------------------- |
| `docs/`     | architecture, stage reports, design decisions |
| `sitl/`     | simulator launcher, parameters, missions      |
| `lua/`      | ArduPilot Lua scripts                         |
| `firmware/` | Black Pill module firmware                    |
| `tools/`    | Python tools (pymavlink, log analysis)        |
| `hardware/` | KiCad schematics and PCB                      |
