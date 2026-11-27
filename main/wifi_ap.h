#ifndef WIFI_AP_H
#define WIFI_AP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sdkconfig.h"

#define WIFI_AP_DEFAULT_SSID    "STADIA_ESP32"
#define WIFI_AP_DEFAULT_PASS    "stadiacast"
/* Default TX power in quarter-dBm. Small quad-PSRAM boards (SuperMini / S3-Zero / Lolin S3 Mini)
 * run hot, so they default to the minimum (+8 dBm); it can still be changed in the Web UI. */
#if defined(CONFIG_SPIRAM_MODE_QUAD) && CONFIG_SPIRAM_MODE_QUAD
#define WIFI_AP_DEFAULT_TX_QDBM 32 /* +8 dBm */
#else
#define WIFI_AP_DEFAULT_TX_QDBM 52 /* +13 dBm */
#endif

void wifi_ap_init(void);
void wifi_ap_get_config(char *ssid, size_t ssid_len, int8_t *tx_qdbm);
void wifi_ap_get_pass(char *pass, size_t pass_len);
bool wifi_ap_set_tx_power(int8_t tx_qdbm);
bool wifi_ap_save_credentials(const char *ssid, const char *pass);
int  wifi_ap_get_peer_rssi(uint32_t peer_ip4, uint32_t exclude_ip4);

#endif /* WIFI_AP_H */
