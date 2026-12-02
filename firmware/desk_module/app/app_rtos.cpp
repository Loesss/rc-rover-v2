// app_rtos.cpp — the desk module: ArduPilot (SITL) is the brain, this board is the body.
//
//   SITL --MAVLink/UART--> linkTask      : HEARTBEAT (mode, armed), SERVO_OUTPUT_RAW
//                                           -> steering servo (PA6), throttle LEDs (PA1/PA2)
//   safetyTask    : no autopilot HEARTBEAT for 1.5 s -> safe outputs;
//                   IR obstacle appears while armed  -> ask the autopilot for HOLD
//   telemetryTask : our HEARTBEAT (1 Hz) and the obstacle flag (2 Hz) -> autopilot -> QGC
//   displayTask   : link, mode, armed, steering, throttle, obstacle on the SSD1306
//
// USART1 carries MAVLink only, so there is no printf on it: status goes to the display.

#include "app_rtos.h"

#include <cstdio>
#include <cstdint>

#include "main.h"
#include "cmsis_os2.h"
#include "usart.h"
#include "tim.h"
#include "i2c.h"

#include "mavlink_link.hpp"
#include "rover_logic.hpp"
#include "ssd1306.hpp"

// Created by CubeMX in freertos.c
extern "C" {
extern osMutexId_t        stateMutexHandle;
extern osMutexId_t        uartMutexHandle;
extern osMessageQueueId_t rxQueueHandle;
}

namespace {

/* ================= Settings ================= */

constexpr uint32_t LINK_TIMEOUT_MS      = 1500;  // no autopilot HEARTBEAT this long -> safe
constexpr uint32_t SAFETY_PERIOD_MS     = 20;
constexpr uint8_t  IR_DEBOUNCE_SAMPLES  = 3;     // 3 x 20 ms = 60 ms stable
constexpr uint32_t HEARTBEAT_PERIOD_MS  = 1000;
constexpr uint32_t TELEMETRY_PERIOD_MS  = 500;
constexpr uint32_t DISPLAY_PERIOD_MS    = 200;
constexpr uint16_t LED_MAX_DUTY         = 999;   // TIM2 period

/* ================= RAII mutex key ================= */

class MutexLock {
public:
    explicit MutexLock(osMutexId_t m) : m_(m) { osMutexAcquire(m_, osWaitForever); }
    ~MutexLock() { osMutexRelease(m_); }
    MutexLock(const MutexLock &) = delete;
    MutexLock &operator=(const MutexLock &) = delete;
private:
    osMutexId_t m_;
};

/* ================= Shared state (under stateMutex) ================= */

struct ModuleState {
    bool     link_ok     = false;
    bool     armed       = false;
    uint32_t mode        = rover::MODE_MANUAL;
    uint16_t steer_us    = rover::PWM_MID;
    uint16_t throttle_us = rover::PWM_MID;
    bool     obstacle    = false;
    uint32_t messages    = 0;      // valid MAVLink messages received
};

ModuleState        state;
rover::LinkWatchdog watchdog(LINK_TIMEOUT_MS);   // touched only under stateMutex

/* ================= Hardware ================= */

uint8_t rx_byte = 0;
Ssd1306 display(&hi2c1);

void uart_write(const uint8_t *data, uint16_t length)
{
    MutexLock lock(uartMutexHandle);           // several tasks send MAVLink
    HAL_UART_Transmit(&huart1, const_cast<uint8_t *>(data), length, 20);
}

MavlinkLink mav(uart_write);

void apply_outputs(uint16_t steer_us, uint16_t throttle_us)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, rover::clamp_pwm(steer_us));

    const rover::ThrottleOutput t = rover::throttle_to_output(throttle_us, LED_MAX_DUTY);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, t.direction > 0 ? t.duty : 0);   // PA1 forward
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, t.direction < 0 ? t.duty : 0);   // PA2 reverse
}

void apply_safe_outputs()
{
    apply_outputs(rover::PWM_MID, rover::PWM_MID);
}

bool read_obstacle_raw()
{
    // Typical IR obstacle modules pull their output LOW when something is close
    return HAL_GPIO_ReadPin(IR_GPIO_Port, IR_Pin) == GPIO_PIN_RESET;
}

/* ================= Message handling (linkTask) ================= */

bool from_autopilot(const mavlink_message_t &m)
{
    return m.sysid == MavlinkLink::TARGET_SYSID && m.compid == MavlinkLink::TARGET_COMPID;
}

void handle_message(const mavlink_message_t &m)
{
    if (!from_autopilot(m)) {
        return;                                  // ignore ground stations and other components
    }

    switch (m.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT: {
        mavlink_heartbeat_t hb;
        mavlink_msg_heartbeat_decode(&m, &hb);
        MutexLock lock(stateMutexHandle);
        watchdog.on_heartbeat(osKernelGetTickCount());
        state.link_ok = true;
        state.armed   = rover::is_armed(hb.base_mode);
        state.mode    = hb.custom_mode;
        state.messages++;
        break;
    }
    case MAVLINK_MSG_ID_SERVO_OUTPUT_RAW: {
        mavlink_servo_output_raw_t so;
        mavlink_msg_servo_output_raw_decode(&m, &so);
        bool link_ok;
        {
            MutexLock lock(stateMutexHandle);
            state.steer_us    = so.servo1_raw;  // output 1: ground steering
            state.throttle_us = so.servo3_raw;  // output 3: throttle
            state.messages++;
            link_ok = state.link_ok;
        }
        if (link_ok) {
            apply_outputs(so.servo1_raw, so.servo3_raw);
        }
        break;
    }
    default:
        break;
    }
}

} // namespace

/* ================= Tasks ================= */

extern "C" void link_task_run(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
    apply_safe_outputs();

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);

    mavlink_message_t msg;
    for (;;) {
        uint8_t byte;
        osMessageQueueGet(rxQueueHandle, &byte, nullptr, osWaitForever);  // sleep until a byte
        if (mav.parse(byte, msg)) {
            handle_message(msg);
        }
    }
}

extern "C" void safety_task_run(void)
{
    rover::Debouncer ir(IR_DEBOUNCE_SAMPLES);
    bool last_obstacle = false;
    uint32_t next_wake = osKernelGetTickCount();

    for (;;) {
        const uint32_t now = osKernelGetTickCount();

        // 1. Link watchdog
        bool went_lost = false;
        bool armed;
        uint32_t mode;
        {
            MutexLock lock(stateMutexHandle);
            if (state.link_ok && watchdog.is_lost(now)) {
                state.link_ok = false;
                state.armed   = false;
                went_lost = true;
            }
            armed = state.armed;
            mode  = state.mode;
        }
        if (went_lost) {
            apply_safe_outputs();
        }

        // 2. Obstacle sensor: act on the moment it appears
        const bool obstacle = ir.update(read_obstacle_raw());
        const bool appeared = obstacle && !last_obstacle;
        last_obstacle = obstacle;
        {
            MutexLock lock(stateMutexHandle);
            state.obstacle = obstacle;
        }
        if (rover::should_request_hold(appeared, armed, mode)) {
            mav.request_mode(rover::MODE_HOLD);
            mav.send_statustext(MAV_SEVERITY_WARNING, "Desk module: obstacle, HOLD");
        }

        next_wake += SAFETY_PERIOD_MS;
        osDelayUntil(next_wake);
    }
}

extern "C" void telemetry_task_run(void)
{
    uint32_t next_wake = osKernelGetTickCount();
    uint32_t last_heartbeat = 0;
    bool announced = false;

    for (;;) {
        const uint32_t now = osKernelGetTickCount();

        if (now - last_heartbeat >= HEARTBEAT_PERIOD_MS) {
            last_heartbeat = now;
            mav.send_heartbeat();
            if (!announced) {
                mav.send_statustext(MAV_SEVERITY_INFO, "Desk module online");
                announced = true;
            }
        }

        bool obstacle;
        {
            MutexLock lock(stateMutexHandle);
            obstacle = state.obstacle;
        }
        mav.send_named_float("obstacle", obstacle ? 1.0f : 0.0f, now);

        next_wake += TELEMETRY_PERIOD_MS;
        osDelayUntil(next_wake);
    }
}

extern "C" void display_task_run(void)
{
    display.init();

    uint32_t next_wake = osKernelGetTickCount();
    for (;;) {
        ModuleState s;
        {
            MutexLock lock(stateMutexHandle);
            s = state;                                // snapshot, key released at once
        }

        char line[24];
        display.clear();
        display.text(4, 4, "RC ROVER");
        display.text(76, 4, s.link_ok ? "LINK OK" : "NO LINK");
        display.hline(0, 15, Ssd1306::WIDTH);

        std::snprintf(line, sizeof(line), "%s %s", rover::mode_name(s.mode), s.armed ? "ARMED" : "DISARMED");
        display.text(4, 20, line);
        std::snprintf(line, sizeof(line), "STEER: %u", s.steer_us);
        display.text(4, 31, line);
        std::snprintf(line, sizeof(line), "THR: %u", s.throttle_us);
        display.text(4, 42, line);
        std::snprintf(line, sizeof(line), "OBST: %s MSG: %lu", s.obstacle ? "YES" : "NO",
                      static_cast<unsigned long>(s.messages % 100000));
        display.text(4, 53, line);
        display.update();

        next_wake += DISPLAY_PERIOD_MS;
        osDelayUntil(next_wake);
    }
}

/* ================= UART interrupt callbacks ================= */

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        osMessageQueuePut(rxQueueHandle, &rx_byte, 0, 0);   // ISR: never wait
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}

extern "C" void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        HAL_UART_Receive_IT(&huart1, &rx_byte, 1);          // overrun/noise: keep receiving
    }
}
