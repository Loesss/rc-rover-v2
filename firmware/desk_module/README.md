# Desk module firmware (Black Pill STM32F411)

The body of the desk rig. It talks MAVLink 2 with ArduPilot Rover over USART1 and mirrors
the autopilot's steering and throttle outputs; an IR sensor can make the autopilot HOLD.

| Folder | Contents | Tested |
|---|---|---|
| `core/` | hardware-independent logic: PWM mapping, mode names, link watchdog, debouncer, obstacle policy | on the Mac and in CI (`tests/`) |
| `app/` | STM32 glue: FreeRTOS tasks, MAVLink link, UART/PWM/GPIO, display | on the board |

## Tasks

| Task | Priority | Period | Job |
|---|---|---|---|
| `linkTask` | High | on every UART byte | parse MAVLink; HEARTBEAT → mode/armed; SERVO_OUTPUT_RAW → servo + LEDs |
| `safetyTask` | AboveNormal | 20 ms | link watchdog (1.5 s) → safe outputs; IR debounce → request HOLD |
| `telemetryTask` | Normal | 500 ms | own HEARTBEAT (1 Hz), `NAMED_VALUE_FLOAT obstacle` |
| `displayTask` | Low | 200 ms | status on the SSD1306 |

Shared state lives in one struct under `stateMutex`; every MAVLink write takes `uartMutex`.
The UART interrupt only puts each byte in `rxQueue`.

## MAVLink identity

System 1 (the same vehicle), component **191** (`MAV_COMP_ID_ONBOARD_COMPUTER`),
HEARTBEAT type `MAV_TYPE_ONBOARD_CONTROLLER`. Its HEARTBEAT does not count as a ground
station for ArduPilot's GCS failsafe (that only listens to `SYSID_MYGCS`, 255).

Build and wiring: [docs/desk-setup.md](../../docs/desk-setup.md).
