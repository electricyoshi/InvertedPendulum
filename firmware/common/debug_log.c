/**
 * @file debug_log.c
 * @brief Per-category debug logging implementation.
 *
 * Implements category-based debug logging with independent enable/disable
 * for each logging category (CONTROL, IMU, STATE, COMMAND, TIMING). Logs
 * are sent over USB CDC if DEBUG_LOG_ENABLED=1 at compile time.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "common/debug_log.h"
#include "platform/fsp/fsp_shim.h"

/* One bool per category -- all start disabled. */
static bool s_enabled[LOG_COUNT];

static const char *s_names[LOG_COUNT] = {
    [LOG_CONTROL] = "CONTROL",
    [LOG_IMU]     = "IMU",
    [LOG_STATE]   = "STATE",
    [LOG_COMMAND] = "COMMAND",
    [LOG_TIMING]  = "TIMING",
};

void debug_log_init(void)
{
    for (int i = 0; i < LOG_COUNT; i++)
    {
        s_enabled[i] = false;
    }
}

void debug_log_enable(log_category_t cat, bool enabled)
{
    if ((int)cat < LOG_COUNT)
    {
        s_enabled[cat] = enabled;
    }
}

bool debug_log_is_enabled(log_category_t cat)
{
    return ((int)cat < LOG_COUNT) && s_enabled[cat];
}

const char *debug_log_category_name(log_category_t cat)
{
    if ((int)cat < LOG_COUNT)
    {
        return s_names[cat];
    }

    return "UNKNOWN";
}

void debug_log_printf(log_category_t cat, const char *fmt, ...)
{
    if ((int)cat >= LOG_COUNT || !s_enabled[cat])
    {
        return;
    }

    char buf[256];
    int offset = snprintf(buf, sizeof(buf), "[%s] ", s_names[cat]);

    if (offset < 0 || (size_t)offset >= sizeof(buf))
    {
        return;
    }

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(buf + offset, sizeof(buf) - (size_t)offset, fmt, args);
    va_end(args);

    if (written < 0)
    {
        return;
    }

    size_t total = (size_t)offset + (size_t)written;

    if (total >= sizeof(buf) - 1U)
    {
        total = sizeof(buf) - 2U;
    }

    buf[total]     = '\n';
    buf[total + 1] = '\0';

    fsp_usb_cdc_write(buf, total + 1);
}
