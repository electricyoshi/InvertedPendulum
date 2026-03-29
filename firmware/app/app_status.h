/**
 * @file app_status.h
 * @brief System status snapshot for telemetry and monitoring.
 *
 * Defines system_status_t, which captures the current state of the system
 * including angles, PWM duty, control loop statistics, and error counters.
 * This is used for periodic STATUS reports sent over USB CDC.
 */
#ifndef APP_STATUS_H
#define APP_STATUS_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Point-in-time snapshot of system state for status reporting.
 *
 * Built on demand by app_build_status() from the canonical sources
 * (control_config, system_state, timing_stats, and the live measurement
 * cache in app_context_t).  Not stored as a persistent field -- callers
 * create a local copy when they need it.
 */
typedef struct system_status
{
    bool imu_ready;
    bool armed;
    bool running;
    bool fault;

    float kp;
    float ki;
    float kd;
    float loop_hz;
    float angle_deg;
    float pwm_command;

    uint32_t loop_period_us;
    uint32_t loop_mean_us;
    uint32_t loop_max_jitter_us;
    uint32_t loop_missed_deadlines;
} system_status_t;

#endif
