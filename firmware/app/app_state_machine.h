/**
 * @file app_state_machine.h
 * @brief System state machine interface.
 *
 * Declares the state machine types and transition functions. States are:
 * BOOT, IDLE, ARMED, RUNNING, and FAULT. Includes validation and callbacks
 * for state transitions.
 */
#ifndef APP_STATE_MACHINE_H
#define APP_STATE_MACHINE_H

#include <stdbool.h>

typedef enum system_mode
{
    SYSTEM_MODE_BOOT = 0,
    SYSTEM_MODE_IDLE,
    SYSTEM_MODE_ARMED,
    SYSTEM_MODE_RUNNING,
    SYSTEM_MODE_FAULT
} system_mode_t;

typedef struct system_state
{
    system_mode_t mode;
    bool motor_enabled;
    bool fault_latched;
} system_state_t;

void app_state_init(system_state_t *state);
bool app_state_arm(system_state_t *state);
bool app_state_disarm(system_state_t *state);
void app_state_set_fault(system_state_t *state);
bool app_state_clear_fault(system_state_t *state);

/** Return the human-readable name for a mode (e.g. "IDLE", "FAULT"). */
const char *app_state_mode_name(system_mode_t mode);

#endif
