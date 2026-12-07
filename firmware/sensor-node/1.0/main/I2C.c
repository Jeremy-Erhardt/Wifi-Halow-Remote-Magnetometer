#include "esp_err.h"
#include "esp_check.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "I2C.h"

// ========================================
// I2C BUS CONFIGURATION
// ========================================


static i2c_master_bus_handle_t i2c_bus;


////////////////////////////////////////

static const char *MAIN_TAG = "I2C";


i2c_master_bus_handle_t init_i2c(void)
{
// Configures I2C bus

    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_PORT,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(
        i2c_new_master_bus(&bus_config, &i2c_bus)
    );

    ESP_LOGI(MAIN_TAG, "I2C master bus initialized");
    return i2c_bus;
}



// ========================================
// GENERIC I2C REGISTER WRITE
// ========================================

esp_err_t i2c_write_register(
    i2c_master_dev_handle_t device,
    uint8_t reg,
    uint8_t value)
{
    uint8_t data[2] = {
        reg,
        value
    };

    return i2c_master_transmit(
        device,
        data,
        sizeof(data),
        I2C_TIMEOUT_MS
    );
}

// ========================================
// GENERIC I2C REGISTER READ / WITH SELECTION
// ========================================

esp_err_t i2c_read_register(
    i2c_master_dev_handle_t device,
    uint8_t reg,
    uint8_t *data,
    size_t length)
{
    return i2c_master_transmit_receive(
        device,
        &reg,
        1,
        data,
        length,
        I2C_TIMEOUT_MS
    );
}