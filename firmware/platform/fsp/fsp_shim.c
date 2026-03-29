/**
 * @file fsp_shim.c
 * @brief Renesas FSP hardware abstraction layer shim.
 *
 * Currently stub implementations. This is the single integration point for
 * all Renesas FSP HAL calls (GPIO, PWM, I2C, USB CDC, timers). When FSP is
 * generated, replace stubs here with actual FSP API calls.
 */
#include <stdio.h>
#include <time.h>

#include "platform/fsp/fsp_shim.h"

bool fsp_gpio_write(const char *net_name, bool level)
{
    (void)net_name;
    (void)level;
    return true;
}

bool fsp_pwm_set_duty(const char *channel_name, float duty_0_to_1)
{
    (void)channel_name;
    (void)duty_0_to_1;
    return true;
}

uint32_t fsp_time_us(void)
{
    const clock_t ticks = clock();
    return (uint32_t)((1000000ULL * (unsigned long long)ticks) / (unsigned long long)CLOCKS_PER_SEC);
}

bool fsp_i2c_write_read(uint8_t address,
                        const uint8_t *tx,
                        size_t tx_len,
                        uint8_t *rx,
                        size_t rx_len,
                        uint32_t timeout_ms)
{
    (void)address;
    (void)tx;
    (void)tx_len;
    (void)rx;
    (void)rx_len;
    (void)timeout_ms;
    return false;
}

bool fsp_usb_cdc_write(const char *data, size_t len)
{
    if (data == 0)
    {
        return false;
    }

    return fwrite(data, 1U, len, stdout) == len;
}

size_t fsp_usb_cdc_read(char *buffer, size_t max_len)
{
    (void)buffer;
    (void)max_len;
    return 0U;
}
