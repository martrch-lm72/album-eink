// Real-time clock (PCF85063 at I2C 0x51, powered through deep sleep) and the slideshow schedule.
#include "clock.h"

#include <stdlib.h>
#include <sys/time.h>

#include "esp_log.h"
#include "i2c_bsp.h"
#include "nvs.h"

static const char *TAG = "clock";
#define TZ_PARIS "CET-1CEST,M3.5.0,M10.5.0/3"   // France, with summer time
#define MIN_VALID_YEAR 2025

static bool s_valid;

static uint8_t bcd2bin(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t) (((v / 10) << 4) | (v % 10)); }

void clock_init(void)
{
    setenv("TZ", TZ_PARIS, 1);
    tzset();
    uint8_t r[7];   // registers 0x04..0x0A: seconds, minutes, hours, day, weekday, month, year
    if (i2c_read_buff(rtc_dev_handle, 0x04, r, sizeof(r)) != ESP_OK) {
        ESP_LOGW(TAG, "PCF85063 not answering");
        return;
    }
    if (r[0] & 0x80) {   // OS flag: the oscillator stopped, the time is not trustworthy
        ESP_LOGW(TAG, "clock not set yet");
        return;
    }
    struct tm t = {
        .tm_sec = bcd2bin(r[0] & 0x7F),
        .tm_min = bcd2bin(r[1] & 0x7F),
        .tm_hour = bcd2bin(r[2] & 0x3F),
        .tm_mday = bcd2bin(r[3] & 0x3F),
        .tm_mon = bcd2bin(r[5] & 0x1F) - 1,
        .tm_year = bcd2bin(r[6]) + 100,
    };
    if (t.tm_year + 1900 < MIN_VALID_YEAR) return;
    // The chip holds UTC: convert without the local time zone.
    setenv("TZ", "UTC0", 1);
    tzset();
    time_t utc = mktime(&t);
    setenv("TZ", TZ_PARIS, 1);
    tzset();
    struct timeval tv = {.tv_sec = utc};
    settimeofday(&tv, NULL);
    s_valid = true;
    ESP_LOGI(TAG, "time from RTC: %lld", (long long) utc);
}

bool clock_valid(void) { return s_valid; }

bool clock_set(time_t utc)
{
    struct timeval tv = {.tv_sec = utc};
    settimeofday(&tv, NULL);
    struct tm t;
    gmtime_r(&utc, &t);
    if (t.tm_year + 1900 < MIN_VALID_YEAR) return false;
    uint8_t r[7] = {
        bin2bcd(t.tm_sec),   // writing seconds also clears the OS flag
        bin2bcd(t.tm_min), bin2bcd(t.tm_hour), bin2bcd(t.tm_mday),
        (uint8_t) t.tm_wday, bin2bcd(t.tm_mon + 1), bin2bcd(t.tm_year - 100),
    };
    bool ok = i2c_write_buff(rtc_dev_handle, 0x04, r, sizeof(r)) == ESP_OK;
    s_valid = true;   // the system time is right for this session even if the chip failed
    ESP_LOGI(TAG, "time set to %lld (rtc %s)", (long long) utc, ok ? "ok" : "failed");
    return ok;
}

// ---- schedule ----

static bool interval_ok(uint16_t m) { return m == 10 || m == 30 || m == 60 || m == 180 || m == 1440; }

void schedule_load(schedule_t *s)
{
    *s = (schedule_t) {.interval_min = 10, .night = false, .night_from = 22, .night_to = 7};
    nvs_handle_t h;
    if (nvs_open("album", NVS_READONLY, &h) != ESP_OK) return;
    uint16_t iv;
    uint8_t v;
    if (nvs_get_u16(h, "interval", &iv) == ESP_OK && interval_ok(iv)) s->interval_min = iv;
    if (nvs_get_u8(h, "night", &v) == ESP_OK) s->night = v;
    if (nvs_get_u8(h, "night_from", &v) == ESP_OK && v < 24) s->night_from = v;
    if (nvs_get_u8(h, "night_to", &v) == ESP_OK && v < 24) s->night_to = v;
    nvs_close(h);
}

bool schedule_save(const schedule_t *s)
{
    if (!interval_ok(s->interval_min) || s->night_from > 23 || s->night_to > 23) return false;
    nvs_handle_t h;
    if (nvs_open("album", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_u16(h, "interval", s->interval_min) == ESP_OK && nvs_set_u8(h, "night", s->night) == ESP_OK &&
              nvs_set_u8(h, "night_from", s->night_from) == ESP_OK && nvs_set_u8(h, "night_to", s->night_to) == ESP_OK &&
              nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

static bool hour_in_night(const schedule_t *s, int hour)
{
    if (s->night_from == s->night_to) return false;
    if (s->night_from > s->night_to) return hour >= s->night_from || hour < s->night_to;   // e.g. 22 -> 7
    return hour >= s->night_from && hour < s->night_to;                                   // e.g. 1 -> 6
}

bool schedule_is_night(const schedule_t *s)
{
    if (!s->night || !s_valid) return false;
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);
    return hour_in_night(s, t.tm_hour);
}

uint32_t schedule_next_sleep(const schedule_t *s)
{
    uint32_t sleep = (uint32_t) s->interval_min * 60;
    if (!s->night || !s_valid) return sleep;
    time_t now = time(NULL), next = now + sleep;
    struct tm t;
    localtime_r(&next, &t);
    if (!hour_in_night(s, t.tm_hour)) return sleep;
    // Next change falls in the night: wake up at the end of the pause instead.
    // (Step hour by hour: at most 24 steps, and it stays right across summer-time changes.)
    time_t wake = next - t.tm_min * 60 - t.tm_sec;
    for (int i = 0; i < 25; i++) {
        wake += 3600;
        localtime_r(&wake, &t);
        if (!hour_in_night(s, t.tm_hour)) break;
    }
    localtime_r(&wake, &t);
    wake -= t.tm_min * 60 + t.tm_sec;   // on the hour, local time
    return wake > now ? (uint32_t) (wake - now) : sleep;
}

static uint8_t get_u8(const char *key, uint8_t dflt)
{
    nvs_handle_t h;
    uint8_t v = dflt;
    if (nvs_open("album", NVS_READONLY, &h) == ESP_OK) {
        nvs_get_u8(h, key, &v);
        nvs_close(h);
    }
    return v;
}

static bool set_u8(const char *key, uint8_t v)
{
    nvs_handle_t h;
    if (nvs_open("album", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_u8(h, key, v) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

lang_t prefs_lang(void) { return get_u8("lang", LANG_FR) == LANG_EN ? LANG_EN : LANG_FR; }
bool prefs_set_lang(lang_t lang) { return set_u8("lang", lang); }
bool prefs_setup_done(void) { return get_u8("setup", 0) != 0; }
bool prefs_set_setup_done(bool done) { return set_u8("setup", done); }
