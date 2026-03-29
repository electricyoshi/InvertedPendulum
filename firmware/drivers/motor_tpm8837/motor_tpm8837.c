/**
 * @file motor_tpm8837.c
 * @brief TPM8837 motor driver implementation.
 *
 * Communicates with the TPM8837 H-bridge to control the motor speed and
 * direction via PWM duty cycle and direction pins (IN1, IN2, nSLEEP).
 * Signed duty cycle (-1.0 to +1.0) is mapped to PWM and polarity.
 */
#include <math.h>

#include "bsp/board_pins.h"
#include "common/math_utils.h"
#include "drivers/motor_tpm8837/motor_tpm8837.h"
#include "platform/fsp/fsp_shim.h"

static bool s_enabled = false;
static float s_last_duty = 0.0f;
static const board_pin_map_t *s_pins = 0;

void motor_init(const board_pin_map_t *pins)
{
    if (pins == 0)
    {
        return;
    }

    s_pins = pins;
    s_enabled = false;
    s_last_duty = 0.0f;
    fsp_gpio_write(s_pins->motor_nsleep_res, false);
    fsp_gpio_write(s_pins->motor_in1_res, false);
    fsp_gpio_write(s_pins->motor_in2_res, false);
    (void)fsp_pwm_set_duty(s_pins->motor_pwm_res, 0.0f);
}

void motor_set_enabled(bool enabled)
{
    s_enabled = enabled;

    if (!s_enabled)
    {
        motor_disable();
        return;
    }

    if (s_pins != 0)
    {
        (void)fsp_gpio_write(s_pins->motor_nsleep_res, true);
    }
}

void motor_set_pwm(float duty_signed)
{
    const float deadband = 0.02f;
    const float duty = clampf(duty_signed, -1.0f, 1.0f);

    if (s_pins == 0)
    {
        return;
    }

    if (!s_enabled || fabsf(duty) < deadband)
    {
        s_last_duty = 0.0f;
        (void)fsp_gpio_write(s_pins->motor_in1_res, false);
        (void)fsp_gpio_write(s_pins->motor_in2_res, false);
        (void)fsp_pwm_set_duty(s_pins->motor_pwm_res, 0.0f);
        return;
    }

    if (duty > 0.0f)
    {
        (void)fsp_gpio_write(s_pins->motor_in1_res, true);
        (void)fsp_gpio_write(s_pins->motor_in2_res, false);
    }
    else
    {
        (void)fsp_gpio_write(s_pins->motor_in1_res, false);
        (void)fsp_gpio_write(s_pins->motor_in2_res, true);
    }

    s_last_duty = duty;
    (void)fsp_pwm_set_duty(s_pins->motor_pwm_res, fabsf(duty));
}

void motor_disable(void)
{
    s_enabled = false;
    s_last_duty = 0.0f;

    if (s_pins == 0)
    {
        return;
    }

    (void)fsp_gpio_write(s_pins->motor_in1_res, false);
    (void)fsp_gpio_write(s_pins->motor_in2_res, false);
    (void)fsp_pwm_set_duty(s_pins->motor_pwm_res, 0.0f);
    (void)fsp_gpio_write(s_pins->motor_nsleep_res, false);
}

float motor_get_last_duty(void)
{
    return s_last_duty;
}
