/* Bridge between CubeMX-generated C (freertos.c) and the C++ application.
 * Each FreeRTOS task created in CubeMX calls one of these and never returns. */

#ifndef APP_RTOS_H
#define APP_RTOS_H

#ifdef __cplusplus
extern "C" {
#endif

void link_task_run(void);       /* High:        MAVLink RX, apply steering/throttle   */
void safety_task_run(void);     /* AboveNormal: link watchdog, obstacle sensor        */
void telemetry_task_run(void);  /* Normal:      HEARTBEAT and telemetry to autopilot  */
void display_task_run(void);    /* Low:         status on the SSD1306                 */

#ifdef __cplusplus
}
#endif

#endif
