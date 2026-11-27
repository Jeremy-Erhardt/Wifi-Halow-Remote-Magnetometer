#include "esp_log.h"
#include "esp_netif.h"
#include "mmhalow.h"
#include "nvs_flash.h"
#include "sensor_grab.h"
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>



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
void udp_tx(char msg)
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