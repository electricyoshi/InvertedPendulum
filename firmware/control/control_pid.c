/**
 * @file control_pid.c
 * @brief Discrete-time PID controller.
 *
 * How PID works (in plain English)
 * --------------------------------
 * A PID controller looks at the *error* -- the difference between where
 * we WANT the pendulum (setpoint, usually 0 = upright) and where it
 * actually IS (measured angle).  It combines three terms:
 *
 *   P (proportional) -- Push harder when the error is bigger.
 *                        Kp * error
 *
 *   I (integral)     -- If a small error persists over time, accumulate
 *                        it and push a little extra to eliminate it.
 *                        Ki * sum_of_errors_over_time
 *
 *   D (derivative)   -- If the error is changing fast, add damping to
 *                        prevent overshoot.
 *                        Kd * rate_of_change_of_error
 *
 * The output is clamped to [-output_limit, +output_limit] so we never
 * ask the motor for more than it can give.  The integral term is also
 * clamped independently to prevent "windup" -- a situation where the
 * integral grows huge while the pendulum is fallen, and then causes a
 * massive kick when it's lifted back up.
 */
#include <math.h>

#include "common/math_utils.h"
#include "control/control_law.h"

void control_reset(control_state_t *state)
{
    if (state == 0)
    {
        return;
    }

    state->previous_error = 0.0f;
    state->integral = 0.0f;
}

float control_step(const control_input_t *in, control_state_t *state, const control_config_t *cfg)
{
    if ((in == 0) || (state == 0) || (cfg == 0) || (cfg->loop_hz <= 0.001f))
    {
        return 0.0f;
    }

    /* dt is the time between control loop ticks, derived from the loop rate.
     * For 50 Hz, dt = 0.02 seconds.  We need this to scale the integral
     * (error * time) and derivative (error / time) correctly. */
    const float dt = 1.0f / cfg->loop_hz;
    const float error = in->setpoint_rad - in->angle_rad;

    /* Accumulate the integral and clamp it to prevent windup. */
    state->integral += error * dt;
    state->integral = clampf(state->integral, -cfg->pid.integral_limit, cfg->pid.integral_limit);

    /* Backward-difference derivative:  (error_now - error_last) / dt.
     * Simple but can be noisy -- see TODO.md for a low-pass filter idea. */
    const float derivative = (error - state->previous_error) / dt;

    float output = (cfg->pid.kp * error)
                 + (cfg->pid.ki * state->integral)
                 + (cfg->pid.kd * derivative);

    output = clampf(output, -cfg->output_limit, cfg->output_limit);

    state->previous_error = error;
    return output;
}
