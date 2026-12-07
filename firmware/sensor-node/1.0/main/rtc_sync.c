
#include "rtc_sync.h"
#include "esp_log.h"
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include "I2C.h"

static const char *TAG = "RTC SYNC";
static i2c_master_dev_handle_t rtc_handle;

static uint8_t bcd_to_decimal(uint8_t value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}
static uint8_t decimal_to_bcd(uint8_t value)
{
    return ((value / 10) << 4) | (value % 10);
}

esp_err_t rtc_set_time(time_t unix_seconds)
{
    struct tm utc;

    gmtime_r(&unix_seconds, &utc)
    uint8_t data[] = {
        0x00,                   // Starting register
        decimal_to_bcd(utc.tm_sec),       // Seconds
        decimal_to_bcd(utc.tm_min),      // Minutes
        decimal_to_bcd(utc.tm_hour),      // Hours (24-hour format)
        decimal_to_bcd(utc.tm_wday),                      // Wednesday (Sunday = 1)
        decimal_to_bcd(utc.tm_mday),       // Day of month
        decimal_to_bcd(utc.tm_mon +1),      // Month
        decimal_to_bcd(utc.tm_year +1900)       // Year: 2026
    };

    esp_err_t err = i2c_write_register(rtc_handle, data, sizeof(data), 1000);
    if (err != ESP_OK)
        return err;



    /*
        Gets the value of the control register, 0x0F
    */
    uint8_t reg = 0x0F;
    uint8_t status;
    err = i2c_master_transmit_receive(rtc_handle, &reg, 1, &status, 1, 1000);
    if (err != ESP_OK)
        return err;



    /*
        Validates the RTC Clock by turning the MSB in register 0x0F to 0
    */
    uint8_t clear_flag[] = {0x0F, status & 0x7F};
    return i2c_master_transmit(rtc_handle, clear_flag, sizeof(clear_flag), 1000);




}
esp_err_t rtc_get_valid(bool *valid)
{
    /*
        Gets the value of the control status register, 0x0F
    */
    uint8_t reg = 0x0F;
    uint8_t status;
    err = i2c_master_transmit_receive(rtc_handle, &reg, 1, &status, 1, 1000);
    if (err != ESP_OK)
        return err;
    if(status & 0x80)
    {
        *valid = false;
    }
    else
        *valid = true;
    
    return ESP_OK;
}
esp_err_t rtc_boot_sync(i2c_master_bus_handle_t bus_handle)
{
    // Configure DS3231 on existing I2C bus
    i2c_device_config_t rtc_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = RTC_ADDR,
        .scl_speed_hz = 100000
    };

    esp_err_t err = i2c_master_bus_add_device(
        bus_handle,
        &rtc_config,
        &rtc_handle
    );

    if (err != ESP_OK)
        return err;

    // Check oscillator stop flag
    uint8_t status_reg = 0x0F;
    uint8_t status;

    err = i2c_master_transmit_receive(
        rtc_handle,
        &status_reg,
        1,
        &status,
        1,
        1000
    );
    // char bits[9];

    // for (int i = 0; i < 8; i++)
    // {
    //     bits[i] = (status & (1U << (7 - i))) ? '1' : '0';
    // }

    // bits[8] = '\0';

    // ESP_LOGI(TAG, "Status: 0x%02X | Bits: %s", (unsigned)status, bits);

    if (err != ESP_OK)
        return err;
    
    if (status & 0x80)
    {
        ESP_LOGE(TAG, "RTC time is invalid");
        //return ESP_ERR_INVALID_STATE;
    }
    rtc_set_time();
    // Read all seven time registers
    uint8_t reg = 0x00;
    uint8_t data[7];

    err = i2c_master_transmit_receive(
        rtc_handle,
        &reg,
        1,
        data,
        sizeof(data),
        1000
    );

    if (err != ESP_OK)
        return err;

    // Convert RTC registers into calendar time
    struct tm rtc_time = {0};

    rtc_time.tm_sec  = bcd_to_decimal(data[0] & 0x7F);
    rtc_time.tm_min  = bcd_to_decimal(data[1] & 0x7F);
    rtc_time.tm_hour = bcd_to_decimal(data[2] & 0x3F);
    rtc_time.tm_mday = bcd_to_decimal(data[4] & 0x3F);
    rtc_time.tm_mon  = bcd_to_decimal(data[5] & 0x1F) - 1;
    rtc_time.tm_year = bcd_to_decimal(data[6]) + 100;
    rtc_time.tm_isdst = 0;

    // Configure system timezone as UTC
    setenv("TZ", "UTC0", 1);
    tzset();

    // Convert calendar time to Unix timestamp
    time_t epoch = mktime(&rtc_time);

    if (epoch == (time_t)-1)
        return ESP_ERR_INVALID_ARG;

    // Synchronize ESP32 system clock
    struct timeval system_time = {
        .tv_sec = epoch,
        .tv_usec = 0
    };

    if (settimeofday(&system_time, NULL) != 0)
        return ESP_FAIL;

    // Display synchronized time
    char timestamp[25];

    strftime(
        timestamp,
        sizeof(timestamp),
        "%Y-%m-%dT%H:%M:%SZ",
        &rtc_time
    );

    ESP_LOGI(TAG, "System clock synchronized");
    ESP_LOGI(TAG, "UTC Time: %s", timestamp);

    return ESP_OK;
}
