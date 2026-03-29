/**
 * @file i2c_bus.c
 * @brief I2C bus abstraction layer implementation.
 *
 * Provides a backend-agnostic I2C interface that allows drivers (IMU, etc.)
 * to perform read/write transactions without knowing which HAL they're using.
 */
#include "drivers/i2c_bus/i2c_bus.h"

static i2c_write_read_fn_t g_i2c_backend = 0;
static void *g_i2c_backend_ctx = 0;

void i2c_bus_set_backend(i2c_write_read_fn_t fn, void *ctx)
{
    g_i2c_backend = fn;
    g_i2c_backend_ctx = ctx;
}

bool i2c_bus_write_read(uint8_t address,
                        const uint8_t *tx,
                        size_t tx_len,
                        uint8_t *rx,
                        size_t rx_len,
                        uint32_t timeout_ms)
{
    if (g_i2c_backend == 0)
    {
        return false;
    }

    return g_i2c_backend(address, tx, tx_len, rx, rx_len, timeout_ms, g_i2c_backend_ctx);
}
