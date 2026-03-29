/**
 * @file task_control.c
 * @brief FreeRTOS control task implementation.
 *
 * Implements the control loop entry point: read IMU angle, run PID controller,
 * apply motor PWM, and update state machine. Called from a timer ISR at the
 * configured control loop frequency (default 50 Hz).
 */
#include <math.h>

#include "app/app_state_machine.h"
#include "bsp/board_clock.h"
#include "common/debug_log.h"
#include "common/math_utils.h"
#include "control/control_law.h"
#include "control/control_scheduler.h"
#include "control/fall_detector.h"
#include "drivers/imu_lsm6dsox/imu_lsm6dsox.h"
#include "drivers/motor_tpm8837/motor_tpm8837.h"
#include "rtos/task_control.h"

void task_control_on_trigger(app_context_t *ctx, uint32_t tick_us)
{
    if (ctx == 0)
    {
        return;
    }

    const uint32_t t0 = board_clock_now_us();

    /* ---- Read IMU ---- */
    imu_accel_t accel = {0.0f, 0.0f, 0.0f};
    const bool imu_ok = imu_read_accel(&accel);
    ctx->imu_ready = imu_ok;

    if (!imu_ok)
    {
        DEBUG_LOG(LOG_IMU, "read failed -- entering FAULT");
        app_set_fault(ctx);
    }
    else
    {
        DEBUG_LOG(LOG_IMU, "ax=%.3f ay=%.3f az=%.3f", accel.ax_g, accel.ay_g, accel.az_g);

        /* Convert accelerometer vector to tilt angle.
         * atan2(ax, ay) gives us the angle of the pendulum relative to
         * the gravity vector projected onto the X-Y plane.  When the
         * pendulum is perfectly upright, ax ~ 0 and ay ~ 1g, so the
         * angle is ~0. */
        const float angle_rad = atan2f(accel.ax_g, accel.ay_g);
        const float angle_deg = RAD_TO_DEG(angle_rad);
        ctx->angle_deg = angle_deg;

        /* ---- Fall detection ---- */
        if (fall_detector_update(&ctx->fall_state, &ctx->fall_config, angle_deg))
        {
            app_set_fault(ctx);
        }

        /* ---- Motor control ---- */
        if (ctx->console_runtime.armed && !ctx->system_state.fault_latched)
        {
            float command = 0.0f;
            if (fabsf(ctx->console_runtime.manual_motor) > 0.0001f)
            {
                /* Manual/open-loop mode: user typed "motor 0.3" to test
                 * the motor before tuning the PID loop. */
                command = ctx->console_runtime.manual_motor;
            }
            else
            {
                control_input_t input = {
                    .angle_rad = angle_rad,
                    .setpoint_rad = 0.0f,
                };
                command = control_step(&input, &ctx->control_state, &ctx->control_config);
            }

            motor_set_enabled(true);
            motor_set_pwm(command);

            ctx->pwm_command = command;
            ctx->system_state.mode = SYSTEM_MODE_RUNNING;

            DEBUG_LOG(LOG_CONTROL, "angle=%.1f cmd=%.3f", angle_deg, command);
        }
        else
        {
            motor_disable();
            ctx->pwm_command = 0.0f;

            if (!ctx->system_state.fault_latched)
            {
                ctx->system_state.mode = SYSTEM_MODE_IDLE;
            }
        }
    }

    /* ---- Timing statistics ---- */
    const uint32_t exec_us = board_clock_now_us() - t0;
    control_scheduler_record_tick(&ctx->timing_stats, tick_us, exec_us);

    DEBUG_LOG(LOG_TIMING, "exec=%luus jitter=%ldus missed=%lu",
              (unsigned long)exec_us,
              (long)ctx->timing_stats.max_abs_jitter_us,
              (unsigned long)ctx->timing_stats.missed_deadlines);
}
