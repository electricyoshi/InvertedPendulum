/**
 * @file app_init.h
 * @brief Application context and initialization interface.
 *
 * Defines the central app_context_t structure that holds all system state,
 * including control configuration, system status, runtime statistics, and
 * handles to all hardware drivers. Also declares the app_init() function.
 */
#ifndef APP_INIT_H
#define APP_INIT_H

#include <stdbool.h>

#include "app/app_state_machine.h"
#include "app/app_status.h"
#include "control/control_law.h"
#include "control/control_scheduler.h"
#include "control/fall_detector.h"
#include "drivers/usb_cdc/usb_cdc_console.h"

typedef struct app_context
{
    system_state_t system_state;

    control_config_t control_config;
    control_state_t control_state;

    fall_detector_config_t fall_config;
    fall_detector_state_t fall_state;

    loop_timing_stats_t timing_stats;

    console_runtime_t console_runtime;
    console_limits_t console_limits;

    /* Live measurement cache -- updated each control tick by task_control. */
    float angle_deg;
    float pwm_command;
    bool imu_ready;
} app_context_t;

void app_init(app_context_t *ctx);

/**
 * Build a point-in-time status snapshot from the canonical context fields.
 * Call this whenever you need a system_status_t -- do not cache the result.
 */
void app_build_status(const app_context_t *ctx, system_status_t *out);

void app_set_fault(app_context_t *ctx);

#endif
