/**
 * @file fall_detector.h
 * @brief Hysteresis-based fall detection interface.
 *
 * Declares the fall detector types and functions for detecting when the
 * pendulum has fallen beyond recovery threshold.
 */
#ifndef FALL_DETECTOR_H
#define FALL_DETECTOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct fall_detector_config
{
    float fall_angle_deg;
    float recover_angle_deg;
    uint16_t fall_count_threshold;
    uint16_t recover_count_threshold;
} fall_detector_config_t;

typedef struct fall_detector_state
{
    uint16_t fall_counter;
    uint16_t recover_counter;
    bool fallen;
} fall_detector_state_t;

void fall_detector_reset(fall_detector_state_t *state);
bool fall_detector_update(fall_detector_state_t *state, const fall_detector_config_t *cfg, float angle_deg);

#endif
