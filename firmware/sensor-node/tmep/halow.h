

#include "esp_log.h"
#include "esp_netif.h"
#include "mmhalow.h"
#include "nvs_flash.h"
#include "sensor_grab.h"
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>


#define WIFI_TX_DELAY_MS        60000
#define WIFI_SSID 		HALOW
#define WIFI_PSK  		12345
#define UDP_IP                  "192.168.12.1"
#define UDP_PORT                12345
#define WIFI_CONNECT_TIMEOUT_MS 10000