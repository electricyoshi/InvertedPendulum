# FSP Integration Notes

This folder is reserved for e2 studio/FSP generated source and integration glue.

Recommended workflow:
1. Create the RA4M1 + FreeRTOS project in e2 studio.
2. Keep generated HAL/RTOS files under this folder (or symlink here).
3. Implement these hooks in `fsp_shim.c`:
   - GPIO writes for `M_IN1`, `M_IN2`, `M_nSLEEP`
   - PWM duty updates for motor output
   - HW timer timestamp (`fsp_time_us`)
   - USB CDC read/write bridge
4. Wire GPT timer ISR to `isr_timer_trigger_on_tick()`.
