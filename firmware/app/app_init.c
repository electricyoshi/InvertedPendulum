/**
 * @file app_init.c
 * @brief Application initialization and setup.
 *
 * Initializes the entire system including IMU, motor driver, USB CDC console,
 * state machine, and scheduler. Called once at startup to bring the system
 * from BOOT state to IDLE and ready for operation.
 */
#include <math.h>

#include "app/app_config.h"
#include "app/app_init.h"
#include "app/app_status.h"
#include "bsp/board_pins.h"
#include "drivers/i2c_bus/i2c_bus.h"
#include "drivers/imu_lsm6dsox/imu_lsm6dsox.h"
#include "drivers/motor_tpm8837/motor_tpm8837.h"
#include "platform/fsp/fsp_shim.h"

static bool i2c_backend_adapter(uint8_t address,
                                const uint8_t *tx,
                                size_t tx_len,
                                uint8_t *rx,
                                size_t rx_len,
                                uint32_t timeout_ms,
                                void *ctx)
{
    (void)ctx;
    return fsp_i2c_write_read(address, tx, tx_len, rx, rx_len, timeout_ms);
}

void app_init(app_context_t *ctx)
{
    if (ctx == 0)
    {
        return;
    }

    app_state_init(&ctx->system_state);
    app_state_disarm(&ctx->system_state);

    ctx->control_config.loop_hz = APP_DEFAULT_CONTROL_LOOP_HZ;
    ctx->control_config.output_limit = 1.0f;
    ctx->control_config.pid.kp = APP_DEFAULT_KP;
    ctx->control_config.pid.ki = APP_DEFAULT_KI;
    ctx->control_config.pid.kd = APP_DEFAULT_KD;
    ctx->control_config.pid.integral_limit = APP_DEFAULT_INTEGRAL_LIMIT;

    control_reset(&ctx->control_state);

    ctx->fall_config.fall_angle_deg = APP_DEFAULT_FALL_ANGLE_DEG;
    ctx->fall_config.recover_angle_deg = APP_DEFAULT_RECOVER_ANGLE_DEG;
    ctx->fall_config.fall_count_threshold = APP_DEFAULT_FALL_COUNT;
    ctx->fall_config.recover_count_threshold = APP_DEFAULT_RECOVER_COUNT;
    fall_detector_reset(&ctx->fall_state);

    console_runtime_init(&ctx->console_runtime);
    console_limits_default(&ctx->console_limits);

    control_scheduler_init(&ctx->timing_stats, ctx->control_config.loop_hz);

    ctx->angle_deg = 0.0f;
    ctx->pwm_command = 0.0f;
    ctx->imu_ready = false;

    motor_init(board_pins_get());
    motor_disable();

    i2c_bus_set_backend(i2c_backend_adapter, 0);
    ctx->imu_ready = imu_init();
    ctx->system_state.mode = SYSTEM_MODE_IDLE;
}

void app_build_status(const app_context_t *ctx, system_status_t *out)
{
    if ((ctx == 0) || (out == 0))
    {
        return;
    }

    out->imu_ready   = ctx->imu_ready;
    out->armed       = ctx->console_runtime.armed && !ctx->system_state.fault_latched;
    out->running     = (ctx->system_state.mode == SYSTEM_MODE_RUNNING);
    out->fault       = ctx->system_state.fault_latched;
    out->kp          = ctx->control_config.pid.kp;
    out->ki          = ctx->control_config.pid.ki;
    out->kd          = ctx->control_config.pid.kd;
    out->loop_hz     = ctx->control_config.loop_hz;
    out->angle_deg   = ctx->angle_deg;
    out->pwm_command = ctx->pwm_command;

    out->loop_period_us       = ctx->timing_stats.expected_period_us;
    out->loop_mean_us         = control_scheduler_mean_period_us(&ctx->timing_stats);
    out->loop_max_jitter_us   = (ctx->timing_stats.max_abs_jitter_us < 0)
                                    ? 0U
                                    : (uint32_t)ctx->timing_stats.max_abs_jitter_us;
    out->loop_missed_deadlines = ctx->timing_stats.missed_deadlines;
}

void app_set_fault(app_context_t *ctx)
{
    if (ctx == 0)
    {
        return;
    }

    app_state_set_fault(&ctx->system_state);
    ctx->console_runtime.armed = false;
    motor_disable();
}
