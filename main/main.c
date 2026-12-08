/*
 * ESP32 Fast NAT Router - minimal build
 *
 * Features (and nothing else):
 *   - WiFi STA uplink (normal or hidden SSID, SSID + password)
 *   - WiFi AP downlink (own SSID + password, changeable)
 *   - NAT routing, tuned for throughput
 *   - Web page: uplink signal strength (RSSI), settings, OTA update
 */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "lwip/lwip_napt.h"

static const char *TAG = "fastrt";

/* Compile-time speed switches */
#define USE_HT40_BANDWIDTH 1   /* Prefer 40 MHz when the upstream AP supports it; otherwise the link negotiates narrower. */
#define AP_MAX_CLIENTS     8

#define NS            "fastrt"
#define DEF_AP_SSID   "ESP32_Fast_Router"
#define DEF_AP_PASS   "12345678"

static esp_netif_t *ap_netif;
static esp_netif_t *sta_netif;
static esp_timer_handle_t reconnect_timer;
static bool sta_configured;
static EventGroupHandle_t wifi_ready_group;
#define AP_READY_BIT BIT0

static char up_ssid[33];
static char up_pass[65];
static char ap_ssid[33];
static char ap_pass[65];

/* ------------------------------------------------------------------ NVS */

static const char *legacy_key_for(const char *key)
{
    if (strcmp(key, "ussid") == 0) return "ssid";
    if (strcmp(key, "upass") == 0) return "passwd";
    if (strcmp(key, "assid") == 0) return "ap_ssid";
    if (strcmp(key, "apass") == 0) return "ap_passwd";
    return NULL;
}

static void nv_load(const char *key, char *out, size_t len, const char *def)
{
    nvs_handle_t h;
    size_t l = len;
    out[0] = 0;

    /* Prefer this firmware's namespace. */
    if (nvs_open(NS, NVS_READONLY, &h) == ESP_OK) {
        l = len;
        if (nvs_get_str(h, key, out, &l) == ESP_OK) {
            nvs_close(h);
            return;
        }
        nvs_close(h);
    }

    /*
     * Preserve credentials saved by the original Martin Ger firmware.
     * Its namespace is "esp32_nat" and its keys are ssid/passwd/ap_ssid/ap_passwd.
     */
    const char *legacy_key = legacy_key_for(key);
    if (legacy_key && nvs_open("esp32_nat", NVS_READONLY, &h) == ESP_OK) {
        l = len;
        if (nvs_get_str(h, legacy_key, out, &l) == ESP_OK) {
            nvs_close(h);
            ESP_LOGI(TAG, "Loaded legacy router setting: %s", legacy_key);
            return;
        }
        nvs_close(h);
    }

    if (def) strlcpy(out, def, len);
}

static esp_err_t nv_save_all(void)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(NS, NVS_READWRITE, &h);
    if (e != ESP_OK) return e;
    e = nvs_set_str(h, "ussid", up_ssid);
    if (e == ESP_OK) e = nvs_set_str(h, "upass", up_pass);
    if (e == ESP_OK) e = nvs_set_str(h, "assid", ap_ssid);
    if (e == ESP_OK) e = nvs_set_str(h, "apass", ap_pass);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return e;
}

/* ------------------------------------------------------------------ WiFi */

/* Stability state */
#define FAST_RETRIES          3      /* quick same-channel retries before a full scan */
#define STABLE_LINK_RESET_US  60000000LL /* reset backoff only after 60 seconds of stable IP */
#define STA_IP_BIT       BIT1

static wifi_config_t sta_cfg;
static uint8_t  last_chan;
static uint8_t  retry_n;
static int64_t  sta_got_ip_us;
static volatile uint32_t dbg_disc, dbg_ip, dbg_why;

static void reconnect_cb(void *arg)
{
    /* First retries look only on the channel we were on: no off-channel scan,
     * so AP clients keep working. After that fall back to a full scan. */
    if (retry_n < FAST_RETRIES && last_chan) {
        sta_cfg.sta.channel = last_chan;
        sta_cfg.sta.scan_method = WIFI_FAST_SCAN;
    } else {
        sta_cfg.sta.channel = 0;
        sta_cfg.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    }
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &sta_cfg);
    if (err == ESP_OK) {
        err = esp_wifi_connect();
    }
    if (err != ESP_OK) {
        /* Keep retrying if the driver temporarily refuses a reconnect request. */
        esp_timer_stop(reconnect_timer);
        esp_timer_start_once(reconnect_timer, 2000000ULL);
    }
}

static void enable_napt(void)
{
    esp_netif_ip_info_t ip;
    if (esp_netif_get_ip_info(ap_netif, &ip) == ESP_OK && ip.ip.addr != 0) {
        ip_napt_enable(ip.ip.addr, 1);
    }
}

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT) {
        switch (id) {
        case WIFI_EVENT_STA_START:
            if (sta_configured) esp_wifi_connect();
            break;
        case WIFI_EVENT_STA_CONNECTED: {
            wifi_event_sta_connected_t *e = (wifi_event_sta_connected_t *)data;
            last_chan = e->channel;
            /* Do not reset retry backoff on association alone. Wait for a stable IP. */
            break;
        }
        case WIFI_EVENT_STA_DISCONNECTED: {
            wifi_event_sta_disconnected_t *e = (wifi_event_sta_disconnected_t *)data;
            dbg_disc++;
            dbg_why = e->reason;
            if (sta_configured) {
                int64_t now = esp_timer_get_time();
                if (sta_got_ip_us != 0 && now - sta_got_ip_us >= STABLE_LINK_RESET_US) {
                    retry_n = 0;
                }
                sta_got_ip_us = 0;
                static const uint32_t retry_delay_ms[] = {500, 1000, 2000, 4000, 8000, 15000, 30000, 60000};
                uint8_t idx = retry_n;
                if (idx >= sizeof(retry_delay_ms) / sizeof(retry_delay_ms[0])) {
                    idx = sizeof(retry_delay_ms) / sizeof(retry_delay_ms[0]) - 1;
                }
                uint32_t delay_ms = retry_delay_ms[idx];
                if (retry_n < 255) retry_n++;
                esp_timer_stop(reconnect_timer);
                esp_timer_start_once(reconnect_timer, (uint64_t)delay_ms * 1000ULL);
            }
            break;
        }
        case WIFI_EVENT_AP_START:
            enable_napt();
            if (wifi_ready_group) xEventGroupSetBits(wifi_ready_group, AP_READY_BIT);
            break;
        default:
            break;
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        esp_netif_dns_info_t dns;
        if (esp_netif_get_dns_info(sta_netif, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK) {
            esp_netif_set_dns_info(ap_netif, ESP_NETIF_DNS_MAIN, &dns);
        }
        enable_napt();
        dbg_ip++;
        sta_got_ip_us = esp_timer_get_time();
        if (wifi_ready_group) xEventGroupSetBits(wifi_ready_group, STA_IP_BIT);
    }
}

static void wifi_start(void)
{
    esp_log_level_set("*", ESP_LOG_NONE);   /* no UART work while routing */
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_ready_group = xEventGroupCreate();
    if (!wifi_ready_group) ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    ap_netif = esp_netif_create_default_wifi_ap();
    sta_netif = esp_netif_create_default_wifi_sta();

    /* Make the DHCP server hand out a DNS server (set to the uplink DNS on connect) */
    esp_netif_dns_info_t dns0 = {0};
    dns0.ip.type = ESP_IPADDR_TYPE_V4;
    dns0.ip.u_addr.ip4.addr = esp_ip4addr_aton("8.8.8.8");
    esp_err_t dhcp_err = esp_netif_dhcps_stop(ap_netif);
    if (dhcp_err != ESP_OK && dhcp_err != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED) {
        ESP_ERROR_CHECK(dhcp_err);
    }
    ESP_ERROR_CHECK(esp_netif_set_dns_info(ap_netif, ESP_NETIF_DNS_MAIN, &dns0));
    uint8_t offer_dns = 0x02; /* OFFER_DNS */
    ESP_ERROR_CHECK(esp_netif_dhcps_option(ap_netif, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER,
                                           &offer_dns, sizeof(offer_dns)));
    dhcp_err = esp_netif_dhcps_start(ap_netif);
    if (dhcp_err != ESP_OK && dhcp_err != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED) {
        ESP_ERROR_CHECK(dhcp_err);
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    /* India permits 2.4 GHz channels 1-13; allow scans to find the router on 12/13 too. */
    wifi_country_t country = {
        .cc = "IN",
        .schan = 1,
        .nchan = 13,
        .max_tx_power = 20,
        .policy = WIFI_COUNTRY_POLICY_MANUAL,
    };
    ESP_ERROR_CHECK(esp_wifi_set_country(&country));

    esp_timer_create_args_t ta = { .callback = reconnect_cb, .name = "reconn" };
    ESP_ERROR_CHECK(esp_timer_create(&ta, &reconnect_timer));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL));

    sta_configured = (strlen(up_ssid) > 0);

    /* Configure AP (needs a mode that contains AP) */
    ESP_ERROR_CHECK(esp_wifi_set_mode(sta_configured ? WIFI_MODE_APSTA : WIFI_MODE_AP));
    wifi_config_t ap = { 0 };
    strlcpy((char *)ap.ap.ssid, ap_ssid, sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen(ap_ssid);
    strlcpy((char *)ap.ap.password, ap_pass, sizeof(ap.ap.password));
    ap.ap.authmode = (strlen(ap_pass) >= 8) ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    /* CCMP (AES) only: TKIP would disable 802.11n speeds for the clients */
    ap.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
    ap.ap.max_connection = AP_MAX_CLIENTS;
    ap.ap.channel = 1; /* follows the uplink channel automatically in APSTA mode */
    ap.ap.beacon_interval = 100;
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N));
#if USE_HT40_BANDWIDTH
    ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT40));
#endif

    if (sta_configured) {
        /* STA: SSID + password. Works for hidden SSIDs too (directed probe, all channels). */
        memset(&sta_cfg, 0, sizeof(sta_cfg));
        strlcpy((char *)sta_cfg.sta.ssid, up_ssid, sizeof(sta_cfg.sta.ssid));
        strlcpy((char *)sta_cfg.sta.password, up_pass, sizeof(sta_cfg.sta.password));
        sta_cfg.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
        sta_cfg.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL; /* several APs with one SSID: strongest */
        sta_cfg.sta.threshold.authmode = (strlen(up_pass) > 0) ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
        sta_cfg.sta.pmf_cfg.capable = true;
        sta_cfg.sta.pmf_cfg.required = false;
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta_cfg));
        ESP_ERROR_CHECK(esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N));
#if USE_HT40_BANDWIDTH
        ESP_ERROR_CHECK(esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT40));
#endif
        /* AP+STA start together below: the phone-facing AP is available immediately.
         * The single radio follows the upstream channel when STA associates. */
    }

    /* Disable modem sleep before Wi-Fi starts and before STA association.
     * This avoids power-save wake latency on the internet forwarding path.
     * It uses more power, but this router is intended for continuous performance. */
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    ESP_ERROR_CHECK(esp_wifi_start());

    /* AP stays available even while the uplink is scanning or reconnecting. */
    /* Do not drop idle phones after the 5 minute default */
    esp_wifi_set_inactive_time(WIFI_IF_AP, 1800);

    /* Do not mark an OTA image healthy until the phone-facing AP is actually up. */
    EventBits_t ready = xEventGroupWaitBits(wifi_ready_group, AP_READY_BIT,
                                            pdFALSE, pdTRUE, pdMS_TO_TICKS(10000));
    if ((ready & AP_READY_BIT) == 0) {
        ESP_LOGE(TAG, "Wi-Fi AP did not start; refusing to validate this firmware");
        ESP_ERROR_CHECK(ESP_ERR_TIMEOUT);
    }
}

/* ------------------------------------------------------------------ Web UI */

#include "web_page.h"

static void json_str(char *dst, size_t len, const char *src)
{
    size_t o = 0;
    for (; *src && o + 7 < len; src++) {
        unsigned char c = (unsigned char)*src;
        if (c == '"' || c == '\\') { dst[o++] = '\\'; dst[o++] = c; }
        else if (c < 0x20) { o += snprintf(dst + o, len - o, "\\u%04x", c); }
        else dst[o++] = c;
    }
    dst[o] = 0;
}

static void url_decode(char *s)
{
    char *o = s;
    while (*s) {
        if (*s == '+') { *o++ = ' '; s++; }
        else if (*s == '%' && s[1] && s[2]) {
            char h[3] = { s[1], s[2], 0 };
            *o++ = (char)strtol(h, NULL, 16);
            s += 3;
        } else *o++ = *s++;
    }
    *o = 0;
}

static esp_err_t h_root(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t h_cfg(httpd_req_t *req)
{
    char a[80], b[80], out[256];
    json_str(a, sizeof(a), up_ssid);
    json_str(b, sizeof(b), ap_ssid);
    snprintf(out, sizeof(out), "{\"us\":\"%s\",\"as\":\"%s\",\"hp\":%d,\"uo\":%d}",
             a, b, strlen(up_pass) ? 1 : 0, (up_ssid[0] && !up_pass[0]) ? 1 : 0);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, out, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t h_rssi(httpd_req_t *req)
{
    wifi_ap_record_t rec;
    char out[48];
    if (esp_wifi_sta_get_ap_info(&rec) == ESP_OK) {
        snprintf(out, sizeof(out), "{\"c\":1,\"r\":%d}", rec.rssi);
    } else {
        snprintf(out, sizeof(out), "{\"c\":0}");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, out, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t h_dbg(httpd_req_t *req)
{
    char out[200];
    snprintf(out, sizeof(out),
             "{\"up\":%u,\"disc\":%u,\"why\":%u,\"ip\":%u,\"ch\":%u,\"heap\":%u,\"min\":%u,\"rst\":%d}",
             (unsigned)(esp_timer_get_time() / 1000000), (unsigned)dbg_disc, (unsigned)dbg_why,
             (unsigned)dbg_ip, (unsigned)last_chan, (unsigned)esp_get_free_heap_size(),
             (unsigned)esp_get_minimum_free_heap_size(), (int)esp_reset_reason());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, out, HTTPD_RESP_USE_STRLEN);
}

static void restart_cb(void *arg) { esp_restart(); }

static void schedule_restart(void)
{
    esp_timer_handle_t t;
    esp_timer_create_args_t a = { .callback = restart_cb, .name = "rst" };
    if (esp_timer_create(&a, &t) == ESP_OK) esp_timer_start_once(t, 1500 * 1000);
}

static esp_err_t h_save(httpd_req_t *req)
{
    char body[512];
    if (req->content_len == 0 || req->content_len >= sizeof(body)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Bad request");
    }
    size_t got = 0;
    while (got < req->content_len) {
        int r = httpd_req_recv(req, body + got, req->content_len - got);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
        if (r <= 0) return ESP_FAIL;
        got += r;
    }
    body[got] = 0;

    char us[33] = "", up[65] = "", as[33] = "", ap[65] = "", uo[4] = "";
    httpd_query_key_value(body, "ussid", us, sizeof(us));
    httpd_query_key_value(body, "upass", up, sizeof(up));
    httpd_query_key_value(body, "assid", as, sizeof(as));
    httpd_query_key_value(body, "apass", ap, sizeof(ap));
    httpd_query_key_value(body, "uopen", uo, sizeof(uo));
    url_decode(us); url_decode(up); url_decode(as); url_decode(ap);

    if (strlen(as) == 0 || strlen(as) > 31) {
        httpd_resp_set_type(req, "text/plain");
        return httpd_resp_sendstr(req, "Router name: 1-31 chars");
    }
    if (strlen(ap) > 0 && strlen(ap) < 8) {
        httpd_resp_set_type(req, "text/plain");
        return httpd_resp_sendstr(req, "Router password: min 8");
    }
    bool open = (uo[0] == '1');
    bool ssid_changed = (strcmp(us, up_ssid) != 0);
    if (strlen(us) > 0 && strlen(up) == 0 && !open && (ssid_changed || strlen(up_pass) == 0)) {
        httpd_resp_set_type(req, "text/plain");
        return httpd_resp_sendstr(req, "Uplink password?");
    }

    strlcpy(up_ssid, us, sizeof(up_ssid));
    if (open) up_pass[0] = 0;
    else if (strlen(up) > 0) strlcpy(up_pass, up, sizeof(up_pass));
    strlcpy(ap_ssid, as, sizeof(ap_ssid));
    if (strlen(ap) > 0) strlcpy(ap_pass, ap, sizeof(ap_pass));

    httpd_resp_set_type(req, "text/plain");
    if (nv_save_all() != ESP_OK) {
        return httpd_resp_sendstr(req, "Save failed.");
    }
    httpd_resp_sendstr(req, "Saved - rebooting");
    schedule_restart();
    return ESP_OK;
}

static esp_err_t h_ota(httpd_req_t *req)
{
    const esp_partition_t *part = esp_ota_get_next_update_partition(NULL);
    httpd_resp_set_type(req, "text/plain");
    if (!part || req->content_len == 0 || req->content_len > part->size) {
        return httpd_resp_sendstr(req, "Bad file size");
    }
    esp_ota_handle_t h;
    if (esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK) {
        return httpd_resp_sendstr(req, "Update failed");
    }
    char *buf = malloc(4096);
    if (!buf) { esp_ota_abort(h); return httpd_resp_sendstr(req, "Out of memory."); }

    size_t left = req->content_len;
    while (left > 0) {
        int r = httpd_req_recv(req, buf, left < 4096 ? left : 4096);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
        if (r <= 0 || esp_ota_write(h, buf, r) != ESP_OK) {
            free(buf);
            esp_ota_abort(h);
            return httpd_resp_sendstr(req, "Upload failed.");
        }
        left -= r;
    }
    free(buf);
    if (esp_ota_end(h) != ESP_OK || esp_ota_set_boot_partition(part) != ESP_OK) {
        return httpd_resp_sendstr(req, "Bad firmware");
    }
    httpd_resp_sendstr(req, "Updated - rebooting");
    schedule_restart();
    return ESP_OK;
}

static esp_err_t http_start(void)
{
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.stack_size = 6144;
    c.task_priority = 2;      /* far below lwIP (18) and WiFi (23): never steals packet-path CPU */
    c.max_open_sockets = 3;
    c.max_uri_handlers = 6;
    c.lru_purge_enable = true;
    httpd_handle_t srv;
    esp_err_t err = httpd_start(&srv, &c);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd start failed: %s", esp_err_to_name(err));
        return err;
    }
    httpd_uri_t u[] = {
        { .uri = "/",     .method = HTTP_GET,  .handler = h_root },
        { .uri = "/cfg",  .method = HTTP_GET,  .handler = h_cfg },
        { .uri = "/rssi", .method = HTTP_GET,  .handler = h_rssi },
        { .uri = "/dbg",  .method = HTTP_GET,  .handler = h_dbg },
        { .uri = "/save", .method = HTTP_POST, .handler = h_save },
        { .uri = "/ota",  .method = HTTP_POST, .handler = h_ota },
    };
    for (size_t i = 0; i < sizeof(u) / sizeof(u[0]); i++) {
        err = httpd_register_uri_handler(srv, &u[i]);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "HTTP route registration failed: %s", esp_err_to_name(err));
            httpd_stop(srv);
            return err;
        }
    }
    return ESP_OK;
}

/* ------------------------------------------------------------------ main */

void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);

    nv_load("ussid", up_ssid, sizeof(up_ssid), "");
    nv_load("upass", up_pass, sizeof(up_pass), "");
    nv_load("assid", ap_ssid, sizeof(ap_ssid), DEF_AP_SSID);
    nv_load("apass", ap_pass, sizeof(ap_pass), DEF_AP_PASS);

    wifi_start();
    ESP_ERROR_CHECK(http_start());

    /*
     * With bootloader rollback enabled, every OTA image starts in
     * PENDING_VERIFY state. Confirm it only after Wi-Fi/AP and the HTTP
     * management/OTA server have initialized successfully. Otherwise the
     * bootloader can restore the previous firmware on the next reset.
     */
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state;
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK &&
        ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_LOGI(TAG, "OTA image started successfully; confirming partition %s",
                 running->label);
        ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
    }
}
