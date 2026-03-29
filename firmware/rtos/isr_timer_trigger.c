/**
 * @file isr_timer_trigger.c
 * @brief Timer ISR trigger implementation.
 *
 * Implements tick counting and ISR callback for the timer interrupt that
 * drives the control loop. Allows main loop to consume pending ticks
 * asynchronously.
 */
#include "rtos/isr_timer_trigger.h"

static volatile uint32_t s_pending_ticks = 0U;
static volatile uint32_t s_last_tick_us = 0U;

void isr_timer_trigger_init(void)
{
    s_pending_ticks = 0U;
    s_last_tick_us = 0U;
}

void isr_timer_trigger_on_tick(uint32_t now_us)
{
    s_last_tick_us = now_us;
    s_pending_ticks++;
}

bool isr_timer_trigger_try_take(uint32_t *tick_us)
{
    if (s_pending_ticks == 0U)
    {
        return false;
    }

    s_pending_ticks--;

    if (tick_us != 0)
    {
        *tick_us = s_last_tick_us;
    }

    return true;
}
