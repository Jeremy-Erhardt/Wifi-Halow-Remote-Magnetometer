
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "esp_check.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"
#include "driver/i2c_master.h"

// ========================================
// XIAO ESP32S3 I2C PINS
// Standalone test: HaLow HAT disconnected
// ========================================

#define I2C_SDA_GPIO       5
#define I2C_SCL_GPIO       6
#define I2C_PORT           I2C_NUM_0
#define I2C_CLOCK_HZ       100000

// ========================================
// RM3100 CONFIGURATION
// ========================================

#define RM3100_ADDR        0x20

#define REG_CMM            0x01
#define REG_CCX            0x04
#define REG_TMRC           0x0B
#define REG_MX             0x24
#define REG_STATUS         0x34
#define REG_REVID          0x36

#define RM3100_CYCLE_COUNT 200
#define RM3100_RATE        0x98  // Approximately 9 Hz
#define RM3100_CMM_XYZ     0x79

#define I2C_TIMEOUT_MS     1000

static const char *TAG = "RM3100";

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t rm3100;


// ========================================
// MCP9808 CONFIGURATION
// ========================================

#define MCP9808_ADDR       0x18

#define REG_TEMP           0x00
#define REG_CONFIG         0x01
#define REG_TLIMIT         0x02
#define REG_TCRIT          0x03

#define I2C_TIMEOUT_MS     1000

static const char *TAG = "MCP9808";

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t mcp9808;




#define I2C_TIMEOUT_MS     1000

static const char *TAG = "RM3100";

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t rm3100;
// ========================================
// INITIALIZE I2C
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

    i2c_device_config_t rm3100_device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = RM3100_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };
    i2c_device_config_t mcp9808_device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MCP9808_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            i2c_bus,
            &rm3100_device_config,
            &rm3100
        )
    );

    ESP_ERROR_CHECK(
        i2c_master_bus_add_device(
            i2c_bus,
            &mcp9808_device_config,
            &mcp9808
        )
    );

    ESP_LOGI(TAG, "I2C initialized");
}

// ========================================
// WRITE RM3100 REGISTER
// ========================================

static esp_err_t rm3100_write(
    uint8_t reg,
    uint8_t value)
{
    uint8_t data[2] = {reg, value};

    return i2c_master_transmit(
        rm3100,
        data,
        sizeof(data),
        I2C_TIMEOUT_MS
    );
}

// ========================================
// READ RM3100 REGISTERS
// ========================================

static esp_err_t rm3100_read(
    uint8_t reg,
    uint8_t *data,
    size_t length)
{
    return i2c_master_transmit_receive(
        rm3100,
        &reg,
        1,
        data,
        length,
        I2C_TIMEOUT_MS
    );
}



// ========================================
// WRITE MCP9808 REGISTER
// ========================================

static esp_err_t mcp9808_write(
    uint8_t reg,
    uint8_t value)
{
    uint8_t data[2] = {reg, value};

    return i2c_master_transmit(
        mcp9808,
        data,
        sizeof(data),
        I2C_TIMEOUT_MS
    );
}

// ========================================
// READ MCP9808 REGISTERS
// ========================================

static esp_err_t mcp9808_read(
    uint8_t reg,
    uint8_t *data,
    size_t length)
{
    return i2c_master_transmit_receive(
        mcp9808,
        &reg,
        1,
        data,
        length,
        I2C_TIMEOUT_MS
    );
}

// ========================================
// CONVERT SIGNED 24-BIT TO 32-BIT
// ========================================

static int32_t convert_24bit(const uint8_t *data)
{
    uint32_t value =
        ((uint32_t)data[0] << 16) |
        ((uint32_t)data[1] << 8) |
        (uint32_t)data[2];

    if (value & 0x800000) {
        value |= 0xFF000000;
    }

    return (int32_t)value;
}

// ========================================
// CONFIGURE RM3100
// ========================================

static esp_err_t init_rm3100(void)
{
    uint8_t revision = 0;

    // Confirm sensor responds
    esp_err_t err = rm3100_read(
        REG_REVID, &revision, 1
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG,
                 "RM3100 not responding: %s",
                 esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG,"RM3100 responding, revision: 0x%02X",revision);

    // Stop continuous measurements
    ESP_RETURN_ON_ERROR(
        rm3100_write(REG_CMM, 0x00),
        TAG, "Failed to stop CMM"
    );

    // Set cycle counts for X, Y, Z to 200
    uint8_t cycle_config[] = {
        REG_CCX,
        0x00, 0xC8,  // X = 200
        0x00, 0xC8,  // Y = 200
        0x00, 0xC8   // Z = 200
    };

    ESP_RETURN_ON_ERROR(
        i2c_master_transmit(
            rm3100,
            cycle_config,
            sizeof(cycle_config),
            I2C_TIMEOUT_MS
        ),
        TAG, "Failed to set cycle counts"
    );

    // Configure continuous measurement rate
    ESP_RETURN_ON_ERROR(
        rm3100_write(REG_TMRC, RM3100_RATE),
        TAG, "Failed to set measurement rate"
    );

    // Start continuous measurements, XYZ
    ESP_RETURN_ON_ERROR(
        rm3100_write(REG_CMM, RM3100_CMM_XYZ),
        TAG, "Failed to start CMM"
    );

    ESP_LOGI(TAG,
             "RM3100 configured: XYZ, ~9 Hz");

    return ESP_OK;
}

/ ========================================
// CONFIGURE MCP9808
// ========================================

static esp_err_t init_mcp9808(void)
{
    uint8_t revision = 0;

    // Confirm sensor responds
    esp_err_t err = mcp9808_read(
        REG_REVID, &revision, 1
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG,
                 "MCP9808 not responding: %s",
                 esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG,
             "MCP9808 responding, revision: 0x%02X",
             revision);


    // Set cycle counts for X, Y, Z to 200
    uint8_t cycle_config[] = {
        REG_CCX,
        0x00, 0xC8,  // X = 200
        0x00, 0xC8,  // Y = 200
        0x00, 0xC8   // Z = 200
    };

}

// ========================================
// READ MAGNETIC FIELD
// ========================================

static esp_err_t read_magnetic_field(
    int32_t *x,
    int32_t *y,
    int32_t *z)
{
    uint8_t data[9];

    esp_err_t err = rm3100_read(
        REG_MX,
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
// MAIN APPLICATION
// ========================================

void app_main(void)
{
    ESP_LOGI(TAG, "Starting I2C test");
    init_i2c();
    ESP_LOGI(TAG, "Starting RM3100 test");
    // Check that sensor acknowledges address
    esp_err_t rm3100_err = i2c_master_probe(
        i2c_bus,
        RM3100_ADDR,
        I2C_TIMEOUT_MS
    );

    if (rm3100_err != ESP_OK) {
        ESP_LOGE(TAG,
                 "No device found at 0x%02X",
                 RM3100_ADDR);
        return;
    }

    ESP_LOGI(TAG, "Device detected at 0x20");

    esp_err_t err = init_rm3100();

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "RM3100 initialization failed");
        return;
    }

    while (1) {
        uint8_t status = 0;

        err = rm3100_read(
            REG_STATUS,
            &status,
            1
        );

        if (err == ESP_OK && (status & 0x80)) {
            int32_t x, y, z;

            err = read_magnetic_field(
                &x, &y, &z
            );

            if (err == ESP_OK) {
                ESP_LOGI(TAG,
                    "X: %" PRId32
                    " | Y: %" PRId32
                    " | Z: %" PRId32,
                    x, y, z
                );
            } else {
                ESP_LOGE(TAG,
                    "Measurement read failed: %s",
                    esp_err_to_name(err));
            }
        } else if (err != ESP_OK) {
            ESP_LOGE(TAG,
                "Status read failed: %s",
                esp_err_to_name(err));
        } else {
            ESP_LOGW(TAG, "No new measurement ready");
        }

        // Print approximately once per second
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
