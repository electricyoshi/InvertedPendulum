/**
 * @file task_control.h
 * @brief FreeRTOS control task interface.
 *
 * Declares the control task entry point, which is called by a timer ISR
 * at the control loop frequency to read IMU, run PID, and drive the motor.
 */
#ifndef TASK_CONTROL_H
#define TASK_CONTROL_H

#include <stdint.h>

#include "app/app_init.h"

void task_control_on_trigger(app_context_t *ctx, uint32_t tick_us);

#endif
