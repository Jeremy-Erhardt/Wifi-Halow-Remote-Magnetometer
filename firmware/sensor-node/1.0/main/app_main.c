#include "esp_log.h"
#include "esp_netif.h"
#include <string.h>
#include "cJSON.h"
#include "I2C.h"
#include "sensor_grab.h"
#include "halow.h"
#include <unistd.h>
#include "rtc_sync.h"
#include <time.h>

static char * convertDataToChar(int32_t x,int32_t y, int32_t z, float temperature)
{
    char *TAG = "JSON CONVERSION";

    cJSON *data = cJSON_CreateObject();

    if (data == NULL) {
        ESP_LOGI(TAG, "JSON Object failed to create.");
        return NULL;
    }

    if (cJSON_AddNumberToObject(data, "mag_x_raw", x) == NULL ||
        cJSON_AddNumberToObject(data, "mag_y_raw", y) == NULL ||
        cJSON_AddNumberToObject(data, "mag_z_raw", z) == NULL ||
        cJSON_AddNumberToObject(data, "temperature_C", temperature) == NULL)
    {
        ESP_LOGI(TAG,"Failed to add JSON fields");
        cJSON_Delete(data);
        return NULL;
    }

    char *message = cJSON_PrintUnformatted(data);

    cJSON_Delete(data);

    if (message == NULL) {
        ESP_LOGI(TAG,"Failed to generate JSON text");
        return NULL;
    }

    return message;
    
}




void app_main(void)
{
    int32_t x;
    int32_t y;
    int32_t z;
    float temperature;
    i2c_master_bus_handle_t i2c_bus = init_i2c();
    bool timeValid = false;



    // WORK IN PROGRESS
    if(rtc_get_valid(&timeValid))
    {
        settimeofday(rtc_get_time())
    }



    
    /*
    
    Time setup

    ON INITIAL BOOT:
    CHECK IF RTC IS TRUSTWORTHY
        TRUE: SYNC SYSTEM WITH RTC, REQUEST UTC FROM GATEWAY FOR COMPARISON
        FALSE: REQUEST UTC FROM GATEWAY(IF NC - DEFAULT TIME)
    
    EVERY 
    */

    esp_err_t rtc_err = rtc_boot_sync(i2c_bus);
    
    if (rtc_err != ESP_OK)
    {
        ESP_LOGE("MAIN", "RTC synchronization failed");
    }
    
    init_sensor_devices(i2c_bus);
    halow_init();


    while(1)
    {
        read_sensors(&x,&y,&z,&temperature);
        char *message = convertDataToChar(x,y,z,temperature);
        halow_sendData(message);
        cJSON_free(message);
        sleep(5);
    }
    
    
         
}
        

    
