#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "nvs_flash.h"
#include "bench_config.h"

#define RTC_ADDR       0x68
#define WIFI_READY     BIT0
#define WIFI_FAILED    BIT1
#define MAX_RETRIES    5

static const char *TAG = "RTC BENCH";
static EventGroupHandle_t wifi_events;
static int wifi_retries;
static i2c_master_dev_handle_t rtc;

static uint8_t to_bcd(unsigned value)
{
    return (uint8_t)(((value / 10) << 4) | (value % 10));
}

static int from_bcd(uint8_t value)
{
    return (value >> 4) * 10 + (value & 0x0F);
}

static esp_err_t rtc_read(uint8_t reg, uint8_t *data, size_t length)
{
    return i2c_master_transmit_receive(rtc, &reg, 1, data, length, 1000);
}

static esp_err_t rtc_write_byte(uint8_t reg, uint8_t value)
{
    uint8_t data[] = {reg, value};
    return i2c_master_transmit(rtc, data, sizeof(data), 1000);
}

static void wifi_event(void *arg, esp_event_base_t base,
                       int32_t id, void *data)
{
    (void)arg;
    (void)data;

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (esp_wifi_connect() != ESP_OK) {
            xEventGroupSetBits(wifi_events, WIFI_FAILED);
        }
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = data;
        if (event != NULL) {
            ESP_LOGW(TAG, "Wi-Fi disconnected: reason=%u", (unsigned)event->reason);
        }
        if (wifi_retries++ < MAX_RETRIES) {
            ESP_LOGI(TAG, "Retrying Wi-Fi connection (%d/%d)",
                     wifi_retries, MAX_RETRIES);
            if (esp_wifi_connect() != ESP_OK) {
                xEventGroupSetBits(wifi_events, WIFI_FAILED);
            }
        } else {
            xEventGroupSetBits(wifi_events, WIFI_FAILED);
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ESP_LOGI(TAG, "Wi-Fi connected; IP address received");
        xEventGroupSetBits(wifi_events, WIFI_READY);
    }
}

static esp_err_t set_rtc_from_system_time(void)
{
    time_t now = time(NULL);
    struct tm utc;
    if (gmtime_r(&now, &utc) == NULL ||
        utc.tm_year < 100 || utc.tm_year > 199) {
        return ESP_ERR_INVALID_STATE;
    }

    // Keep the oscillator running when the RTC switches to its battery.
    uint8_t control;
    ESP_RETURN_ON_ERROR(rtc_read(0x0E, &control, 1), TAG,
                        "Cannot read RTC control register");
    ESP_RETURN_ON_ERROR(rtc_write_byte(0x0E, control & 0x7F), TAG,
                        "Cannot enable RTC battery timekeeping");

    // Seven time registers, starting at seconds; hours use 24-hour mode.
    uint8_t values[] = {
        0x00,
        to_bcd(utc.tm_sec),
        to_bcd(utc.tm_min),
        to_bcd(utc.tm_hour),
        (uint8_t)(utc.tm_wday + 1),
        to_bcd(utc.tm_mday),
        to_bcd(utc.tm_mon + 1),
        to_bcd(utc.tm_year - 100)
    };
    ESP_RETURN_ON_ERROR(i2c_master_transmit(rtc, values, sizeof(values), 1000),
                        TAG, "RTC time write failed");

    // Read back before clearing the invalid-time flag.
    uint8_t readback[7];
    ESP_RETURN_ON_ERROR(rtc_read(0x00, readback, sizeof(readback)),
                        TAG, "RTC readback failed");

    struct tm checked = {
        .tm_sec = from_bcd(readback[0] & 0x7F),
        .tm_min = from_bcd(readback[1] & 0x7F),
        .tm_hour = from_bcd(readback[2] & 0x3F),
        .tm_mday = from_bcd(readback[4] & 0x3F),
        .tm_mon = from_bcd(readback[5] & 0x1F) - 1,
        .tm_year = from_bcd(readback[6]) + 100,
        .tm_isdst = 0
    };
    time_t rtc_epoch = mktime(&checked);  // TZ is UTC0 in app_main.
    double difference = difftime(time(NULL), rtc_epoch);
    if (rtc_epoch == (time_t)-1 || difference < -1 || difference > 3) {
        ESP_LOGE(TAG, "RTC readback does not match the synchronized time");
        return ESP_ERR_INVALID_RESPONSE;
    }

    uint8_t status;
    ESP_RETURN_ON_ERROR(rtc_read(0x0F, &status, 1), TAG,
                        "Cannot read RTC status");
    // Clear OSF. Writing 1 to alarm flags preserves their current state.
    ESP_RETURN_ON_ERROR(rtc_write_byte(0x0F, (status & 0x7F) | 0x03), TAG,
                        "Cannot clear oscillator-stop flag");
    ESP_RETURN_ON_ERROR(rtc_read(0x0F, &status, 1), TAG,
                        "Cannot verify RTC status");
    if (status & 0x80) {
        ESP_LOGE(TAG, "Oscillator-stop flag is still set");
        return ESP_ERR_INVALID_STATE;
    }

    // Confirm that the RTC actually advances, not just that it accepts writes.
    uint8_t seconds_before;
    uint8_t seconds_after;
    ESP_RETURN_ON_ERROR(rtc_read(0x00, &seconds_before, 1), TAG,
                        "Cannot read RTC seconds");
    vTaskDelay(pdMS_TO_TICKS(1200));
    ESP_RETURN_ON_ERROR(rtc_read(0x00, &seconds_after, 1), TAG,
                        "Cannot check RTC ticking");
    if (seconds_before == seconds_after) {
        ESP_LOGE(TAG, "RTC seconds did not advance");
        return ESP_ERR_INVALID_RESPONSE;
    }

    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%SZ", &checked);
    ESP_LOGI(TAG, "RTC readback: %s", timestamp);
    ESP_LOGI(TAG, "Register 0x0F: 0x%02X; OSF cleared", (unsigned)status);
    return ESP_OK;
}

void app_main(void)
{
    ESP_ERROR_CHECK(setenv("TZ", "UTC0", 1) == 0 ? ESP_OK : ESP_FAIL);
    tzset();

    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = BENCH_I2C_SDA,
        .scl_io_num = BENCH_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));
    ESP_ERROR_CHECK(i2c_master_probe(bus, RTC_ADDR, 1000));
    i2c_device_config_t rtc_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = RTC_ADDR,
        .scl_speed_hz = 100000
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &rtc_config, &rtc));
    ESP_LOGI(TAG, "DS3231 found at 0x68");

    // No automatic NVS erase: report initialization failures instead.
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *netif = esp_netif_create_default_wifi_sta();
    if (netif == NULL) {
        ESP_LOGE(TAG, "Cannot create Wi-Fi interface");
        return;
    }
    wifi_events = xEventGroupCreate();
    if (wifi_events == NULL) {
        ESP_LOGE(TAG, "Cannot allocate Wi-Fi event group");
        esp_netif_destroy_default_wifi(netif);
        return;
    }

    esp_event_handler_instance_t wifi_handler;
    esp_event_handler_instance_t ip_handler;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL, &wifi_handler));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL, &ip_handler));

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    wifi_config_t config = {
        .sta = {
            .ssid = BENCH_WIFI_SSID,
            .password = BENCH_WIFI_PASSWORD
        }
    };
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_LOGI(TAG, "Connecting to %s", BENCH_WIFI_SSID);
    ESP_ERROR_CHECK(esp_wifi_start());

    EventBits_t bits = xEventGroupWaitBits(
        wifi_events, WIFI_READY | WIFI_FAILED, pdFALSE, pdFALSE,
        pdMS_TO_TICKS(30000));

    esp_err_t result = ESP_ERR_TIMEOUT;
    if ((bits & WIFI_READY) && !(bits & WIFI_FAILED)) {
        ESP_LOGI(TAG, "Requesting UTC from %s", BENCH_NTP_SERVER);
        esp_sntp_config_t sntp =
            ESP_NETIF_SNTP_DEFAULT_CONFIG(BENCH_NTP_SERVER);
        sntp.wait_for_sync = true;
        result = esp_netif_sntp_init(&sntp);
        if (result == ESP_OK) {
            result = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(30000));
            // Stop SNTP before copying time to the RTC.
            esp_netif_sntp_deinit();
            if (result == ESP_OK) {
                result = set_rtc_from_system_time();
            } else {
                ESP_LOGE(TAG, "No time-server response; RTC was not written");
            }
        } else {
            ESP_LOGE(TAG, "Cannot initialize SNTP");
        }
    } else {
        result = (bits & WIFI_FAILED) ? ESP_FAIL : ESP_ERR_TIMEOUT;
        ESP_LOGE(TAG, "Wi-Fi connection failed or timed out; RTC was not written");
    }

    ESP_ERROR_CHECK(esp_event_handler_instance_unregister(
        WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_handler));
    ESP_ERROR_CHECK(esp_event_handler_instance_unregister(
        IP_EVENT, IP_EVENT_STA_GOT_IP, ip_handler));
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_ERROR_CHECK(esp_wifi_deinit());
    esp_netif_destroy_default_wifi(netif);
    vEventGroupDelete(wifi_events);
    ESP_ERROR_CHECK(i2c_master_bus_rm_device(rtc));
    ESP_ERROR_CHECK(i2c_del_master_bus(bus));

    if (result == ESP_OK) {
        ESP_LOGI(TAG, "DONE: RTC set from server, read back, and ticking. Wi-Fi off.");
    } else {
        ESP_LOGE(TAG, "SETUP FAILED: %s", esp_err_to_name(result));
    }
    // Returning ends this task. This application does not sample or transmit data.
}
