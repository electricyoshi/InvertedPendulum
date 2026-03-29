/**
 * @file control_scheduler.h
 * @brief Control loop timing statistics interface.
 *
 * Declares types and functions for tracking control loop timing, deadline
 * misses, and jitter metrics.
 */
#ifndef CONTROL_SCHEDULER_H
#define CONTROL_SCHEDULER_H

#include <stdint.h>

typedef struct loop_timing_stats
{
    uint32_t expected_period_us;
    uint64_t period_sum_us;
    uint32_t sample_count;
    uint32_t max_exec_us;
    int32_t max_abs_jitter_us;
    uint32_t missed_deadlines;
    uint32_t last_tick_us;
} loop_timing_stats_t;

void control_scheduler_init(loop_timing_stats_t *stats, float loop_hz);
void control_scheduler_record_tick(loop_timing_stats_t *stats, uint32_t tick_us, uint32_t exec_us);
uint32_t control_scheduler_mean_period_us(const loop_timing_stats_t *stats);

#endif
