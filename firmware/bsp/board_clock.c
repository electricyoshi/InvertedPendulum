/**
 * @file board_clock.c
 * @brief Board clock configuration implementation.
 *
 * Initializes the RA4M1 system clock and provides time-reading functions
 * for the scheduler and control loop timing.
 */
#include "bsp/board_clock.h"
#include "platform/fsp/fsp_shim.h"

uint32_t board_clock_now_us(void)
{
    return fsp_time_us();
}

uint32_t board_clock_period_us(float loop_hz)
{
    if (loop_hz <= 0.001f)
    {
        return 20000U;
    }

    return (uint32_t)((1000000.0f / loop_hz) + 0.5f);
}
