# Architecture

The rover is built around **ArduPilot Rover**. ArduPilot does navigation and
control; everything else connects to it over **MAVLink**.

The project runs in two modes:

- **Desk mode** — ArduPilot runs as SITL on a Mac; my real hardware connects to it.
- **Real mode** — ArduPilot runs on a flight controller inside the car.

The interfaces are the same in both modes, so moving from desk to car means
changing cables and parameters, not code.

## Desk mode

```mermaid
flowchart LR
    SITL["ArduPilot Rover SITL<br/>virtual car, GPS, physics"]
    QGC["QGroundControl<br/>on Mac"]
    BP["Black Pill module<br/>STM32F411 + FreeRTOS"]
    HW["Servo, motors,<br/>display, sensors"]
    ESP["ESP32<br/>Wi-Fi bridge"]
    PHONE["QGroundControl<br/>on phone"]

    SITL -- "MAVLink, UDP 14550" --> QGC
    SITL -- "MAVLink, UART" --> BP
    BP --> HW
    SITL -- "MAVLink, UART" --> ESP
    ESP -- "MAVLink, UDP over Wi-Fi" --> PHONE
```

## Real mode (target)

```mermaid
flowchart LR
    RC["ELRS radio"] -- "2.4 GHz" --> RX["ELRS receiver"]
    RX -- "CRSF, UART" --> FC["Flight controller<br/>ArduPilot Rover, H743"]
    GPS["GPS + compass"] -- "UART + I2C" --> FC
    FC -- "PWM, output 1" --> SERVO["Steering servo"]
    FC -- "PWM, output 3" --> ESC["ESC + motor"]
    FC -- "MAVLink, UART" --> BP["Black Pill module"]
    FC -- "MAVLink, UART" --> PI["Raspberry Pi<br/>camera, Wi-Fi, 4G"]
    PI -- "MAVLink + video" --> QGC["QGroundControl"]
```

## Components

| Component             | Role                                                      | Interface         | Stage |
| --------------------- | --------------------------------------------------------- | ----------------- | ----- |
| ArduPilot Rover       | navigation, modes, failsafe, logging                      | MAVLink           | 2, 4  |
| QGroundControl        | ground station: map, missions, parameters                 | MAVLink over UDP  | 2     |
| Black Pill module     | my sensors, lights, display; mirrors steering on the desk | MAVLink over UART | 5     |
| ESP32 bridge          | MAVLink over Wi-Fi to a phone (desk only)                 | UART ↔ UDP        | 3     |
| Raspberry Pi Zero 2 W | video, MAVLink routing, 4G                                | UART, Wi-Fi, USB  | 3, 6  |
| Flight controller     | runs ArduPilot in the real car                            | UART, PWM, I2C    | 1     |

## Key MAVLink messages

| Message               | Direction                | Used for                                 |
| --------------------- | ------------------------ | ---------------------------------------- |
| `HEARTBEAT`           | both ways, 1 Hz          | discovery and link-loss detection        |
| `SERVO_OUTPUT_RAW`    | autopilot → module       | mirror steering and throttle on the desk |
| `NAMED_VALUE_FLOAT`   | module → autopilot / GCS | custom sensor values (temperature, etc.) |
| `GLOBAL_POSITION_INT` | autopilot → module / GCS | position on the display and map          |
| `STATUSTEXT`          | any → GCS                | human-readable events and warnings       |

## Safety design

- **Failsafe on link loss**: ArduPilot (`FS_GCS_ENABLE`, `FS_ACTION`) and my module
  (no `HEARTBEAT` from the autopilot for 1.5 s → servo to center, motor stop).
- Motors only move when the vehicle is **armed**.
- In the real car the ELRS radio is an independent safety link, separate from Wi-Fi and 4G.
