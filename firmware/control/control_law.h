/**
 * @file control_law.h
 * @brief Control law definitions and types.
 *
 * Defines the PID gains structure and other control law constants used by
 * the PID controller.
 */
#ifndef CONTROL_LAW_H
#define CONTROL_LAW_H

typedef struct pid_gains
{
    float kp;
    float ki;
    float kd;
    float integral_limit;
} pid_gains_t;

typedef struct control_config
{
    float loop_hz;
    float output_limit;
    pid_gains_t pid;
} control_config_t;

typedef struct control_input
{
    float angle_rad;
    float setpoint_rad;
} control_input_t;

typedef struct control_state
{
    float previous_error;
    float integral;
} control_state_t;

void control_reset(control_state_t *state);
float control_step(const control_input_t *in, control_state_t *state, const control_config_t *cfg);

#endif
