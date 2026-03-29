/**
 * @file board_pins.h
 * @brief Canonical pin mapping for the RA4M1 inverted pendulum board.
 *
 * Centralizes all port/pin assignments (I2C, IMU interrupts, motor control,
 * power management). Drivers should query this mapping rather than hardcoding
 * pin names.
 */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

typedef struct board_pin_map
{
    // MCU port names
    const char *i2c0_scl;
    const char *i2c0_sda;
    const char *imu_int1;
    const char *imu_int2;

    const char *motor_in1;
    const char *motor_in2;
    const char *motor_nsleep;

    const char *pwr_on_n;
    const char *chrg_n;

    // FSP resource names (for hardware abstraction layer)
    const char *motor_in1_res;
    const char *motor_in2_res;
    const char *motor_nsleep_res;
    const char *motor_pwm_res;

    const char *i2c0_res;
} board_pin_map_t;

const board_pin_map_t *board_pins_get(void);

#endif
