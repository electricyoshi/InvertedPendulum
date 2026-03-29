/**
 * @file usb_cdc_console.h
 * @brief USB CDC serial console interface.
 *
 * Defines the command parser interface and types for communicating with the
 * user over USB CDC serial. Includes command structure, response format, and
 * action enum for dispatching commands.
 */
#ifndef USB_CDC_CONSOLE_H
#define USB_CDC_CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app/app_status.h"
#include "control/control_law.h"

/**
 * @brief Runtime console state -- only what isn't already in control_config.
 *
 * PID gains and loop_hz live in control_config_t (the single source of
 * truth).  This struct holds the two console-owned fields that have no
 * equivalent in the control layer.
 */
typedef struct console_runtime
{
    bool armed;
    float manual_motor;
} console_runtime_t;

typedef struct console_limits
{
    float min_gain;
    float max_gain;
    float min_loop_hz;
    float max_loop_hz;
    float min_motor_duty;
    float max_motor_duty;
} console_limits_t;

typedef enum console_action
{
    CONSOLE_ACTION_NONE = 0,
    CONSOLE_ACTION_ARM,
    CONSOLE_ACTION_DISARM,
    CONSOLE_ACTION_CLEAR_FAULT,
    CONSOLE_ACTION_RESET_STATS,
    CONSOLE_ACTION_DUMP
} console_action_t;

typedef struct console_result
{
    bool ok;
    console_action_t action;
    char response[192];
} console_result_t;

void console_runtime_init(console_runtime_t *runtime);
void console_limits_default(console_limits_t *limits);

/**
 * Parse and execute one console line.
 *
 * @param runtime  Console-owned state (armed flag, manual motor duty).
 * @param cfg      Control configuration -- set commands write here directly.
 * @param limits   Validation bounds for numeric parameters.
 * @param status   Current system snapshot used by the "status" command.
 * @param line     Null-terminated input line.
 */
console_result_t console_process_line(console_runtime_t *runtime,
                                      control_config_t *cfg,
                                      const console_limits_t *limits,
                                      const system_status_t *status,
                                      const char *line);

int console_write_status(char *out, size_t out_len, const system_status_t *status);

#endif
