/**
 * @file board_clock.h
 * @brief Board clock configuration interface.
 *
 * Declares clock initialization and time-reading functions for the RA4M1
 * oscillator and timer subsystem.
 */
#ifndef BOARD_CLOCK_H
#define BOARD_CLOCK_H

#include <stdint.h>

uint32_t board_clock_now_us(void);
uint32_t board_clock_period_us(float loop_hz);

#endif
