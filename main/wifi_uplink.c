/* Debug-only home-network uplink, see wifi_uplink.h. */
#include "wifi_uplink.h"

#include <inttypes.h>
#include <string.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "mdns.h"
#include "nvs.h"

#define TAG          "UPLINK"
#define NVS_NS       "stadiacast"
#define NVS_KEY_SSID "up_ssid"
#define NVS_KEY_PASS "up_pass"
#define NVS_KEY_EN   "up_en"   /* u8: 0 = uplink saved but switched off (default 1) */

static char s_ssid[33] = {0};
static char s_pass[64] = {0};
static bool s_connected = false;
static char s_ip[16]   = {0};
static bool s_mdns_up  = false;
static bool s_enabled  = true;

/* Reconnect backoff: the previous version called esp_wifi_connect() straight from the
 * WIFI_EVENT_STA_DISCONNECTED handler, every time, with no delay. While the home router
 * is away that meant one scan-and-connect attempt per disconnect in a tight loop, each
 * one taking the Wi-Fi radio away from the SoftAP/controller link for its duration -
 * exactly the "stalls the AP while the router is away" risk called out in README-FORK.
 * Backoff schedule (seconds): 2, 5, 10, 20, 30, 30, 30... capped at 30s. Resets to the
 * first step as soon as IP_EVENT_STA_GOT_IP fires again. */
static const uint32_t UPLINK_BACKOFF_S[] = {2, 5, 10, 20, 30};
#define UPLINK_BACKOFF_MAX_S 30u
static esp_timer_handle_t s_retry_timer = NULL;
static int s_retry_count = 0;

static void start_mdns_once(void) {
    if (s_mdns_up) return;
    if (mdns_init() != ESP_OK) {
        ESP_LOGW(TAG, "mdns_init failed, Web UI stays reachable by IP only");
        return;
    }
    mdns_hostname_set("stadiacast");
    mdns_instance_name_set("StadiaCast ESP32 Dongle");
    mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
    s_mdns_up = true;
    ESP_LOGI(TAG, "mDNS up: http://stadiacast.local");
}

static void retry_timer_cb(void *arg) {
    (void)arg;
    esp_wifi_connect();
}

static void uplink_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        s_connected = false;
        s_ip[0] = '\0';
        int idx = s_retry_count;
        if (idx >= (int)(sizeof(UPLINK_BACKOFF_S) / sizeof(UPLINK_BACKOFF_S[0]))) {
            idx = (int)(sizeof(UPLINK_BACKOFF_S) / sizeof(UPLINK_BACKOFF_S[0])) - 1;
        }
        uint32_t delay_s = UPLINK_BACKOFF_S[idx];
        if (s_retry_count < 1000) s_retry_count++; /* saturate, never wrap */
        ESP_LOGW(TAG, "home Wi-Fi link down, retrying in %" PRIu32 "s...", delay_s);
        /* Scheduled on a timer, never called straight from this handler: this handler
         * runs on the shared system event loop task, and esp_wifi_connect() here would
         * block it (and every other event handler in the system) for the scan+connect
         * attempt, with zero delay, every single disconnect. */
        if (s_retry_timer) {
            esp_timer_stop(s_retry_timer); /* no-op if not already running */
            esp_timer_start_once(s_retry_timer, (uint64_t)delay_s * 1000000ULL);
        } else {
            esp_wifi_connect(); /* backoff timer unavailable: fall back to the old behavior */
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = data;
        esp_ip4addr_ntoa(&e->ip_info.ip, s_ip, sizeof(s_ip));
        s_connected = true;
        s_retry_count = 0; /* back to the fast end of the schedule after a real connection */
        ESP_LOGI(TAG, "home Wi-Fi up, IP=%s", s_ip);
        start_mdns_once();
    }
}

bool wifi_uplink_load(wifi_config_t *sta_cfg) {
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return false;

    size_t slen = sizeof(s_ssid);
    if (nvs_get_str(h, NVS_KEY_SSID, s_ssid, &slen) != ESP_OK || s_ssid[0] == '\0') {
        nvs_close(h);
        return false;
    }
    size_t plen = sizeof(s_pass);
    if (nvs_get_str(h, NVS_KEY_PASS, s_pass, &plen) != ESP_OK) {
        s_pass[0] = '\0';
    }
    uint8_t en = 1;
    if (nvs_get_u8(h, NVS_KEY_EN, &en) != ESP_OK) en = 1;
    nvs_close(h);

    /* Credentials stay loaded (so the UI still shows them) but the radio stays in plain
     * AP mode - no STA, no scans, no mDNS - while the uplink is switched off. */
    s_enabled = (en != 0);
    if (!s_enabled) return false;

    memset(sta_cfg, 0, sizeof(*sta_cfg));
    strlcpy((char *)sta_cfg->sta.ssid, s_ssid, sizeof(sta_cfg->sta.ssid));
    strlcpy((char *)sta_cfg->sta.password, s_pass, sizeof(sta_cfg->sta.password));
    sta_cfg->sta.scan_method = WIFI_FAST_SCAN;
    return true;
}

void wifi_uplink_start(void) {
    const esp_timer_create_args_t timer_args = {
        .callback = &retry_timer_cb,
        .name = "uplink_retry",
    };
    esp_err_t e = esp_timer_create(&timer_args, &s_retry_timer);
    if (e != ESP_OK) {
        ESP_LOGW(TAG, "retry backoff timer create failed (%s): falling back to immediate retry",
                 esp_err_to_name(e));
        s_retry_timer = NULL; /* retry_timer_cb's caller checks for NULL before use */
    }
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED,
                                                          &uplink_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                          &uplink_event_handler, NULL, NULL));
    ESP_LOGI(TAG, "connecting to home Wi-Fi \"%s\"...", s_ssid);
    esp_wifi_connect();
}

bool wifi_uplink_save_credentials(const char *ssid, const char *pass) {
    size_t slen = ssid ? strlen(ssid) : 0;
    size_t plen = pass ? strlen(pass) : 0;
    if (slen > 32) return false;
    if (plen > 0 && plen < 8) return false; /* WPA2 minimum; empty = open network */
    if (plen >= 64) return false;

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return false;
    if (slen == 0) {
        /* Empty SSID = explicitly disable the uplink. */
        nvs_erase_key(h, NVS_KEY_SSID);
        nvs_erase_key(h, NVS_KEY_PASS);
    } else {
        nvs_set_str(h, NVS_KEY_SSID, ssid);
        /* Empty password with a non-empty SSID means "keep the saved one" (same
         * convention as the sibling Home Wi-Fi/OTA field) - only an explicit empty
         * SSID clears everything. */
        if (plen > 0) nvs_set_str(h, NVS_KEY_PASS, pass);
        nvs_set_u8(h, NVS_KEY_EN, 1); /* saving new credentials implies "on" */
    }
    nvs_commit(h);
    nvs_close(h);
    return true;
}

bool wifi_uplink_is_enabled(void) { return s_enabled; }

bool wifi_uplink_toggle_enabled(bool *now_on) {
    if (s_ssid[0] == '\0') return false; /* nothing saved: nothing to switch */
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return false;
    bool next = !s_enabled;
    esp_err_t e = nvs_set_u8(h, NVS_KEY_EN, next ? 1 : 0);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    if (e != ESP_OK) return false;
    s_enabled = next;
    if (now_on) *now_on = next;
    return true;
}

void wifi_uplink_get_status(bool *configured, bool *connected,
                             char *ssid_out, size_t ssid_cap,
                             char *ip_out, size_t ip_cap) {
    if (configured) *configured = (s_ssid[0] != '\0');
    if (connected)  *connected  = s_connected;
    if (ssid_out && ssid_cap) strlcpy(ssid_out, s_ssid, ssid_cap);
    if (ip_out && ip_cap)     strlcpy(ip_out, s_ip, ip_cap);
}
