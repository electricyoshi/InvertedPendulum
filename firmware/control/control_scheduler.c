/**
 * @file control_scheduler.c
 * @brief Control loop timing and jitter statistics.
 *
 * Tracks loop execution time, detects missed deadlines, and accumulates
 * statistics on control loop jitter and timing performance. Used to monitor
 * real-time behavior and identify timing violations.
 */
#include <stdint.h>

#include "bsp/board_clock.h"
#include "control/control_scheduler.h"

static int32_t abs32(int32_t value)
{
    return (value < 0) ? -value : value;
}

void control_scheduler_init(loop_timing_stats_t *stats, float loop_hz)
{
    if (stats == 0)
    {
        return;
    }

    stats->expected_period_us = board_clock_period_us(loop_hz);
    stats->period_sum_us = 0U;
    stats->sample_count = 0U;
    stats->max_exec_us = 0U;
    stats->max_abs_jitter_us = 0;
    stats->missed_deadlines = 0U;
    stats->last_tick_us = 0U;
}

void control_scheduler_record_tick(loop_timing_stats_t *stats, uint32_t tick_us, uint32_t exec_us)
{
    if (stats == 0)
    {
        return;
    }

    if (stats->last_tick_us != 0U)
    {
        const uint32_t period_us = tick_us - stats->last_tick_us;
        stats->period_sum_us += period_us;
        stats->sample_count++;

        const int32_t jitter = (int32_t)period_us - (int32_t)stats->expected_period_us;
        const int32_t abs_jitter = abs32(jitter);
        if (abs_jitter > stats->max_abs_jitter_us)
        {
            stats->max_abs_jitter_us = abs_jitter;
        }
    }

    if (exec_us > stats->max_exec_us)
    {
        stats->max_exec_us = exec_us;
    }

    if (exec_us > stats->expected_period_us)
    {
        stats->missed_deadlines++;
    }

    stats->last_tick_us = tick_us;
}

uint32_t control_scheduler_mean_period_us(const loop_timing_stats_t *stats)
{
    if ((stats == 0) || (stats->sample_count == 0U))
    {
        return 0U;
    }

    return (uint32_t)(stats->period_sum_us / stats->sample_count);
}
