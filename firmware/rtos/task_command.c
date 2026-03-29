/**
 * @file task_command.c
 * @brief FreeRTOS command processing task.
 *
 * Entry point for the command task. Blocks on USB CDC input and processes
 * commands as they arrive. Will replace synchronous console processing in
 * main.c once FreeRTOS is fully integrated.
 */
#include <math.h>
#include <stdio.h>

#include "app/app_init.h"
#include "app/app_state_machine.h"
#include "app/app_status.h"
#include "common/debug_log.h"
#include "control/control_law.h"
#include "control/control_scheduler.h"
#include "control/fall_detector.h"
#include "drivers/motor_tpm8837/motor_tpm8837.h"
#include "rtos/task_command.h"

/**
 * Format a full internal-state dump for the "dump" console command.
 *
 * This gives students a single snapshot of everything the firmware
 * knows -- useful for debugging without having to add print statements.
 */
static int format_dump(const app_context_t *ctx, char *out, size_t out_len)
{
    return snprintf(out, out_len,
                    "DUMP mode=%s armed=%u fault=%u imu=%u "
                    "pid: kp=%.3f ki=%.3f kd=%.3f integral=%.3f prev_err=%.3f "
                    "angle=%.1f pwm=%.3f "
                    "fall: fallen=%u cnt=%u/%u recover=%u/%u "
                    "timing: period=%luus mean=%luus jitter=%ldus exec=%luus missed=%lu "
                    "loop_hz=%.1f",
                    app_state_mode_name(ctx->system_state.mode),
                    ctx->console_runtime.armed ? 1U : 0U,
                    ctx->system_state.fault_latched ? 1U : 0U,
                    ctx->imu_ready ? 1U : 0U,
                    ctx->control_config.pid.kp,
                    ctx->control_config.pid.ki,
                    ctx->control_config.pid.kd,
                    ctx->control_state.integral,
                    ctx->control_state.previous_error,
                    ctx->angle_deg,
                    ctx->pwm_command,
                    ctx->fall_state.fallen ? 1U : 0U,
                    (unsigned)ctx->fall_state.fall_counter,
                    (unsigned)ctx->fall_config.fall_count_threshold,
                    (unsigned)ctx->fall_state.recover_counter,
                    (unsigned)ctx->fall_config.recover_count_threshold,
                    (unsigned long)ctx->timing_stats.expected_period_us,
                    (unsigned long)control_scheduler_mean_period_us(&ctx->timing_stats),
                    (long)ctx->timing_stats.max_abs_jitter_us,
                    (unsigned long)ctx->timing_stats.max_exec_us,
                    (unsigned long)ctx->timing_stats.missed_deadlines,
                    ctx->control_config.loop_hz);
}

void task_command_handle_line(app_context_t *ctx, const char *line, char *response, size_t response_len)
{
    if ((ctx == 0) || (line == 0) || (response == 0) || (response_len == 0U))
    {
        return;
    }

    DEBUG_LOG(LOG_COMMAND, "rx: %s", line);

    /* Build a fresh status snapshot for the "status" command. */
    system_status_t status;
    app_build_status(ctx, &status);

    /* Capture loop_hz before processing so we can detect a change. */
    const float prev_loop_hz = ctx->control_config.loop_hz;

    const console_result_t result =
        console_process_line(&ctx->console_runtime, &ctx->control_config,
                             &ctx->console_limits, &status, line);

    /* If loop_hz changed, reinitialize the scheduler so timing stats
     * reflect the new period.  Resets jitter/missed-deadline counters,
     * which is intentional -- old stats from a different frequency are
     * not meaningful. */
    if (fabsf(ctx->control_config.loop_hz - prev_loop_hz) > 0.001f)
    {
        control_scheduler_init(&ctx->timing_stats, ctx->control_config.loop_hz);
    }

    switch (result.action)
    {
        case CONSOLE_ACTION_ARM:
            if (ctx->system_state.fault_latched)
            {
                ctx->console_runtime.armed = false;
                (void)snprintf(response, response_len, "ERR fault_latched");
            }
            else
            {
                (void)app_state_arm(&ctx->system_state);
                (void)snprintf(response, response_len, "%s", result.response);
            }
            break;

        case CONSOLE_ACTION_DISARM:
            (void)app_state_disarm(&ctx->system_state);
            motor_disable();
            (void)snprintf(response, response_len, "%s", result.response);
            break;

        case CONSOLE_ACTION_CLEAR_FAULT:
            (void)app_state_clear_fault(&ctx->system_state);
            control_reset(&ctx->control_state);
            fall_detector_reset(&ctx->fall_state);
            motor_disable();
            (void)snprintf(response, response_len, "%s", result.response);
            break;

        case CONSOLE_ACTION_RESET_STATS:
            control_scheduler_init(&ctx->timing_stats, ctx->control_config.loop_hz);
            (void)snprintf(response, response_len, "%s", result.response);
            break;

        case CONSOLE_ACTION_DUMP:
            (void)format_dump(ctx, response, response_len);
            break;

        case CONSOLE_ACTION_NONE:
        default:
            (void)snprintf(response, response_len, "%s", result.response);
            break;
    }

    DEBUG_LOG(LOG_COMMAND, "tx: %s", response);
}
