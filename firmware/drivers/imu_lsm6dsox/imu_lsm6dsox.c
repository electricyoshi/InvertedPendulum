/**
 * @file imu_lsm6dsox.c
 * @brief LSM6DSOX 6-axis IMU driver.
 *
 * Communicates with the LSM6DSOX accelerometer via I2C, reads raw acceleration
 * data, and converts it to gravitational units (g). Provides angle calculation
 * via atan2 on X/Z acceleration for pendulum state estimation.
 */
#include <stdint.h>

#include "drivers/i2c_bus/i2c_bus.h"
#include "drivers/imu_lsm6dsox/imu_lsm6dsox.h"

#define IMU_ADDR_7BIT 0x6AU
#define WHO_AM_I_REG 0x0FU
#define CTRL1_XL_REG 0x10U
#define CTRL2_G_REG 0x11U
#define OUTX_L_A_REG 0x28U

#define WHO_AM_I_EXPECTED 0x6CU
#define I2C_TIMEOUT_MS 10U

static bool read_register(uint8_t reg, uint8_t *value)
{
    return i2c_bus_write_read(IMU_ADDR_7BIT, &reg, 1U, value, 1U, I2C_TIMEOUT_MS);
}

static bool write_register(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = {reg, value};
    return i2c_bus_write_read(IMU_ADDR_7BIT, tx, 2U, 0, 0U, I2C_TIMEOUT_MS);
}

bool imu_init(void)
{
    uint8_t who_am_i = 0U;
    if (!read_register(WHO_AM_I_REG, &who_am_i))
    {
        return false;
    }

    if (who_am_i != WHO_AM_I_EXPECTED)
    {
        return false;
    }

    // 104 Hz ODR, +-2 g accelerometer.
    if (!write_register(CTRL1_XL_REG, 0x40U))
    {
        return false;
    }

    // 104 Hz ODR gyroscope (kept enabled for future extension).
    if (!write_register(CTRL2_G_REG, 0x40U))
    {
        return false;
    }

    return true;
}

bool imu_read_accel(imu_accel_t *out)
{
    if (out == 0)
    {
        return false;
    }

    uint8_t rx[6] = {0};
    const uint8_t start_reg = OUTX_L_A_REG;

    if (!i2c_bus_write_read(IMU_ADDR_7BIT, &start_reg, 1U, rx, sizeof(rx), I2C_TIMEOUT_MS))
    {
        return false;
    }

    const int16_t ax_raw = (int16_t)((uint16_t)rx[0] | ((uint16_t)rx[1] << 8U));
    const int16_t ay_raw = (int16_t)((uint16_t)rx[2] | ((uint16_t)rx[3] << 8U));
    const int16_t az_raw = (int16_t)((uint16_t)rx[4] | ((uint16_t)rx[5] << 8U));

    // FS=+-2 g: 0.061 mg/LSB.
    const float scale = 0.061f / 1000.0f;
    out->ax_g = (float)ax_raw * scale;
    out->ay_g = (float)ay_raw * scale;
    out->az_g = (float)az_raw * scale;

    return true;
}
