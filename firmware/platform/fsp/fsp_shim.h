/**
 * @file fsp_shim.h
 * @brief Renesas FSP hardware abstraction layer interface.
 *
 * Declares all hardware functions (GPIO, PWM, I2C, USB CDC, timers) as a
 * unified abstraction. Drivers call these functions without knowing the
 * underlying HAL implementation.
 */
#ifndef FSP_SHIM_H
#define FSP_SHIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool fsp_gpio_write(const char *net_name, bool level);
bool fsp_pwm_set_duty(const char *channel_name, float duty_0_to_1);
uint32_t fsp_time_us(void);
bool fsp_i2c_write_read(uint8_t address,
                        const uint8_t *tx,
                        size_t tx_len,
                        uint8_t *rx,
                        size_t rx_len,
                        uint32_t timeout_ms);

bool fsp_usb_cdc_write(const char *data, size_t len);
size_t fsp_usb_cdc_read(char *buffer, size_t max_len);

#endif
