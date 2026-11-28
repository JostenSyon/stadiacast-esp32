#ifndef WIFI_UPLINK_H
#define WIFI_UPLINK_H

/* Debug-only: joins a second Wi-Fi network (the user's home router) as a station,
 * alongside the existing SoftAP the Stadia controller connects to (APSTA mode).
 * This lets a PC stay on its normal home Wi-Fi (full internet, untouched) and still
 * reach this dongle's Web UI/API over the LAN, by IP or via mDNS (stadiacast.local) -
 * instead of having to join the dongle's own SoftAP and lose internet access.
 *
 * The Stadia-controller-facing SoftAP (wifi_ap.c) is unaffected: it keeps running,
 * same SSID/password/channel policy. The only shared resource is the single Wi-Fi
 * radio, so once this uplink associates, ESP-IDF moves the SoftAP onto the uplink's
 * channel automatically (APSTA constraint) - functionally harmless, but can cause a
 * brief reassociation blip for an already-joined controller the first time. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_wifi.h"

/* Call once from wifi_ap_init(), before esp_wifi_set_mode()/esp_wifi_start(). Loads
 * saved credentials from NVS into *sta_cfg and returns true if an uplink is configured
 * (non-empty SSID). Returns false (and leaves *sta_cfg untouched) if none is saved. */
bool wifi_uplink_load(wifi_config_t *sta_cfg);

/* Call once from wifi_ap_init(), after esp_wifi_start(), only when wifi_uplink_load()
 * returned true. Registers the STA event handlers (auto-reconnect + got-ip) and starts
 * mDNS ("stadiacast.local") once the uplink has an IP. */
void wifi_uplink_start(void);

/* Validates and saves new uplink credentials to NVS; takes effect after reboot.
 * Empty ssid clears the uplink (dongle goes back to AP-only mode). Returns false on
 * invalid input (ssid too long, password 1-7 chars). */
bool wifi_uplink_save_credentials(const char *ssid, const char *pass);

/* Switch the saved uplink on/off (NVS, takes effect after reboot). While off, the dongle
 * boots in plain AP mode: no STA, no channel hopping/scans, no mDNS - zero gaming impact.
 * Returns false if no uplink is saved or NVS fails; otherwise sets *now_on (may be NULL). */
bool wifi_uplink_toggle_enabled(bool *now_on);
bool wifi_uplink_is_enabled(void);

/* Current state for the Web UI / /api/status. ssid_out/ip_out may be NULL. */
void wifi_uplink_get_status(bool *configured, bool *connected,
                             char *ssid_out, size_t ssid_cap,
                             char *ip_out, size_t ip_cap);

#endif /* WIFI_UPLINK_H */
