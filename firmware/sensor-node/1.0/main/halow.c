#include "esp_log.h"
#include "esp_netif.h"
#include "mmhalow.h"
#include "nvs_flash.h"
#include "sensor_grab.h"
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "halow.h"


static const char *TAG = "WI-FI HALOW";

SemaphoreHandle_t sem = NULL;

static void connect_status_callback(enum mmwlan_sta_state sta_state)
{
    switch (sta_state)
    {
        case MMWLAN_STA_DISABLED:
            ESP_LOGI(TAG, "WLAN STA disabled");
            break;

        case MMWLAN_STA_CONNECTING:
            ESP_LOGI(TAG, "WLAN STA connecting");
            break;

        case MMWLAN_STA_CONNECTED:
            ESP_LOGI(TAG, "WLAN STA connected");
            xSemaphoreGive(sem);
            break;
    }
}
static void udp_tx(const char *msg)
{
    const char *dst_ip = UDP_IP;
    const int dst_port = UDP_PORT;

    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0)
    {
        return;
    }
    struct sockaddr_in dest_addr = { 0 };
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(dst_port);
    inet_pton(AF_INET, dst_ip, &dest_addr.sin_addr);

    ESP_LOGI(TAG, "Sending UDP packet to %s:%d", UDP_IP, UDP_PORT);

    /* The sending process!*/
    sendto(sock, msg, strlen(msg), 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));

    close(sock);
}

void halow_sendData(char *message)
{
   if(message == NULL){
    ESP_LOGI(TAG, "Message is NULL");
    return;
   }
   udp_tx(message);

}

void halow_init()
{
    ESP_LOGI(TAG, "Booted. Initialising Wi-Fi HaLow Interface...");
    ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_event_loop_create_default());
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_netif_init());


    mmhalow_init(NULL);


    ESP_LOGI(TAG, "Wi-Fi HaLow Interface Initialised");
    mmhalow_print_version_info();

    mmhalow_wifi_config_t conf = {
        .sta = MMWLAN_STA_ARGS_INIT,
    };
    memcpy(conf.sta.ssid, WIFI_SSID, strlen(WIFI_SSID));
    conf.sta.ssid_len = strlen(WIFI_SSID);

    memcpy(conf.sta.passphrase, WIFI_PSK, strlen(WIFI_PSK));
    conf.sta.passphrase_len = strlen(WIFI_PSK);

    conf.sta.security_type = MMWLAN_SAE;

    mmhalow_set_config(WIFI_IF_STA, &conf);
    ESP_LOGI(TAG, "Connecting to SSID: %s with PSK: %s", WIFI_SSID, WIFI_PSK);
    
    sem = xSemaphoreCreateBinary();

    mmhalow_connect(connect_status_callback);
    
    if (xSemaphoreTake(sem, pdMS_TO_TICKS(WIFI_CONNECT_TIMEOUT_MS)) == pdTRUE)
        {
            ESP_LOGI(TAG, "Connected successfully.");
            sleep(2);
        }
        else
        {
            ESP_LOGE(TAG, "Unable to connect: Timed Out");
        }
}