
#ifndef HALOW_H
#define HALOW_H

// Must match your gateway's network settings.
#define WIFI_SSID                  "HALOW"
#define WIFI_PSK                   "12345"

// Gateway's actual IP address and UDP listening port.
#define UDP_IP                     "192.168.12.1"
#define UDP_PORT                   12345

// Connection timeout in milliseconds.
#define WIFI_CONNECT_TIMEOUT_MS    10000

// Public functions implemented in halow.c.
void halow_init(void);
void halow_sendData(char *message);

#endif // HALOW_H