/**
 * @file app_config.h
 * @brief Application compile-time configuration constants.
 *
 * Defines default values for control loop frequency, PID gains, fall detection
 * thresholds, and other tunable parameters. These can be overridden at runtime
 * via console commands.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#ifndef APP_USE_FREERTOS
#define APP_USE_FREERTOS 0
#endif

#define APP_DEFAULT_CONTROL_LOOP_HZ 50.0f
#define APP_MIN_CONTROL_LOOP_HZ 20.0f
#define APP_MAX_CONTROL_LOOP_HZ 400.0f

#define APP_DEFAULT_KP 500.0f
#define APP_DEFAULT_KI 12.0f
#define APP_DEFAULT_KD 0.0f
#define APP_DEFAULT_INTEGRAL_LIMIT 255.0f

#define APP_DEFAULT_FALL_ANGLE_DEG 50.0f
#define APP_DEFAULT_RECOVER_ANGLE_DEG 10.0f
#define APP_DEFAULT_FALL_COUNT 10U
#define APP_DEFAULT_RECOVER_COUNT 10U

#define APP_DEFAULT_PWM_CARRIER_HZ 2500U

#define APP_COMMAND_MAX_LINE 128U
#define APP_RESPONSE_MAX_LINE 192U

#define APP_CONTROL_TASK_STACK_WORDS 512U
#define APP_COMMAND_TASK_STACK_WORDS 512U
#define APP_TELEMETRY_TASK_STACK_WORDS 512U

#endif
