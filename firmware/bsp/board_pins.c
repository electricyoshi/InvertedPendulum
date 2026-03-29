/**
 * @file board_pins.c
 * @brief Board pin mapping implementation.
 *
 * Instantiates the canonical pin map for the RA4M1 hardware platform.
 * Scanned from schematics and FSP pin configuration to ensure consistency.
 */
#include "bsp/board_pins.h"

const board_pin_map_t *board_pins_get(void)
{
    static const board_pin_map_t map = {
        // MCU port names
        .i2c0_scl = "P400",      // HardwareOverview canonical
        .i2c0_sda = "P401",      // HardwareOverview canonical
        .imu_int1 = "P104",
        .imu_int2 = "P104",      // TODO: verify second INT net in schematic/FSP pin config
        .motor_in1 = "P100",
        .motor_in2 = "P106",
        .motor_nsleep = "P107",  // HardwareOverview canonical
        .pwr_on_n = "P301",
        .chrg_n = "P302",

        // FSP resource names (configured in FSP pin/resource configurator)
        .motor_in1_res = "M_IN1",
        .motor_in2_res = "M_IN2",
        .motor_nsleep_res = "M_nSLEEP",
        .motor_pwm_res = "MOTOR_PWM",
        .i2c0_res = "I2C0"};

    return &map;
}
