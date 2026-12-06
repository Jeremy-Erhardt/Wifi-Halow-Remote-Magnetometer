
#ifndef RTC_SYNC_H
#define RTC_SYNC_H

#include "driver/i2c_master.h"
#include "esp_err.h"

#define RTC_ADDR 0x68

esp_err_t rtc_boot_sync(i2c_master_bus_handle_t bus_handle);
esp_err_t rtc_set_time(void);
#endif
