/**
 * @file fall_detector.c
 * @brief Hysteresis-based fall detection for pendulum safety.
 *
 * Why hysteresis?
 * ---------------
 * If we used a single threshold ("fallen when angle > 50 degrees"),
 * the pendulum would rapidly toggle between "fallen" and "not fallen"
 * when it wobbles near that boundary.  Instead we use TWO thresholds:
 *
 *   - FALL  threshold (50 deg): angle must exceed this for N consecutive
 *     samples before we declare a fall.
 *   - RECOVER threshold (10 deg): angle must be BELOW this for M
 *     consecutive samples before we clear the fall.
 *
 * The wide gap between 50 and 10 degrees, plus the sample counters,
 * prevents chattering and gives a clean, reliable fall signal.
 */
#include <math.h>

#include "control/fall_detector.h"

void fall_detector_reset(fall_detector_state_t *state)
{
    if (state == 0)
    {
        return;
    }

    state->fall_counter = 0U;
    state->recover_counter = 0U;
    state->fallen = false;
}

bool fall_detector_update(fall_detector_state_t *state, const fall_detector_config_t *cfg, float angle_deg)
{
    if ((state == 0) || (cfg == 0))
    {
        return true;
    }

    const float abs_angle = fabsf(angle_deg);

    if (abs_angle > cfg->fall_angle_deg)
    {
        if (state->fall_counter < cfg->fall_count_threshold)
        {
            state->fall_counter++;
        }
        state->recover_counter = 0U;

        if (state->fall_counter >= cfg->fall_count_threshold)
        {
            state->fallen = true;
        }
    }
    else if (abs_angle < cfg->recover_angle_deg)
    {
        if (state->recover_counter < cfg->recover_count_threshold)
        {
            state->recover_counter++;
        }

        if (state->recover_counter >= cfg->recover_count_threshold)
        {
            state->fallen = false;
            state->fall_counter = 0U;
        }
    }
    else
    {
        state->fall_counter = 0U;
        state->recover_counter = 0U;
    }

    return state->fallen;
}
