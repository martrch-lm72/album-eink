// Album E-Ink — firmware for the Waveshare ESP32-S3-PhotoPainter 7.3" (Spectra E6).
//
// Slideshow: shows the next photo of the SD card's 06_user_Foundation_img folder, then deep
// sleeps for the interval set in the web page (10 min to once a day), with an optional night pause. A short press on BOOT (or KEY) shows the next photo at once.
// BOOT held 5 seconds: config mode. The frame opens the "Album E-Ink" Wi-Fi hotspot and a web
// page to see, add and remove photos, and shows an explanation screen. Config mode ends with
// BOOT held 2 seconds, the page's "Terminer" button, or 15 minutes without activity.
#include <string.h>

#include "album.h"
#include "album_config.h"
#include "clock.h"
#include "esp_netif.h"
#include "dns_server.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "epaper_port.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "web.h"

static const char *TAG = "album";

#define CONFIG_HOLD_MS     5000
#define EXIT_HOLD_MS       2000
#define CONFIG_IDLE_MS     (15 * 60 * 1000)

#define WIFI_SSID          ALBUM_WIFI_SSID       // see album_config.h
#define WIFI_PASSWORD      ALBUM_WIFI_PASSWORD

#define PIN_BOOT  GPIO_NUM_0
#define PIN_KEY   GPIO_NUM_4
#define LED_GREEN GPIO_NUM_42
#define LED_RED   GPIO_NUM_45   // both LEDs are active low

extern void power_init(void);
// The frame's own screens, run-length encoded by tools/make_screens.py: (count, byte) pairs.
typedef struct { const uint8_t *start, *end; } screen_t;
#define SCREEN(name)                                                                   \
    extern const uint8_t name##_start[] asm("_binary_" #name "_rle_start");          \
    extern const uint8_t name##_end[] asm("_binary_" #name "_rle_end");
SCREEN(screen_welcome)
SCREEN(screen_config_fr)
SCREEN(screen_config_en)
SCREEN(screen_empty_fr)
SCREEN(screen_empty_en)
#define SCREEN_OF(name) ((screen_t) {name##_start, name##_end})

static screen_t screen_config(void)
{
    return prefs_lang() == LANG_EN ? SCREEN_OF(screen_config_en) : SCREEN_OF(screen_config_fr);
}
static screen_t screen_empty(void)
{
    return prefs_lang() == LANG_EN ? SCREEN_OF(screen_empty_en) : SCREEN_OF(screen_empty_fr);
}

static uint8_t *s_fb;   // panel buffer, 192 kB in PSRAM

static void led(gpio_num_t pin, bool on) { gpio_set_level(pin, on ? 0 : 1); }
static bool boot_down(void) { return gpio_get_level(PIN_BOOT) == 0; }
static int64_t now_ms(void) { return esp_timer_get_time() / 1000; }

static void io_init(void)
{
    rtc_gpio_deinit(PIN_BOOT);   // they were RTC wake-up pins during deep sleep
    rtc_gpio_deinit(PIN_KEY);
    gpio_config_t in = {
        .pin_bit_mask = (1ULL << PIN_BOOT) | (1ULL << PIN_KEY),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&in);
    gpio_config_t out = {
        .pin_bit_mask = (1ULL << LED_GREEN) | (1ULL << LED_RED),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&out);
    led(LED_GREEN, false);
    led(LED_RED, false);
}

// BOOT woke us up: a short press means "next photo", 5 seconds means "config mode".
static bool held_for_config(void)
{
    int64_t t0 = now_ms();
    led(LED_GREEN, true);
    while (boot_down()) {
        if (now_ms() - t0 >= CONFIG_HOLD_MS) {
            for (int i = 0; i < 4; i++) {   // both LEDs flash: config mode is coming
                led(LED_GREEN, i & 1);
                led(LED_RED, !(i & 1));
                vTaskDelay(pdMS_TO_TICKS(120));
            }
            led(LED_RED, false);
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    led(LED_GREEN, false);
    return false;
}

static void show_buffer(void)
{
    led(LED_GREEN, true);
    epaper_port_display(s_fb);   // about 20 s on Spectra E6
    led(LED_GREEN, false);
}

static void show_screen(screen_t sc)
{
    size_t n = 0;
    for (const uint8_t *p = sc.start; p + 1 < sc.end && n < FB_SIZE; p += 2) {
        size_t run = p[0] < FB_SIZE - n ? p[0] : FB_SIZE - n;
        memset(s_fb + n, p[1], run);
        n += run;
    }
    if (n < FB_SIZE) memset(s_fb + n, 0x11, FB_SIZE - n);   // truncated asset: fill with white
    show_buffer();
}

// Show `name`; if it cannot be read, move on to the next photos. Shows the empty-album screen
// when nothing can be shown.
static void show_photo(char *name, bool sd_ok)
{
    if (sd_ok) {
        for (int tries = 0; tries < 5 && name[0]; tries++) {
            char path[192];
            snprintf(path, sizeof(path), PHOTO_DIR "/%s", name);
            if (album_render_bmp(path, s_fb)) {
                ESP_LOGI(TAG, "showing %s", name);
                show_buffer();
                return;
            }
            if (!album_advance(name)) break;
        }
    }
    show_screen(screen_empty());
}

static void deep_sleep(void)
{
    while (boot_down() || gpio_get_level(PIN_KEY) == 0) vTaskDelay(pdMS_TO_TICKS(20));
    led(LED_GREEN, false);
    led(LED_RED, false);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);   // keeps the button pull-ups
    rtc_gpio_pullup_en(PIN_BOOT);
    rtc_gpio_pulldown_dis(PIN_BOOT);
    rtc_gpio_pullup_en(PIN_KEY);
    rtc_gpio_pulldown_dis(PIN_KEY);
    esp_sleep_enable_ext1_wakeup_io((1ULL << PIN_BOOT) | (1ULL << PIN_KEY), ESP_EXT1_WAKEUP_ANY_LOW);
    schedule_t sched;
    schedule_load(&sched);
    uint32_t secs = schedule_next_sleep(&sched);
    esp_sleep_enable_timer_wakeup((uint64_t) secs * 1000000ULL);
    ESP_LOGI(TAG, "sleeping %lu s", (unsigned long) secs);
    esp_deep_sleep_start();
}

// ---- config mode ----

static SemaphoreHandle_t s_display_done;

static screen_t s_config_screen;

static void display_task(void *arg)
{
    show_screen(s_config_screen);
    xSemaphoreGive(s_display_done);
    vTaskDelete(NULL);
}

static void wifi_ap_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    wifi_config_t ap = {
        .ap = {
            .ssid = WIFI_SSID,
            .ssid_len = sizeof(WIFI_SSID) - 1,
            .password = WIFI_PASSWORD,
            .channel = 6,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "hotspot \"%s\" up, http://192.168.4.1/", WIFI_SSID);
}

// first: the first start after installing; the welcome screen asks for the language on the page.
static void config_mode(bool sd_ok, bool first)
{
    wifi_ap_start();
    dns_server_config_t dns_cfg = DNS_SERVER_CONFIG_SINGLE("*", "WIFI_AP_DEF");   // captive portal
    dns_server_handle_t dns = start_dns_server(&dns_cfg);
    if (sd_ok) web_start();

    s_display_done = xSemaphoreCreateBinary();
    s_config_screen = first ? SCREEN_OF(screen_welcome) : screen_config();
    xTaskCreate(display_task, "display", 4096, NULL, 5, NULL);

    bool armed = false;   // wait for the 5 s press to end before watching for the 2 s one
    int64_t pressed_at = 0;
    for (int tick = 0;; tick++) {
        vTaskDelay(pdMS_TO_TICKS(50));
        led(LED_RED, (tick / 10) % 2);   // slow red blink while the hotspot is open
        if (!boot_down()) {
            armed = true;
            pressed_at = 0;
        } else if (armed) {
            if (!pressed_at) pressed_at = now_ms();
            if (now_ms() - pressed_at >= EXIT_HOLD_MS) {
                ESP_LOGI(TAG, "BOOT held: leaving config mode");
                prefs_set_setup_done(true);   // a deliberate exit also skips the first-start sequence
                break;
            }
        }
        if (sd_ok && web_exit_requested()) {
            prefs_set_setup_done(true);
            vTaskDelay(pdMS_TO_TICKS(500));   // let the page get its answer
            break;
        }
        int64_t idle = sd_ok ? now_ms() - web_last_activity_us() / 1000 : now_ms();
        if (idle > CONFIG_IDLE_MS) {
            ESP_LOGI(TAG, "no activity: leaving config mode");
            break;
        }
    }
    led(LED_RED, false);
    if (sd_ok) web_stop();
    stop_dns_server(dns);
    esp_wifi_stop();
    xSemaphoreTake(s_display_done, portMAX_DELAY);   // the panel must finish before the next refresh
}

void app_main(void)
{
    io_init();
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    bool config = false, next = true;
    if (cause == ESP_SLEEP_WAKEUP_EXT1) {
        uint64_t pins = esp_sleep_get_ext1_wakeup_status();
        if (pins & (1ULL << PIN_BOOT)) config = held_for_config();
    } else if (cause != ESP_SLEEP_WAKEUP_TIMER) {
        next = false;   // power on or reset: show the photo we were on
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    power_init();
    clock_init();
    if (cause == ESP_SLEEP_WAKEUP_TIMER) {
        schedule_t sched;
        schedule_load(&sched);
        if (schedule_is_night(&sched)) {   // night pause: keep the picture, go back to sleep
            ESP_LOGI(TAG, "night pause");
            deep_sleep();
        }
    }
    s_fb = heap_caps_malloc(FB_SIZE, MALLOC_CAP_SPIRAM);
    assert(s_fb);
    bool sd_ok = album_mount();
    epaper_port_init();

    // First start after installing: open the hotspot so the page can ask language and pace.
    bool first = !config && cause != ESP_SLEEP_WAKEUP_TIMER && cause != ESP_SLEEP_WAKEUP_EXT1 && !prefs_setup_done();
    if (first) ESP_LOGI(TAG, "first start: opening the hotspot");

    char name[NAME_LEN] = "";
    if (config || first) {
        config_mode(sd_ok, first);
        if (sd_ok) album_resolve_current(name);
    } else if (sd_ok) {
        if (next) album_advance(name);
        else album_resolve_current(name);
    }
    show_photo(name, sd_ok);
    deep_sleep();
}
