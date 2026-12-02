# Desk setup

How to build and run the desk rig: ArduPilot Rover SITL on the Mac is the brain,
the Black Pill module on the breadboard is the body.

```mermaid
flowchart LR
    QGC["QGroundControl<br/>missions, joystick"] -- "UDP 14550" --> MP["MAVProxy"]
    MP -- "TCP 5760" --> SITL["ArduPilot Rover SITL<br/>brain + virtual position"]
    SITL -- "SERIAL2: MAVLink 2, 115200<br/>CP2102 USB-UART" --> BP["Black Pill<br/>desk module"]
    BP --> SERVO["Servo PA6<br/>= steering"]
    BP --> LED["LEDs PA1/PA2<br/>= throttle fwd/rev"]
    BP --> OLED["SSD1306<br/>mode, link, outputs"]
    IR["IR obstacle sensor PB0"] --> BP
    BP -- "COMMAND_LONG: HOLD<br/>NAMED_VALUE_FLOAT: obstacle" --> SITL
```

## What it does

| Event | Module reaction |
|---|---|
| autopilot steers / drives (any mode) | servo follows **output 1**, LEDs show **output 3** (brightness = speed, green/red = direction) |
| autopilot HEARTBEAT missing 1.5 s | servo to center, LEDs off, display `NO LINK` |
| obstacle appears while armed and not in HOLD | module asks ArduPilot for **HOLD**, sends a warning to QGroundControl |
| always | module sends its own HEARTBEAT (1 Hz) and `obstacle` (2 Hz), visible in QGroundControl's MAVLink Inspector |

## 1. Wiring

Power the Black Pill from the **ST-Link only** (no USB-C at the same time).
The servo gets 5 V from the LM2596, **never** from the board. All grounds are joined.

| From | To | Note |
|---|---|---|
| ST-Link SWDIO / SWCLK / GND / 3.3V | Black Pill DIO / SCK / GND / 3V3 | programming and power |
| CP2102 **TXD** | **A10** (USART1 RX) | internal pull-up on A10 is required |
| CP2102 **RTI** | **A9** (USART1 TX) | |
| CP2102 GND | G | CP2102 3.3V / +5V pins stay **unconnected** |
| SSD1306 SCL / SDA / VCC / GND | B6 / B7 / 3V3 / G | I2C1, address 0x3C |
| Servo yellow (signal) | **A6** (TIM3 CH1) | |
| Servo orange (+) / brown (−) | +5 V rail / GND rail | from LM2596 |
| 470 µF capacitor | +5 V rail ↔ GND rail | stripe (−) to GND, close to the servo |
| Green LED + 220 Ω | **A1** (TIM2 CH2) → LED → G | throttle forward |
| Red LED + 220 Ω | **A2** (TIM2 CH3) → LED → G | throttle reverse |
| IR sensor VCC / GND / OUT | 3V3 / G / **B0** | OUT goes LOW on obstacle |
| LM2596 IN | 2 × 18650 holder | set OUT to 5.0 V **before** connecting the servo |
| LM2596 OUT− (GND rail) | G of the Black Pill | common ground |

Before the first power-up: continuity check **3V3 ↔ G** must not beep continuously,
and the 5 V rail must not touch 3V3 anywhere.

## 2. CubeMX project `desk_module`

New STM32F411CEU6 project, then:

| Section | Setting |
|---|---|
| SYS | Debug: Serial Wire; **Timebase Source: TIM11** |
| RCC / Clock | HSE crystal 25 MHz → PLL → HCLK **100 MHz** |
| PC13 | GPIO_Output, label `LED` |
| **PB0** | GPIO_Input, **Pull-up**, label **`IR`** |
| **USART1** | Asynchronous, **115200** 8N1; GPIO: **PA10 Pull-up**; NVIC: global interrupt ✓, priority **5**, Uses FreeRTOS functions ✓ |
| **I2C1** | I2C, **Fast Mode 400 kHz**, PB6 SCL / PB7 SDA |
| **TIM3** | Internal Clock; CH1 PWM (PA6); Prescaler **99**; Period **19999** (50 Hz, 1 µs per tick) |
| **TIM2** | Internal Clock; CH2 PWM (PA1), CH3 PWM (PA2); Prescaler **99**; Period **999** (1 kHz) |
| **FREERTOS** | CMSIS_V2; USE_NEWLIB_REENTRANT **Enabled**; uxTaskGetStackHighWaterMark Enabled; TOTAL_HEAP_SIZE at least **15360** |

FreeRTOS objects (delete `defaultTask`):

| Task | Entry function | Priority | Stack (words) |
|---|---|---|---|
| `linkTask` | `StartLinkTask` | osPriorityHigh | 768 |
| `safetyTask` | `StartSafetyTask` | osPriorityAboveNormal | 512 |
| `telemetryTask` | `StartTelemetryTask` | osPriorityNormal | 512 |
| `displayTask` | `StartDisplayTask` | osPriorityLow | 512 |

| Object | Settings |
|---|---|
| Queue `rxQueue` | size **256**, item `uint8_t` |
| Mutex `stateMutex` | — |
| Mutex `uartMutex` | — |

Generate code, then in CubeIDE: **right click the project → Convert to C++**.

## 3. Add the application code

1. Copy into the CubeIDE project:
   - `firmware/desk_module/app/*` → `Core/Src` (`.cpp`) and `Core/Inc` (`.h`, `.hpp`)
   - `firmware/desk_module/core/*` → same folders
   - `ssd1306.hpp` / `ssd1306.cpp` from the `m7_display` project (with the full font table)
2. MAVLink headers: **Project → Properties → C/C++ Build → Settings → MCU G++ Compiler → Include paths** →
   add the path to `third_party/mavlink` of this repo. Add `-Wno-address-of-packed-member` to the
   compiler flags (the generated MAVLink code triggers it).
3. In `Core/Src/freertos.c`:
   - `USER CODE BEGIN Includes`: `#include "app_rtos.h"`
   - inside each task's `USER CODE` block, one call:
     `StartLinkTask` → `link_task_run();`, `StartSafetyTask` → `safety_task_run();`,
     `StartTelemetryTask` → `telemetry_task_run();`, `StartDisplayTask` → `display_task_run();`
4. Build and flash. Without SITL the display shows `NO LINK`, the servo is centered and the LEDs are off.

## 4. Run

```bash
cd ~/Documents/rc-rover-v2
ls /dev/cu.*                                        # find the CP2102 port
BLACKPILL_PORT=/dev/cu.usbserial-0001 ./sitl/run_sitl.sh
```

Open QGroundControl. Nothing else may hold the serial port (close miniterm and `remote.py`).

## 5. Acceptance checks

| # | Do | Expect |
|---|---|---|
| 1 | start SITL with `BLACKPILL_PORT` | display `LINK OK`, `MANUAL DISARMED`; QGroundControl shows "Desk module online" |
| 2 | QGroundControl → Analyze Tools → MAVLink Inspector | a second component (191) with `HEARTBEAT` and `NAMED_VALUE_FLOAT obstacle` |
| 3 | Manual → Arm → virtual joystick | servo follows the steering stick, green/red LED follows the throttle stick |
| 4 | Plan → open `sitl/missions/square.plan` → Upload → Arm → Auto | servo and LEDs move while the rover drives the square on the map |
| 5 | put a hand in front of the IR sensor during AUTO | mode switches to HOLD, warning "Desk module: obstacle, HOLD" |
| 6 | stop SITL (Ctrl+C) | within 1.5 s: `NO LINK`, servo centered, LEDs off |

## Troubleshooting

| Symptom | Check |
|---|---|
| `NO LINK` while SITL runs | `BLACKPILL_PORT` correct, port free, `SERIAL2_PROTOCOL 2` and `SERIAL2_BAUD 115` (in `desk.parm`), TXD → A10 / RTI ← A9, A10 pull-up |
| `LINK OK`, servo does not move | `SR2_RC_CHAN` must be > 0; vehicle armed? servo powered from LM2596, common ground |
| obstacle does nothing | vehicle must be armed and not in HOLD; IR module LED lights when triggered; PB0 pull-up |
| QGroundControl does not show the module | the module's messages go through ArduPilot routing; check MAVLink Inspector, not the main view |
| board resets when the servo moves | missing 470 µF capacitor or servo fed from the board |
