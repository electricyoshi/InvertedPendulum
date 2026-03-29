/**
 * @file task_telemetry.c
 * @brief FreeRTOS telemetry task implementation.
 *
 * Periodically captures system status and sends formatted STATUS messages
 * over USB CDC. Provides real-time monitoring of control loop, angles,
 * PWM output, and error statistics.
 */
#include "drivers/usb_cdc/usb_cdc_console.h"
#include "rtos/task_telemetry.h"

int task_telemetry_format_status(const app_context_t *ctx, char *line_out, size_t line_out_len)
{
    if (ctx == 0)
    {
        return -1;
    }

    return console_write_status(line_out, line_out_len, &ctx->status);
}
