/**
 * @file usb_cdc_console.c
 * @brief USB CDC serial command console implementation.
 *
 * Parses incoming USB CDC data line-by-line, tokenizes commands, dispatches
 * to action handlers (set, get, arm, disarm, etc.), and sends responses back
 * over USB CDC. This is the primary user interface for runtime tuning.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/app_config.h"
#include "common/debug_log.h"
#include "drivers/usb_cdc/usb_cdc_console.h"

static void set_result(console_result_t *result, bool ok, console_action_t action, const char *text)
{
    result->ok = ok;
    result->action = action;
    (void)snprintf(result->response, sizeof(result->response), "%s", text);
}

static bool parse_float_exact(const char *text, float *out)
{
    char *end = 0;
    const float value = strtof(text, &end);

    if ((end == text) || (out == 0))
    {
        return false;
    }

    while ((*end != '\0') && isspace((unsigned char)*end))
    {
        end++;
    }

    if (*end != '\0')
    {
        return false;
    }

    *out = value;
    return true;
}

static bool in_range(float value, float min_value, float max_value)
{
    return (value >= min_value) && (value <= max_value);
}

void console_runtime_init(console_runtime_t *runtime)
{
    if (runtime == 0)
    {
        return;
    }

    runtime->armed = false;
    runtime->manual_motor = 0.0f;
}

void console_limits_default(console_limits_t *limits)
{
    if (limits == 0)
    {
        return;
    }

    limits->min_gain = -2000.0f;
    limits->max_gain = 2000.0f;
    limits->min_loop_hz = APP_MIN_CONTROL_LOOP_HZ;
    limits->max_loop_hz = APP_MAX_CONTROL_LOOP_HZ;
    limits->min_motor_duty = -1.0f;
    limits->max_motor_duty = 1.0f;
}

int console_write_status(char *out, size_t out_len, const system_status_t *status)
{
    if ((out == 0) || (out_len == 0U) || (status == 0))
    {
        return -1;
    }

    return snprintf(out,
                    out_len,
                    "STATUS armed=%u running=%u fault=%u imu=%u kp=%.3f ki=%.3f kd=%.3f loop_hz=%.3f angle_deg=%.3f pwm=%.3f period_us=%lu mean_us=%lu max_jitter_us=%lu missed=%lu",
                    status->armed ? 1U : 0U,
                    status->running ? 1U : 0U,
                    status->fault ? 1U : 0U,
                    status->imu_ready ? 1U : 0U,
                    status->kp,
                    status->ki,
                    status->kd,
                    status->loop_hz,
                    status->angle_deg,
                    status->pwm_command,
                    (unsigned long)status->loop_period_us,
                    (unsigned long)status->loop_mean_us,
                    (unsigned long)status->loop_max_jitter_us,
                    (unsigned long)status->loop_missed_deadlines);
}

/* ------------------------------------------------------------------ */
/* Handle the "log" command family                                     */
/* ------------------------------------------------------------------ */
static void handle_log_command(const char *args, console_result_t *result)
{
    /* "log" with no arguments -- list all categories and their state */
    if (*args == '\0')
    {
        int pos = 0;
        pos += snprintf(result->response + pos, sizeof(result->response) - (size_t)pos,
                        "OK log categories:");
        for (int i = 0; i < LOG_COUNT && pos < (int)sizeof(result->response) - 16; i++)
        {
            pos += snprintf(result->response + pos, sizeof(result->response) - (size_t)pos,
                            " %s=%s",
                            debug_log_category_name((log_category_t)i),
                            debug_log_is_enabled((log_category_t)i) ? "on" : "off");
        }
        result->ok = true;
        result->action = CONSOLE_ACTION_NONE;
        return;
    }

    /* Parse "log <category> <on|off>" */
    char cat_name[16] = {0};
    char on_off[8] = {0};

    if (sscanf(args, "%15s %7s", cat_name, on_off) != 2)
    {
        set_result(result, false, CONSOLE_ACTION_NONE,
                   "ERR usage: log [<category> <on|off>]  categories: control imu state command timing all");
        return;
    }

    bool enable = false;
    if (strcmp(on_off, "on") == 0)
    {
        enable = true;
    }
    else if (strcmp(on_off, "off") == 0)
    {
        enable = false;
    }
    else
    {
        set_result(result, false, CONSOLE_ACTION_NONE, "ERR expected on|off");
        return;
    }

    /* "log all on/off" -- toggle every category */
    if (strcmp(cat_name, "all") == 0)
    {
        for (int i = 0; i < LOG_COUNT; i++)
        {
            debug_log_enable((log_category_t)i, enable);
        }
        (void)snprintf(result->response, sizeof(result->response), "OK log all %s", on_off);
        result->ok = true;
        result->action = CONSOLE_ACTION_NONE;
        return;
    }

    /* Match category name (case-insensitive compare against lowercase) */
    for (int i = 0; i < LOG_COUNT; i++)
    {
        const char *name = debug_log_category_name((log_category_t)i);

        /* Simple case-insensitive compare: convert both to lowercase */
        bool match = true;
        size_t j = 0;
        for (; name[j] != '\0' && cat_name[j] != '\0'; j++)
        {
            if ((char)tolower((unsigned char)name[j]) != (char)tolower((unsigned char)cat_name[j]))
            {
                match = false;
                break;
            }
        }
        if (name[j] != '\0' || cat_name[j] != '\0')
        {
            match = false;
        }

        if (match)
        {
            debug_log_enable((log_category_t)i, enable);
            (void)snprintf(result->response, sizeof(result->response), "OK log %s %s", name, on_off);
            result->ok = true;
            result->action = CONSOLE_ACTION_NONE;
            return;
        }
    }

    set_result(result, false, CONSOLE_ACTION_NONE, "ERR unknown log category");
}

/* ------------------------------------------------------------------ */
/* Main command parser                                                 */
/* ------------------------------------------------------------------ */
console_result_t console_process_line(console_runtime_t *runtime,
                                      control_config_t *cfg,
                                      const console_limits_t *limits,
                                      const system_status_t *status,
                                      const char *line)
{
    console_result_t result = {false, CONSOLE_ACTION_NONE, {0}};

    if ((runtime == 0) || (cfg == 0) || (limits == 0) || (line == 0))
    {
        set_result(&result, false, CONSOLE_ACTION_NONE, "ERR invalid_args");
        return result;
    }

    char input[160] = {0};
    (void)snprintf(input, sizeof(input), "%s", line);

    char *cursor = input;
    while ((*cursor != '\0') && isspace((unsigned char)*cursor))
    {
        cursor++;
    }

    size_t len = strlen(cursor);
    while ((len > 0U) && ((cursor[len - 1U] == '\n') || (cursor[len - 1U] == '\r')))
    {
        cursor[len - 1U] = '\0';
        len--;
    }

    if (*cursor == '\0')
    {
        set_result(&result, false, CONSOLE_ACTION_NONE, "ERR empty");
        return result;
    }

    /* ---- Simple commands (no arguments) ---- */

    if (strcmp(cursor, "help") == 0)
    {
        set_result(&result,
                   true,
                   CONSOLE_ACTION_NONE,
                   "OK commands: help ping echo status arm disarm clear_fault "
                   "set <kp|ki|kd|loop_hz> <value> motor <duty> "
                   "log [<category> <on|off>] dump reset_stats version");
        return result;
    }

    if (strcmp(cursor, "ping") == 0)
    {
        set_result(&result, true, CONSOLE_ACTION_NONE, "OK pong");
        return result;
    }

    if (strcmp(cursor, "version") == 0)
    {
        set_result(&result, true, CONSOLE_ACTION_NONE, "OK version=0.1.0");
        return result;
    }

    if (strcmp(cursor, "status") == 0)
    {
        if ((status == 0) || (console_write_status(result.response, sizeof(result.response), status) < 0))
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR status_unavailable");
        }
        else
        {
            result.ok = true;
            result.action = CONSOLE_ACTION_NONE;
        }
        return result;
    }

    if (strcmp(cursor, "arm") == 0)
    {
        runtime->armed = true;
        set_result(&result, true, CONSOLE_ACTION_ARM, "OK armed");
        return result;
    }

    if (strcmp(cursor, "disarm") == 0)
    {
        runtime->armed = false;
        runtime->manual_motor = 0.0f;
        set_result(&result, true, CONSOLE_ACTION_DISARM, "OK disarmed");
        return result;
    }

    if (strcmp(cursor, "clear_fault") == 0)
    {
        runtime->armed = false;
        runtime->manual_motor = 0.0f;
        set_result(&result, true, CONSOLE_ACTION_CLEAR_FAULT, "OK fault_cleared");
        return result;
    }

    if (strcmp(cursor, "dump") == 0)
    {
        /* Response will be overwritten by task_command with full state dump. */
        set_result(&result, true, CONSOLE_ACTION_DUMP, "OK dump");
        return result;
    }

    if (strcmp(cursor, "reset_stats") == 0)
    {
        set_result(&result, true, CONSOLE_ACTION_RESET_STATS, "OK stats_reset");
        return result;
    }

    /* ---- Commands with arguments ---- */

    if (strncmp(cursor, "echo ", 5U) == 0)
    {
        (void)snprintf(result.response, sizeof(result.response), "OK %s", cursor + 5U);
        result.ok = true;
        result.action = CONSOLE_ACTION_NONE;
        return result;
    }

    if ((strncmp(cursor, "log ", 4U) == 0) || (strcmp(cursor, "log") == 0))
    {
        const char *args = (strlen(cursor) > 4U) ? cursor + 4U : "";
        handle_log_command(args, &result);
        return result;
    }

    if (strncmp(cursor, "set ", 4U) == 0)
    {
        char key[16] = {0};
        char value_text[32] = {0};
        int consumed = 0;

        if ((sscanf(cursor, "set %15s %31s %n", key, value_text, &consumed) != 2) ||
            (cursor[consumed] != '\0'))
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR set_usage");
            return result;
        }

        float value = 0.0f;
        if (!parse_float_exact(value_text, &value))
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR bad_number");
            return result;
        }

        if (strcmp(key, "kp") == 0)
        {
            if (!in_range(value, limits->min_gain, limits->max_gain))
            {
                set_result(&result, false, CONSOLE_ACTION_NONE, "ERR kp_out_of_range");
                return result;
            }
            cfg->pid.kp = value;
            (void)snprintf(result.response, sizeof(result.response), "OK kp=%.3f", value);
            result.ok = true;
            return result;
        }

        if (strcmp(key, "ki") == 0)
        {
            if (!in_range(value, limits->min_gain, limits->max_gain))
            {
                set_result(&result, false, CONSOLE_ACTION_NONE, "ERR ki_out_of_range");
                return result;
            }
            cfg->pid.ki = value;
            (void)snprintf(result.response, sizeof(result.response), "OK ki=%.3f", value);
            result.ok = true;
            return result;
        }

        if (strcmp(key, "kd") == 0)
        {
            if (!in_range(value, limits->min_gain, limits->max_gain))
            {
                set_result(&result, false, CONSOLE_ACTION_NONE, "ERR kd_out_of_range");
                return result;
            }
            cfg->pid.kd = value;
            (void)snprintf(result.response, sizeof(result.response), "OK kd=%.3f", value);
            result.ok = true;
            return result;
        }

        if (strcmp(key, "loop_hz") == 0)
        {
            if (!in_range(value, limits->min_loop_hz, limits->max_loop_hz))
            {
                set_result(&result, false, CONSOLE_ACTION_NONE, "ERR loop_hz_out_of_range");
                return result;
            }
            cfg->loop_hz = value;
            (void)snprintf(result.response, sizeof(result.response), "OK loop_hz=%.3f", value);
            result.ok = true;
            return result;
        }

        set_result(&result, false, CONSOLE_ACTION_NONE, "ERR unknown_set_key");
        return result;
    }

    if (strncmp(cursor, "motor ", 6U) == 0)
    {
        float duty = 0.0f;
        if (!parse_float_exact(cursor + 6U, &duty))
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR bad_number");
            return result;
        }

        if (!runtime->armed)
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR not_armed");
            return result;
        }

        if (!in_range(duty, limits->min_motor_duty, limits->max_motor_duty))
        {
            set_result(&result, false, CONSOLE_ACTION_NONE, "ERR motor_out_of_range");
            return result;
        }

        runtime->manual_motor = duty;
        (void)snprintf(result.response, sizeof(result.response), "OK motor=%.3f", duty);
        result.ok = true;
        return result;
    }

    set_result(&result, false, CONSOLE_ACTION_NONE, "ERR unknown_command");
    return result;
}
