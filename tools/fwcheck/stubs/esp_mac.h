#pragma once
#include <stdint.h>
typedef enum { ESP_MAC_WIFI_STA, ESP_MAC_WIFI_SOFTAP, ESP_MAC_BT } esp_mac_type_t;
inline int esp_read_mac(uint8_t* m, esp_mac_type_t) { for (int i = 0; i < 6; ++i) m[i] = 0; return 0; }
