
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_check.h"
#include "esp_log.h"
#include "driver/i2c_master.h"

// ========================================
// I2C BUS CONFIGURATION
// ========================================

#define I2C_SDA_GPIO        5
#define I2C_SCL_GPIO        6
#define I2C_PORT            I2C_NUM_0
#define I2C_CLOCK_HZ        100000
#define I2C_TIMEOUT_MS      1000

// ========================================
// RM3100 CONFIGURATION
// ========================================

#define RM3100_ADDR         0x20

#define RM3100_REG_CMM      0x01
#define RM3100_REG_CCX      0x04
#define RM3100_REG_TMRC     0x0B
#define RM3100_REG_MX       0x24
#define RM3100_REG_STATUS   0x34
#define RM3100_REG_REVID    0x36

#define RM3100_CYCLE_COUNT  200
#define RM3100_RATE         0x98
#define RM3100_CMM_XYZ      0x79

// ========================================
// MCP9808 CONFIGURATION
// ========================================

#define MCP9808_ADDR          0x18

#define MCP9808_REG_CONFIG    0x01
#define MCP9808_REG_TEMP      0x05
#define MCP9808_REG_MANUF_ID  0x06
#define MCP9808_REG_DEVICE_ID 0x07
#define MCP9808_REG_RES       0x08

#define MCP9808_MANUF_ID      0x0054
#define MCP9808_RESOLUTION    0x03

// ========================================
// LOGGING TAGS
// ========================================

static const char *MAIN_TAG = "SENSORS";
static const char *RM_TAG   = "RM3100";
static const char *MCP_TAG  = "MCP9808";

// ========================================
// I2C HANDLES
// ========================================

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t rm3100;
static i2c_master_dev_handle_t mcp9808;

// ========================================
// INITIALIZE I2C BUS
// ========================================

static void init_i2c(void)
{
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

    // RM3100 device configuration
    i2c_device_config_t rm3100_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = RM3100_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            i2c_bus,
            &rm3100_config,
            &rm3100
        )
    );

    // MCP9808 device configuration
    i2c_device_config_t mcp9808_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MCP9808_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            i2c_bus,
            &mcp9808_config,
            &mcp9808
        )
    );

    ESP_LOGI(MAIN_TAG, "I2C bus initialized");
    ESP_LOGI(MAIN_TAG, "SDA: GPIO%d", I2C_SDA_GPIO);
    ESP_LOGI(MAIN_TAG, "SCL: GPIO%d", I2C_SCL_GPIO);
}

// ========================================
// GENERIC I2C REGISTER WRITE
// ========================================

static esp_err_t i2c_write_register(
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
// GENERIC I2C REGISTER READ
// ========================================

static esp_err_t i2c_read_register(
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

// ========================================
// CONVERT SIGNED 24-BIT DATA
// ========================================

static int32_t convert_24bit(
    const uint8_t *data)
{
    uint32_t value =
        ((uint32_t)data[0] << 16) |
        ((uint32_t)data[1] << 8) |
        (uint32_t)data[2];

    // Sign extension
    if (value & 0x800000) {
        value |= 0xFF000000;
    }

    return (int32_t)value;
}

// ========================================
// INITIALIZE RM3100
// ========================================

static esp_err_t init_rm3100(void)
{
    uint8_t revision = 0;

    // Read revision ID
    ESP_RETURN_ON_ERROR(
        i2c_read_register(
            rm3100,
            RM3100_REG_REVID,
            &revision,
            1
        ),
        RM_TAG,
        "Failed to read revision"
    );

    ESP_LOGI(
        RM_TAG,
        "Revision: 0x%02X",
        revision
    );

    // Disable continuous measurement
    ESP_RETURN_ON_ERROR(
        i2c_write_register(
            rm3100,
            RM3100_REG_CMM,
            0x00
        ),
        RM_TAG,
        "Failed to disable CMM"
    );

    // Set X, Y, Z cycle counts to 200
    uint8_t cycle_config[] = {
        RM3100_REG_CCX,
        0x00, 0xC8,
        0x00, 0xC8,
        0x00, 0xC8
    };

    ESP_RETURN_ON_ERROR(
        i2c_master_transmit(
            rm3100,
            cycle_config,
            sizeof(cycle_config),
            I2C_TIMEOUT_MS
        ),
        RM_TAG,
        "Failed to configure cycle counts"
    );

    // Set measurement rate
    ESP_RETURN_ON_ERROR(
        i2c_write_register(
            rm3100,
            RM3100_REG_TMRC,
            RM3100_RATE
        ),
        RM_TAG,
        "Failed to configure measurement rate"
    );

    // Enable continuous XYZ measurements
    ESP_RETURN_ON_ERROR(
        i2c_write_register(
            rm3100,
            RM3100_REG_CMM,
            RM3100_CMM_XYZ
        ),
        RM_TAG,
        "Failed to enable continuous mode"
    );

    ESP_LOGI(
        RM_TAG,
        "Configured: XYZ, cycle count 200"
    );

    return ESP_OK;
}

// ========================================
// INITIALIZE MCP9808
// ========================================

static esp_err_t init_mcp9808(void)
{
    uint8_t manufacturer[2];

    // Read manufacturer ID
    ESP_RETURN_ON_ERROR(
        i2c_read_register(
            mcp9808,
            MCP9808_REG_MANUF_ID,
            manufacturer,
            2
        ),
        MCP_TAG,
        "Failed to read manufacturer ID"
    );

    uint16_t manufacturer_id =
        ((uint16_t)manufacturer[0] << 8) |
        manufacturer[1];

    ESP_LOGI(
        MCP_TAG,
        "Manufacturer ID: 0x%04X",
        manufacturer_id
    );

    if (manufacturer_id != MCP9808_MANUF_ID) {
        ESP_LOGE(
            MCP_TAG,
            "Invalid manufacturer ID"
        );
        return ESP_ERR_INVALID_RESPONSE;
    }

    // Read device ID and revision
    uint8_t device_id[2];

    ESP_RETURN_ON_ERROR(
        i2c_read_register(
            mcp9808,
            MCP9808_REG_DEVICE_ID,
            device_id,
            2
        ),
        MCP_TAG,
        "Failed to read device ID"
    );

    ESP_LOGI(
        MCP_TAG,
        "Device ID: 0x%02X, Revision: 0x%02X",
        device_id[0],
        device_id[1]
    );

    // Normal operating mode
    // MCP9808 configuration register is 16-bit
    uint8_t config_data[] = {
        MCP9808_REG_CONFIG,
        0x00,
        0x00
    };

    ESP_RETURN_ON_ERROR(
        i2c_master_transmit(
            mcp9808,
            config_data,
            sizeof(config_data),
            I2C_TIMEOUT_MS
        ),
        MCP_TAG,
        "Failed to configure operating mode"
    );

    // Highest temperature resolution
    ESP_RETURN_ON_ERROR(
        i2c_write_register(
            mcp9808,
            MCP9808_REG_RES,
            MCP9808_RESOLUTION
        ),
        MCP_TAG,
        "Failed to set resolution"
    );

    ESP_LOGI(
        MCP_TAG,
        "Configured: 0.0625 C resolution"
    );

    return ESP_OK;
}

// ========================================
// READ RM3100 MAGNETIC FIELD
// ========================================

static esp_err_t read_magnetic_field(
    int32_t *x,
    int32_t *y,
    int32_t *z)
{
    uint8_t data[9];

    esp_err_t err = i2c_read_register(
        rm3100,
        RM3100_REG_MX,
        data,
        sizeof(data)
    );

    if (err != ESP_OK) {
        return err;
    }

    *x = convert_24bit(&data[0]);
    *y = convert_24bit(&data[3]);
    *z = convert_24bit(&data[6]);

    return ESP_OK;
}

// ========================================
// READ MCP9808 TEMPERATURE
// ========================================

static esp_err_t read_temperature(
    float *temperature)
{
    uint8_t data[2];

    esp_err_t err = i2c_read_register(
        mcp9808,
        MCP9808_REG_TEMP,
        data,
        2
    );

    if (err != ESP_OK) {
        return err;
    }

    // Combine two bytes
    uint16_t raw =
        ((uint16_t)data[0] << 8) |
        data[1];

    // Remove alert flags
    uint16_t temp_data = raw & 0x0FFF;

    // Convert to degrees Celsius
    float temp_c = temp_data * 0.0625f;

    // Handle negative temperatures
    if (raw & 0x1000) {
        temp_c -= 256.0f;
    }

    *temperature = temp_c;

    return ESP_OK;
}

// ========================================
// MAIN APPLICATION
// ========================================

void app_main(void)
{
    ESP_LOGI(
        MAIN_TAG,
        "Starting RM3100 + MCP9808 test"
    );

    // Initialize shared I2C bus
    init_i2c();

    // Check RM3100
    esp_err_t err = i2c_master_probe(
        i2c_bus,
        RM3100_ADDR,
        I2C_TIMEOUT_MS
    );

    if (err != ESP_OK) {
        ESP_LOGE(
            RM_TAG,
            "Sensor not detected at 0x%02X",
            RM3100_ADDR
        );
        return;
    }

    // Check MCP9808
    err = i2c_master_probe(
        i2c_bus,
        MCP9808_ADDR,
        I2C_TIMEOUT_MS
    );

    if (err != ESP_OK) {
        ESP_LOGE(
            MCP_TAG,
            "Sensor not detected at 0x%02X",
            MCP9808_ADDR
        );
        return;
    }

    ESP_LOGI(
        MAIN_TAG,
        "Both I2C sensors detected"
    );

    // Initialize sensors
    ESP_ERROR_CHECK(init_rm3100());
    ESP_ERROR_CHECK(init_mcp9808());

    // Allow measurements to begin
    vTaskDelay(pdMS_TO_TICKS(500));

    // ====================================
    // SENSOR READING LOOP
    // ====================================

    while (1) {
        int32_t x = 0;
        int32_t y = 0;
        int32_t z = 0;

        float temperature = 0.0f;

        // Read RM3100
        uint8_t status = 0;

        esp_err_t mag_err = i2c_read_register(
            rm3100,
            RM3100_REG_STATUS,
            &status,
            1
        );

        if (mag_err == ESP_OK && (status & 0x80)) {
            mag_err = read_magnetic_field(
                &x,
                &y,
                &z
            );

            if (mag_err == ESP_OK) {
                ESP_LOGI(
                    RM_TAG,
                    "X: %" PRId32
                    " | Y: %" PRId32
                    " | Z: %" PRId32,
                    x, y, z
                );
            } else {
                ESP_LOGE(
                    RM_TAG,
                    "Measurement read failed: %s",
                    esp_err_to_name(mag_err)
                );
            }
        } else if (mag_err != ESP_OK) {
            ESP_LOGE(
                RM_TAG,
                "Status read failed: %s",
                esp_err_to_name(mag_err)
            );
        } else {
            ESP_LOGW(
                RM_TAG,
                "No new magnetic measurement"
            );
        }

        // Read MCP9808
        esp_err_t temp_err = read_temperature(
            &temperature
        );

        if (temp_err == ESP_OK) {
            ESP_LOGI(
                MCP_TAG,
                "Temperature: %.4f C",
                temperature
            );
        } else {
            ESP_LOGE(
                MCP_TAG,
                "Temperature read failed: %s",
                esp_err_to_name(temp_err)
            );
        }

        // Read sensors once per second
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
