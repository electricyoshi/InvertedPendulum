/**
 * @file motor_tpm8837.h
 * @brief TPM8837 motor driver interface.
 *
 * Declares functions to initialize, enable, disable, and set PWM for the
 * motor controller. Used by the control loop to apply correction torque.
 */
#ifndef MOTOR_TPM8837_H
#define MOTOR_TPM8837_H

#include <stdbool.h>

/* Forward declaration of board pin map */
typedef struct board_pin_map board_pin_map_t;

void motor_init(const board_pin_map_t *pins);
void motor_set_enabled(bool enabled);
void motor_set_pwm(float duty_signed);
void motor_disable(void);
float motor_get_last_duty(void);

#endif
