/**
 * @file app_state_machine.c
 * @brief System state machine with safety-first transitions.
 *
 * State diagram
 * -------------
 *
 *   BOOT --> IDLE <--> ARMED --> RUNNING
 *              ^         |
 *              |         v
 *              +------ FAULT  (latched -- must be explicitly cleared)
 *
 * The motor can ONLY run in ARMED/RUNNING states.  A fault immediately
 * kills motor output and latches -- the user must send "clear_fault"
 * over the console to get back to IDLE.
 */
#include "app/app_state_machine.h"
#include "common/debug_log.h"

/** Helper: return a human-readable string for a mode enum value. */
const char *app_state_mode_name(system_mode_t mode)
{
    switch (mode)
    {
        case SYSTEM_MODE_BOOT:    return "BOOT";
        case SYSTEM_MODE_IDLE:    return "IDLE";
        case SYSTEM_MODE_ARMED:   return "ARMED";
        case SYSTEM_MODE_RUNNING: return "RUNNING";
        case SYSTEM_MODE_FAULT:   return "FAULT";
        default:                  return "???";
    }
}

void app_state_init(system_state_t *state)
{
    if (state == 0)
    {
        return;
    }

    state->mode = SYSTEM_MODE_BOOT;
    state->motor_enabled = false;
    state->fault_latched = false;
}

bool app_state_arm(system_state_t *state)
{
    if ((state == 0) || state->fault_latched)
    {
        return false;
    }

    const system_mode_t prev = state->mode;
    state->mode = SYSTEM_MODE_ARMED;
    state->motor_enabled = true;
    DEBUG_LOG(LOG_STATE, "%s -> ARMED", app_state_mode_name(prev));
    return true;
}

bool app_state_disarm(system_state_t *state)
{
    if (state == 0)
    {
        return false;
    }

    const system_mode_t prev = state->mode;

    if (!state->fault_latched)
    {
        state->mode = SYSTEM_MODE_IDLE;
    }

    state->motor_enabled = false;
    DEBUG_LOG(LOG_STATE, "%s -> %s (disarm)",
              app_state_mode_name(prev),
              app_state_mode_name(state->mode));
    return true;
}

void app_state_set_fault(system_state_t *state)
{
    if (state == 0)
    {
        return;
    }

    const system_mode_t prev = state->mode;
    state->fault_latched = true;
    state->motor_enabled = false;
    state->mode = SYSTEM_MODE_FAULT;
    DEBUG_LOG(LOG_STATE, "%s -> FAULT (latched)", app_state_mode_name(prev));
}

bool app_state_clear_fault(system_state_t *state)
{
    if (state == 0)
    {
        return false;
    }

    state->fault_latched = false;
    state->motor_enabled = false;
    state->mode = SYSTEM_MODE_IDLE;
    DEBUG_LOG(LOG_STATE, "FAULT -> IDLE (cleared)");
    return true;
}
