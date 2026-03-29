# FreeRTOS Hooks

Use this folder for FreeRTOS configuration and integration points generated or referenced by FSP.

- Place `FreeRTOSConfig.h` and hook stubs here if your generated project does not already provide them.
- Bind control trigger ISR to `vTaskNotifyGiveFromISR` in `isr_timer_trigger.c` when APP_USE_FREERTOS is enabled.
- Create three high-priority tasks in your startup path:
  - Command task
  - Telemetry task
  - Control task
