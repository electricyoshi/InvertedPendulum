/**
 * @file i2c_bus.h
 * @brief I2C bus abstraction layer interface.
 *
 * Declares a backend-agnostic I2C interface used by all I2C devices (IMU, etc.)
 * so they can be driver- and HAL-agnostic.
 */
#ifndef I2C_BUS_H
#define I2C_BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef bool (*i2c_write_read_fn_t)(uint8_t address,
                                    const uint8_t *tx,
                                    size_t tx_len,
                                    uint8_t *rx,
                                    size_t rx_len,
                                    uint32_t timeout_ms,
                                    void *ctx);

void i2c_bus_set_backend(i2c_write_read_fn_t fn, void *ctx);
bool i2c_bus_write_read(uint8_t address,
                        const uint8_t *tx,
                        size_t tx_len,
                        uint8_t *rx,
                        size_t rx_len,
                        uint32_t timeout_ms);

#endif
