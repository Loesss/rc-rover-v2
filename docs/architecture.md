# Architecture

ArduPilot Rover is the brain: navigation, modes, failsafes, logging. Everything else
connects to it over **MAVLink**. The desk and the car use the same interfaces, so moving
to the car changes cables and parameters, not code.

## Desk mode (now)

```mermaid
flowchart LR
    QGC["QGroundControl"] -- "UDP 14550" --> MP["MAVProxy"]
    MP -- "TCP 5760" --> SITL["ArduPilot Rover SITL"]
    SITL -- "SERIAL2: MAVLink 2, 115200, USB-UART" --> BP["Black Pill module"]
    BP --> HW["servo = steering, LEDs = throttle, OLED"]
    IR["IR obstacle sensor"] --> BP
```

## Real mode (target)

```mermaid
flowchart LR
    RC["ELRS radio"] -- "2.4 GHz" --> RX["ELRS receiver"]
    RX -- "CRSF, UART" --> FC["Flight controller<br/>ArduPilot Rover, H743"]
    GPS["GPS + compass"] -- "UART + I2C" --> FC
    FC -- "PWM out 1" --> SERVO["Steering servo"]
    FC -- "PWM out 3" --> ESC["ESC + motor"]
    FC -- "MAVLink, UART" --> BP["Black Pill module"]
    FC -- "MAVLink, UART" --> PI["Raspberry Pi: video, Wi-Fi, 4G"]
    PI -- "MAVLink + video" --> QGC["QGroundControl"]
```

## Components

| Component | Role | Interface |
|---|---|---|
| ArduPilot Rover | navigation, modes, failsafes, logs | MAVLink |
| QGroundControl | missions, parameters, joystick, telemetry | MAVLink over UDP |
| Black Pill module | display, sensors, lights, own failsafe; on the desk also mirrors outputs | MAVLink 2 over UART, component 191 |
| Raspberry Pi Zero 2 W (later) | video, MAVLink routing, 4G | UART, Wi-Fi, USB |

## MAVLink between autopilot and module

| Message | Direction | Use |
|---|---|---|
| `HEARTBEAT` | both, 1 Hz | presence, mode, armed; link-loss detection |
| `SERVO_OUTPUT_RAW` | autopilot → module, 10 Hz | output 1 steering, output 3 throttle (desk mirror) |
| `NAMED_VALUE_FLOAT` | module → autopilot → GCS | `obstacle` and other sensor values |
| `COMMAND_LONG DO_SET_MODE` | module → autopilot | ask for HOLD on obstacle |
| `STATUSTEXT` | module → GCS | human-readable events |

## Safety design

- ArduPilot failsafes: ground station link (5 s), battery, geofence → Hold (`sitl/params/desk.parm`).
- Module failsafe: no autopilot HEARTBEAT for 1.5 s → servo centered, throttle outputs off.
- Motors move only when armed; the module can only request a mode, ArduPilot decides.
- In the car the ELRS radio is an independent safety link, separate from Wi-Fi and 4G.
