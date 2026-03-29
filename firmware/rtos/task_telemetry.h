/**
 * @file task_telemetry.h
 * @brief FreeRTOS telemetry task interface.
 *
 * Declares the telemetry task entry point and status formatting function.
 */
#ifndef TASK_TELEMETRY_H
#define TASK_TELEMETRY_H

#include <stddef.h>

#include "app/app_init.h"

int task_telemetry_format_status(const app_context_t *ctx, char *line_out, size_t line_out_len);

#endif
