/**
 * @file task_command.h
 * @brief FreeRTOS command task interface.
 *
 * Declares the entry point for the command processing task.
 */
#ifndef TASK_COMMAND_H
#define TASK_COMMAND_H

#include <stddef.h>

#include "app/app_init.h"

void task_command_handle_line(app_context_t *ctx, const char *line, char *response, size_t response_len);

#endif
