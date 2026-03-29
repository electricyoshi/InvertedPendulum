/**
 * @file imu_lsm6dsox.h
 * @brief LSM6DSOX 6-axis IMU driver interface.
 *
 * Declares the IMU acceleration readout and angle calculation functions.
 * The IMU provides the only angle estimate used by the control loop.
 */
#ifndef IMU_LSM6DSOX_H
#define IMU_LSM6DSOX_H

#include <stdbool.h>

typedef struct imu_accel
{
    float ax_g;
    float ay_g;
    float az_g;
} imu_accel_t;

bool imu_init(void);
bool imu_read_accel(imu_accel_t *out);

#endif
