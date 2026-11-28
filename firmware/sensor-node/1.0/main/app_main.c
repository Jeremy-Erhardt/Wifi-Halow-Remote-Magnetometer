#include "esp_log.h"
#include "esp_netif.h"
#include <string.h>
#include "cJSON.h"
#include "I2C.h"
#include "sensor_grab.h"
#include "halow.h"
#include <unistd.h>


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
    init_devices(i2c_bus);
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
        

    
