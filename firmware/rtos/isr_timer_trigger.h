/**
 * @file isr_timer_trigger.h
 * @brief Timer ISR trigger interface.
 *
 * Declares the timer ISR callback function and tick counting interface used
 * to drive the control loop at deterministic intervals.
 */
#ifndef ISR_TIMER_TRIGGER_H
#define ISR_TIMER_TRIGGER_H

#include <stdbool.h>
#include <stdint.h>

void isr_timer_trigger_init(void);
void isr_timer_trigger_on_tick(uint32_t now_us);
bool isr_timer_trigger_try_take(uint32_t *tick_us);

#endif
