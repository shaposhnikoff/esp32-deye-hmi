#include "settings.h"

#include <string.h>

#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "settings";
static const char *NS = "hmi";
#define DEFAULT_OTA_URL "https://shaposhnikoff.github.io/firmware/deye-hmi/deye_hmi.bin"
#define OTA_URL_0_2_2 "https://github.com/shaposhnikoff/esp32-deye-hmi/releases/latest/download/deye_hmi.bin"

void settings_defaults(app_settings_t *s)
{
    memset(s, 0, sizeof(*s));
    strlcpy(s->backend_host, CONFIG_DEYE_DEFAULT_BACKEND_HOST, sizeof(s->backend_host));
    s->backend_port = CONFIG_DEYE_DEFAULT_BACKEND_PORT;
    s->poll_interval_s = 3;
    s->stale_after_s = 30;
    s->screen_timeout_s = 0;
    s->battery_capacity_wh = CONFIG_DEYE_BATTERY_CAPACITY_WH;
    s->battery_cutoff_pct = 20;
    s->battery_warning_pct = 40;
    strlcpy(s->outage_group, "GPV4.1", sizeof(s->outage_group));
    s->theme = THEME_DARK;
    s->grid_sign = GRID_SIGN_UNVERIFIED;
    strlcpy(s->ntp_server, "pool.ntp.org", sizeof(s->ntp_server));
    strlcpy(s->ota_url, DEFAULT_OTA_URL, sizeof(s->ota_url));
}

bool settings_backend_configured(const app_settings_t *s)
{
    return s->backend_host[0] != '\0' && s->backend_port != 0;
}

static void get_str(nvs_handle_t h, const char *key, char *dst, size_t len)
{
    size_t n = len;
    if (nvs_get_str(h, key, dst, &n) != ESP_OK) {
        /* keep default */
    }
    dst[len - 1] = '\0';
}

static void get_u16(nvs_handle_t h, const char *key, uint16_t *dst, uint16_t min, uint16_t max)
{
    uint16_t v;
    if (nvs_get_u16(h, key, &v) == ESP_OK && v >= min && v <= max) {
        *dst = v;
    }
}

static void get_u8(nvs_handle_t h, const char *key, uint8_t *dst, uint8_t max)
{
    uint8_t v;
    if (nvs_get_u8(h, key, &v) == ESP_OK && v <= max) {
        *dst = v;
    }
}

esp_err_t settings_load(app_settings_t *out)
{
    settings_defaults(out);
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS layout changed, erasing");
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        return err;
    }
    nvs_handle_t h;
    err = nvs_open(NS, NVS_READONLY, &h);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK; /* first boot */
    }
    if (err != ESP_OK) {
        return err;
    }
    get_str(h, "ssid", out->wifi_ssid, sizeof(out->wifi_ssid));
    get_str(h, "pass", out->wifi_pass, sizeof(out->wifi_pass));
    get_str(h, "ip", out->static_ip, sizeof(out->static_ip));
    get_str(h, "netmask", out->netmask, sizeof(out->netmask));
    get_str(h, "gateway", out->gateway, sizeof(out->gateway));
    get_str(h, "dns", out->dns_server, sizeof(out->dns_server));
    get_str(h, "ntp", out->ntp_server, sizeof(out->ntp_server));
    get_str(h, "host", out->backend_host, sizeof(out->backend_host));
    get_u16(h, "port", &out->backend_port, 1, 65535);
    get_u16(h, "poll", &out->poll_interval_s, 2, 60);
    get_u16(h, "stale", &out->stale_after_s, 10, 3600);
    /* New key: values saved by older firmware fall back to Never. */
    get_u16(h, "scr_to2", &out->screen_timeout_s, 0, 3600);
    /* Battery capacity comes from Kconfig only; the old "bat_wh" key is ignored. */
    get_u8(h, "bat_cut", &out->battery_cutoff_pct, 99);
    get_u8(h, "bat_warn", &out->battery_warning_pct, 100);
    get_str(h, "out_group", out->outage_group, sizeof(out->outage_group));
    get_u8(h, "theme", &out->theme, THEME_LIGHT);
    get_u8(h, "gsign", &out->grid_sign, GRID_SIGN_POSITIVE_EXPORT);
    get_u8(h, "lang", &out->language, 0);
    get_str(h, "ota_url", out->ota_url, sizeof(out->ota_url));
    /* Older firmware persisted an empty URL or the previous default. */
    if (out->ota_url[0] == '\0' || strcmp(out->ota_url, OTA_URL_0_2_2) == 0)
        strlcpy(out->ota_url, DEFAULT_OTA_URL, sizeof(out->ota_url));
    get_str(h, "pin", out->pin, sizeof(out->pin));
    nvs_close(h);
    ESP_LOGI(TAG, "loaded: wifi=%s backend=%s:%u poll=%us", out->wifi_ssid[0] ? "configured" : "unset",
             out->backend_host[0] ? out->backend_host : "(unset)", out->backend_port, out->poll_interval_s);
    return ESP_OK;
}

esp_err_t settings_save(const app_settings_t *s)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
#define TRY(x)                                                                                                         \
    do {                                                                                                               \
        if ((err = (x)) != ESP_OK) {                                                                                   \
            nvs_close(h);                                                                                              \
            return err;                                                                                                \
        }                                                                                                              \
    } while (0)
    TRY(nvs_set_str(h, "ssid", s->wifi_ssid));
    TRY(nvs_set_str(h, "pass", s->wifi_pass));
    TRY(nvs_set_str(h, "ip", s->static_ip));
    TRY(nvs_set_str(h, "netmask", s->netmask));
    TRY(nvs_set_str(h, "gateway", s->gateway));
    TRY(nvs_set_str(h, "dns", s->dns_server));
    TRY(nvs_set_str(h, "ntp", s->ntp_server));
    TRY(nvs_set_str(h, "host", s->backend_host));
    TRY(nvs_set_u16(h, "port", s->backend_port));
    TRY(nvs_set_u16(h, "poll", s->poll_interval_s));
    TRY(nvs_set_u16(h, "stale", s->stale_after_s));
    TRY(nvs_set_u16(h, "scr_to2", s->screen_timeout_s));
    TRY(nvs_set_u8(h, "bat_cut", s->battery_cutoff_pct));
    TRY(nvs_set_u8(h, "bat_warn", s->battery_warning_pct));
    TRY(nvs_set_str(h, "out_group", s->outage_group));
    TRY(nvs_set_u8(h, "theme", s->theme));
    TRY(nvs_set_u8(h, "gsign", s->grid_sign));
    TRY(nvs_set_u8(h, "lang", s->language));
    TRY(nvs_set_str(h, "ota_url", s->ota_url));
    TRY(nvs_set_str(h, "pin", s->pin));
#undef TRY
    err = nvs_commit(h);
    nvs_close(h);
    return err;
}

esp_err_t settings_erase(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_erase_all(h);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

/* --- Web flasher settings (KEY=VALUE lines) -------------------------------- */

static bool text_lookup(const char *text, const char *key, char *out, size_t size)
{
    const size_t key_len = strlen(key);
    const char *p = text;
    while (*p) {
        while (*p == '\n' || *p == '\r' || *p == ' ' || *p == '\t') {
            ++p;
        }
        if (strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            const char *v = p + key_len + 1;
            size_t n = 0;
            while (v[n] && v[n] != '\n' && v[n] != '\r') {
                ++n;
            }
            if (n == 0 || n >= size) {
                return false;
            }
            memcpy(out, v, n);
            out[n] = '\0';
            return true;
        }
        while (*p && *p != '\n') {
            ++p;
        }
    }
    return false;
}

static bool text_u16(const char *text, const char *key, uint16_t *out)
{
    char buf[16];
    if (!text_lookup(text, key, buf, sizeof(buf))) {
        return false;
    }
    char *end = NULL;
    const unsigned long v = strtoul(buf, &end, 10);
    if (end == buf || end == NULL || *end != '\0' || v > 65535) {
        return false;
    }
    *out = (uint16_t)v;
    return true;
}

static bool web_password_valid(const char *p)
{
    const size_t n = strlen(p);
    if (n == 0) {
        return true;
    }
    if (n >= 8 && n <= 63) {
        return true;
    }
    if (n == 64) {
        for (const char *q = p; *q; ++q) {
            if (!((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'f') ||
                  (*q >= 'A' && *q <= 'F'))) {
                return false;
            }
        }
        return true;
    }
    return false;
}

static bool web_host_valid(const char *h)
{
    return h[0] != '\0' && strcspn(h, "/:@?#[] \t\r\n") == strlen(h);
}

esp_err_t settings_from_text(app_settings_t *s, const char *text)
{
    settings_defaults(s);
    char buf[160];
    uint16_t u;

    if (text_lookup(text, "wifi_ssid", buf, sizeof(s->wifi_ssid))) {
        strlcpy(s->wifi_ssid, buf, sizeof(s->wifi_ssid));
    }
    if (text_lookup(text, "wifi_pass", buf, sizeof(s->wifi_pass))) {
        if (!web_password_valid(buf)) {
            return ESP_ERR_INVALID_ARG;
        }
        strlcpy(s->wifi_pass, buf, sizeof(s->wifi_pass));
    }
    if (text_lookup(text, "backend_host", buf, sizeof(s->backend_host))) {
        if (!web_host_valid(buf)) {
            return ESP_ERR_INVALID_ARG;
        }
        strlcpy(s->backend_host, buf, sizeof(s->backend_host));
    }
    if (text_u16(text, "backend_port", &u)) {
        if (u == 0) {
            return ESP_ERR_INVALID_ARG;
        }
        s->backend_port = u;
    }
    if (text_lookup(text, "ntp_server", buf, sizeof(s->ntp_server))) {
        strlcpy(s->ntp_server, buf, sizeof(s->ntp_server));
    }
    if (text_lookup(text, "static_ip", buf, sizeof(s->static_ip))) {
        strlcpy(s->static_ip, buf, sizeof(s->static_ip));
    }
    if (text_lookup(text, "netmask", buf, sizeof(s->netmask))) {
        strlcpy(s->netmask, buf, sizeof(s->netmask));
    }
    if (text_lookup(text, "gateway", buf, sizeof(s->gateway))) {
        strlcpy(s->gateway, buf, sizeof(s->gateway));
    }
    if (text_lookup(text, "dns_server", buf, sizeof(s->dns_server))) {
        strlcpy(s->dns_server, buf, sizeof(s->dns_server));
    }
    if (text_u16(text, "poll_interval_s", &u)) {
        if (u < 2 || u > 60) {
            return ESP_ERR_INVALID_ARG;
        }
        s->poll_interval_s = u;
    }
    if (text_u16(text, "stale_after_s", &u)) {
        if (u < 10 || u > 3600) {
            return ESP_ERR_INVALID_ARG;
        }
        s->stale_after_s = u;
    }
    return ESP_OK;
}

#ifdef CONFIG_DEYE_WEB_BUILD
#include "esp_partition.h"

esp_err_t settings_load_web(app_settings_t *out)
{
    const esp_partition_t *part =
        esp_partition_find_first((esp_partition_type_t)0x40, 0, "config");
    if (part == NULL) {
        return ESP_ERR_NOT_FOUND;
    }
    static uint8_t blob[4096 + 1];
    if (esp_partition_read(part, 0, blob, 4096) != ESP_OK) {
        return ESP_ERR_INVALID_STATE;
    }
    blob[4096] = '\0';
    return settings_from_text(out, (const char *)blob);
}
#endif
