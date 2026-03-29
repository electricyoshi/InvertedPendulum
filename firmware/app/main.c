/**
 * @file main.c
 * @brief Firmware entry point and super-loop.
 *
 * The main loop does three things on every iteration:
 *   1. Check if it's time for a control tick (deterministic timing).
 *   2. Consume any pending control ticks and run the PID controller.
 *   3. Read incoming USB CDC characters and process complete lines
 *      as console commands.
 *
 * When FreeRTOS is integrated, steps 1-2 move into a timer ISR +
 * dedicated task, and step 3 becomes its own task.  See the rtos/
 * folder for the task entry points that will be used then.
 */
#include <stdint.h>
#include <string.h>

#include "app/app_config.h"
#include "app/app_init.h"
#include "bsp/board_clock.h"
#include "common/debug_log.h"
#include "platform/fsp/fsp_shim.h"
#include "rtos/isr_timer_trigger.h"
#include "rtos/task_command.h"
#include "rtos/task_control.h"

int main(void)
{
    app_context_t app;
    app_init(&app);

    debug_log_init();
    isr_timer_trigger_init();

    uint32_t next_tick_us = board_clock_now_us();

    /* USB CDC line accumulator */
    char line_buf[APP_COMMAND_MAX_LINE];
    size_t line_pos = 0U;

    for (;;)
    {
        /* ---- 1. Deterministic control tick ---- */
        const uint32_t now_us = board_clock_now_us();
        const uint32_t period_us = board_clock_period_us(app.control_config.loop_hz);

        if ((uint32_t)(now_us - next_tick_us) >= period_us)
        {
            /* Advance by one period so we maintain a steady cadence.
             * Using += instead of = now_us prevents timing drift caused
             * by the loop execution time. */
            next_tick_us += period_us;

            /* If we fell far behind (e.g. debugger halt), reset instead
             * of firing a burst of catch-up ticks. */
            if ((uint32_t)(now_us - next_tick_us) > period_us * 3U)
            {
                next_tick_us = now_us;
            }

            isr_timer_trigger_on_tick(now_us);
        }

        /* ---- 2. Consume pending control ticks ---- */
        uint32_t trigger_us = 0U;
        while (isr_timer_trigger_try_take(&trigger_us))
        {
            task_control_on_trigger(&app, trigger_us);
        }

        /* ---- 3. USB CDC command processing ---- */
        char rx_buf[64];
        size_t rx_len = fsp_usb_cdc_read(rx_buf, sizeof(rx_buf));

        for (size_t i = 0U; i < rx_len; i++)
        {
            const char ch = rx_buf[i];

            if (ch == '\n' || ch == '\r')
            {
                if (line_pos > 0U)
                {
                    line_buf[line_pos] = '\0';

                    char response[APP_RESPONSE_MAX_LINE];
                    task_command_handle_line(&app, line_buf, response, sizeof(response));

                    size_t resp_len = strlen(response);
                    fsp_usb_cdc_write(response, resp_len);
                    fsp_usb_cdc_write("\r\n", 2U);

                    line_pos = 0U;
                }
            }
            else if (line_pos < sizeof(line_buf) - 1U)
            {
                line_buf[line_pos++] = ch;
            }
            /* else: line too long -- silently drop extra characters */
        }
    }
}
