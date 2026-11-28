#ifndef I2C_H
#define I2C_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

// Bus settings. Match these pins to your actual wiring.
// WARNING: GPIO 5 


#define I2C_PORT          I2C_NUM_0
#define I2C_SDA_GPIO      5
#define I2C_SCL_GPIO      6
#define I2C_CLOCK_HZ      100000
#define I2C_TIMEOUT_MS    1000

i2c_master_bus_handle_t init_i2c(void);

esp_err_t i2c_write_register(
    i2c_master_dev_handle_t device,
    uint8_t reg,
    uint8_t value);

esp_err_t i2c_read_register(
    i2c_master_dev_handle_t device,
    uint8_t reg,
    uint8_t *data,
    size_t length);

#endif // I2C_H
