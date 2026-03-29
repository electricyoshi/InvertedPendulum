/**
 * @file debug_log.h
 * @brief Lightweight debug logging with per-category enable/disable.
 *
 * Usage from C code:
 *   DEBUG_LOG(LOG_CONTROL, "angle=%.1f cmd=%.3f", angle_deg, command);
 *
 * Toggle categories at runtime from the USB console:
 *   log control on
 *   log timing off
 *   log all on
 *   log               (lists all categories and their on/off state)
 *
 * All categories start DISABLED so the console stays quiet until you
 * explicitly turn on the ones you care about.
 *
 * The macro compiles to nothing when DEBUG_LOG_ENABLED is 0, so you
 * can strip every log call for a release build by adding
 *   -DDEBUG_LOG_ENABLED=0
 * to your compiler flags.
 */
/**
 * @file debug_log.h
 * @brief Per-category debug logging interface.
 *
 * Declares category-based debug logging macros and functions that can be
 * enabled/disabled per category at runtime. Useful for diagnosing issues
 * in specific subsystems without spamming logs with other categories.
 */
#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

#include <stdbool.h>

typedef enum log_category
{
    LOG_CONTROL, /* PID output, angle, motor command          */
    LOG_IMU,     /* Raw accelerometer reads                   */
    LOG_STATE,   /* State-machine transitions (IDLE -> ARMED) */
    LOG_COMMAND, /* Console commands received and responses    */
    LOG_TIMING,  /* Loop period, jitter, missed deadlines     */
    LOG_COUNT    /* Not a real category -- used as array size  */
} log_category_t;

/** Zero-out all enable flags (all categories disabled). */
void debug_log_init(void);

/** Enable or disable a single category. */
void debug_log_enable(log_category_t cat, bool enabled);

/** Check whether a category is currently enabled. */
bool debug_log_is_enabled(log_category_t cat);

/** Return the human-readable name for a category (e.g. "CONTROL"). */
const char *debug_log_category_name(log_category_t cat);

/**
 * Print a formatted log line if the category is enabled.
 *
 * Output format:  [CATEGORY] your message here\n
 * Delivered via fsp_usb_cdc_write() so it goes out over USB CDC.
 */
void debug_log_printf(log_category_t cat, const char *fmt, ...);

/* ------------------------------------------------------------------ */
/* Convenience macro                                                   */
/* ------------------------------------------------------------------ */

#ifndef DEBUG_LOG_ENABLED
#define DEBUG_LOG_ENABLED 1
#endif

#if DEBUG_LOG_ENABLED
#define DEBUG_LOG(cat, fmt, ...) debug_log_printf((cat), (fmt), ##__VA_ARGS__)
#else
#define DEBUG_LOG(cat, fmt, ...) ((void)0)
#endif

#endif /* DEBUG_LOG_H */
