// Config-mode web server: serves the album page and the small JSON/file API it uses.
//   GET  /                      the page (gzipped, embedded in flash)
//   GET  /api/list              {photos:[{name,w,h,size}], free, total, current}
//   GET  /photos/<name>         the BMP
//   GET  /thumbs/<name>.jpg     its thumbnail, if the page stored one
//   POST /api/upload?name=      body = BMP (800x480 or 480x800, 24 bits)
//   POST /api/thumb?name=       body = JPEG thumbnail
//   POST /api/delete?name=
//   POST /api/shuffle           shuffle the slideshow order
//   GET  /api/settings          {interval, night, from, to, time, timeOk, lang, setup}
//   POST /api/settings?interval=&night=&from=&to=&lang=fr|en&setup=1   (any subset)
//   POST /api/time?t=           set the clock (UTC seconds), sent by the page when it opens
//   POST /api/exit              leave config mode
// Any other address redirects to the page, so phones open it as a captive portal.
#include "web.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "album.h"
#include "clock.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"

static const char *TAG = "web";
extern const uint8_t www_gz_start[] asm("_binary_index_html_gz_start");
extern const uint8_t www_gz_end[] asm("_binary_index_html_gz_end");

static httpd_handle_t s_server;
static volatile bool s_exit;
static volatile int64_t s_last_activity;

#define CHUNK (16 * 1024)

bool web_exit_requested(void) { return s_exit; }
int64_t web_last_activity_us(void) { return s_last_activity; }
static void touch(void) { s_last_activity = esp_timer_get_time(); }

static void url_decode(char *s)
{
    char *o = s;
    for (; *s; s++) {
        if (*s == '%' && s[1] && s[2]) {
            char hex[3] = {s[1], s[2], 0};
            *o++ = (char) strtol(hex, NULL, 16);
            s += 2;
        } else if (*s == '+') {
            *o++ = ' ';
        } else {
            *o++ = *s;
        }
    }
    *o = 0;
}

static bool query_name(httpd_req_t *req, char *name)
{
    char q[160];
    if (httpd_req_get_url_query_str(req, q, sizeof(q)) != ESP_OK) return false;
    if (httpd_query_key_value(q, "name", name, NAME_LEN) != ESP_OK) return false;
    url_decode(name);
    return true;
}

static esp_err_t send_text(httpd_req_t *req, const char *status, const char *msg)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_sendstr(req, msg);
}

static esp_err_t h_index(httpd_req_t *req)
{
    touch();
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, (const char *) www_gz_start, www_gz_end - www_gz_start);
}

static esp_err_t h_list(httpd_req_t *req)
{
    touch();
    photo_t *list = heap_caps_malloc(sizeof(photo_t) * MAX_PHOTOS, MALLOC_CAP_SPIRAM);
    int n = list ? album_list(list, MAX_PHOTOS) : 0;
    size_t cap = 256 + (size_t) n * (NAME_LEN + 64);
    char *js = heap_caps_malloc(cap, MALLOC_CAP_SPIRAM);
    if (!js) {
        free(list);
        return send_text(req, "500 Internal Server Error", "mémoire insuffisante");
    }
    size_t o = snprintf(js, cap, "{\"photos\":[");
    char path[192];
    for (int i = 0; i < n; i++) {
        snprintf(path, sizeof(path), PHOTO_DIR "/%s", list[i].name);
        struct stat st = {0};
        stat(path, &st);
        int w = 0, h = 0;
        album_bmp_size(path, &w, &h);
        // Names come from album_list: no quotes or backslashes can reach the JSON.
        o += snprintf(js + o, cap - o, "%s{\"name\":\"%s\",\"w\":%d,\"h\":%d,\"size\":%ld}", i ? "," : "",
                      list[i].name, w, h, (long) st.st_size);
    }
    uint64_t total = 0, free_b = 0;
    esp_vfs_fat_info("/sdcard", &total, &free_b);
    snprintf(js + o, cap - o, "],\"free\":%llu,\"total\":%llu,\"current\":\"%s\"}", free_b, total, album_current());
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t r = httpd_resp_sendstr(req, js);
    free(js);
    free(list);
    return r;
}

static esp_err_t send_file(httpd_req_t *req, const char *path, const char *type)
{
    FILE *f = fopen(path, "rb");
    if (!f) return send_text(req, "404 Not Found", "introuvable");
    httpd_resp_set_type(req, type);
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    char *buf = heap_caps_malloc(CHUNK, MALLOC_CAP_SPIRAM);
    size_t got;
    esp_err_t r = ESP_OK;
    while (buf && (got = fread(buf, 1, CHUNK, f)) > 0) {
        if ((r = httpd_resp_send_chunk(req, buf, got)) != ESP_OK) break;
        touch();
    }
    fclose(f);
    free(buf);
    if (r == ESP_OK) r = httpd_resp_send_chunk(req, NULL, 0);
    return r;
}

static esp_err_t h_photo(httpd_req_t *req)
{
    touch();
    char name[NAME_LEN];
    strlcpy(name, req->uri + strlen("/photos/"), sizeof(name));
    char *q = strchr(name, '?');
    if (q) *q = 0;
    url_decode(name);
    if (!album_name_ok(name, false)) return send_text(req, "404 Not Found", "introuvable");
    char path[192];
    snprintf(path, sizeof(path), PHOTO_DIR "/%s", name);
    return send_file(req, path, "image/bmp");
}

static esp_err_t h_thumb(httpd_req_t *req)
{
    touch();
    char name[NAME_LEN + 8];
    strlcpy(name, req->uri + strlen("/thumbs/"), sizeof(name));
    char *q = strchr(name, '?');
    if (q) *q = 0;
    url_decode(name);
    size_t n = strlen(name);
    if (n < 9 || strcmp(name + n - 4, ".jpg") != 0) return send_text(req, "404 Not Found", "introuvable");
    name[n - 4] = 0;
    if (!album_name_ok(name, false)) return send_text(req, "404 Not Found", "introuvable");
    char path[192];
    snprintf(path, sizeof(path), THUMB_DIR "/%s.jpg", name);
    return send_file(req, path, "image/jpeg");
}

// Receive the request body into `path`. Returns false (and removes the file) on error.
static bool receive_to(httpd_req_t *req, const char *path, size_t max)
{
    if (req->content_len == 0 || req->content_len > max) return false;
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    char *buf = heap_caps_malloc(CHUNK, MALLOC_CAP_SPIRAM);
    size_t left = req->content_len;
    int retries = 0;
    bool ok = buf != NULL;
    while (ok && left > 0) {
        int got = httpd_req_recv(req, buf, left < CHUNK ? left : CHUNK);
        if (got == HTTPD_SOCK_ERR_TIMEOUT && ++retries < 5) continue;
        if (got <= 0 || fwrite(buf, 1, got, f) != (size_t) got) {
            ok = false;
            break;
        }
        retries = 0;
        left -= got;
        touch();
    }
    free(buf);
    if (fclose(f) != 0) ok = false;
    if (!ok) unlink(path);
    return ok;
}

static esp_err_t h_upload(httpd_req_t *req)
{
    touch();
    char name[NAME_LEN];
    if (!query_name(req, name) || !album_name_ok(name, true))
        return send_text(req, "400 Bad Request", "nom de fichier invalide");
    const char *tmp = PHOTO_DIR "/envoi.tmp";
    if (!receive_to(req, tmp, 4 * 1024 * 1024))
        return send_text(req, "500 Internal Server Error", "réception interrompue, réessayez");
    int w, h;
    if (!album_bmp_size(tmp, &w, &h)) {
        unlink(tmp);
        return send_text(req, "400 Bad Request", "ce n'est pas un BMP 800×480 en 24 bits");
    }
    char path[192];
    snprintf(path, sizeof(path), PHOTO_DIR "/%s", name);
    unlink(path);
    if (rename(tmp, path) != 0) {
        unlink(tmp);
        return send_text(req, "500 Internal Server Error", "écriture sur la carte SD impossible");
    }
    ESP_LOGI(TAG, "photo added: %s (%dx%d)", name, w, h);
    return send_text(req, "200 OK", "ok");
}

static esp_err_t h_thumb_up(httpd_req_t *req)
{
    touch();
    char name[NAME_LEN];
    if (!query_name(req, name) || !album_name_ok(name, false))
        return send_text(req, "400 Bad Request", "nom de fichier invalide");
    char path[192];
    snprintf(path, sizeof(path), THUMB_DIR "/%s.jpg", name);
    if (!receive_to(req, path, 256 * 1024)) return send_text(req, "500 Internal Server Error", "miniature refusée");
    return send_text(req, "200 OK", "ok");
}

static esp_err_t h_delete(httpd_req_t *req)
{
    touch();
    char name[NAME_LEN];
    if (!query_name(req, name) || !album_name_ok(name, false))
        return send_text(req, "400 Bad Request", "nom de fichier invalide");
    char path[192];
    snprintf(path, sizeof(path), PHOTO_DIR "/%s", name);
    if (unlink(path) != 0) return send_text(req, "404 Not Found", "photo introuvable");
    snprintf(path, sizeof(path), THUMB_DIR "/%s.jpg", name);
    unlink(path);
    ESP_LOGI(TAG, "photo removed: %s", name);
    return send_text(req, "200 OK", "ok");
}

static esp_err_t h_shuffle(httpd_req_t *req)
{
    touch();
    if (album_shuffle() < 0) return send_text(req, "500 Internal Server Error", "écriture sur la carte SD impossible");
    ESP_LOGI(TAG, "order shuffled");
    return send_text(req, "200 OK", "ok");
}

static esp_err_t send_settings(httpd_req_t *req)
{
    schedule_t s;
    schedule_load(&s);
    char js[200];
    snprintf(js, sizeof(js),
             "{\"interval\":%u,\"night\":%s,\"from\":%u,\"to\":%u,\"time\":%lld,\"timeOk\":%s,\"lang\":\"%s\",\"setup\":%s}",
             s.interval_min, s.night ? "true" : "false", s.night_from, s.night_to, (long long) time(NULL),
             clock_valid() ? "true" : "false", prefs_lang() == LANG_EN ? "en" : "fr", prefs_setup_done() ? "true" : "false");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, js);
}

static esp_err_t h_settings_get(httpd_req_t *req)
{
    touch();
    return send_settings(req);
}

static esp_err_t h_settings_post(httpd_req_t *req)
{
    touch();
    char q[128], v[12];
    schedule_t s;
    schedule_load(&s);
    if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK) {
        if (httpd_query_key_value(q, "interval", v, sizeof(v)) == ESP_OK) s.interval_min = (uint16_t) atoi(v);
        if (httpd_query_key_value(q, "night", v, sizeof(v)) == ESP_OK) s.night = atoi(v) != 0;
        if (httpd_query_key_value(q, "from", v, sizeof(v)) == ESP_OK) s.night_from = (uint8_t) atoi(v);
        if (httpd_query_key_value(q, "to", v, sizeof(v)) == ESP_OK) s.night_to = (uint8_t) atoi(v);
        if (httpd_query_key_value(q, "lang", v, sizeof(v)) == ESP_OK) {
            if (strcmp(v, "fr") && strcmp(v, "en")) return send_text(req, "400 Bad Request", "langue inconnue");
            prefs_set_lang(strcmp(v, "en") ? LANG_FR : LANG_EN);
        }
        if (httpd_query_key_value(q, "setup", v, sizeof(v)) == ESP_OK) prefs_set_setup_done(atoi(v) != 0);
    }
    if (!schedule_save(&s)) return send_text(req, "400 Bad Request", "réglage refusé");
    ESP_LOGI(TAG, "schedule: every %u min, night %d (%u-%u)", s.interval_min, s.night, s.night_from, s.night_to);
    return send_settings(req);
}

static esp_err_t h_time(httpd_req_t *req)
{
    touch();
    char q[64], v[24];
    if (httpd_req_get_url_query_str(req, q, sizeof(q)) != ESP_OK || httpd_query_key_value(q, "t", v, sizeof(v)) != ESP_OK)
        return send_text(req, "400 Bad Request", "heure manquante");
    if (!clock_set((time_t) atoll(v))) return send_text(req, "400 Bad Request", "heure invalide");
    return send_text(req, "200 OK", "ok");
}

static esp_err_t h_exit(httpd_req_t *req)
{
    touch();
    s_exit = true;
    return send_text(req, "200 OK", "ok");
}

static esp_err_t h_redirect(httpd_req_t *req, httpd_err_code_t err)
{
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
    return httpd_resp_send(req, "Album E-Ink", HTTPD_RESP_USE_STRLEN);
}

void web_start(void)
{
    s_exit = false;
    touch();
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    cfg.max_uri_handlers = 16;
    cfg.stack_size = 8192;
    cfg.lru_purge_enable = true;
    cfg.max_open_sockets = 10;
    cfg.recv_wait_timeout = 15;
    cfg.send_wait_timeout = 15;
    ESP_ERROR_CHECK(httpd_start(&s_server, &cfg));
    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = h_index},
        {.uri = "/index.html", .method = HTTP_GET, .handler = h_index},
        {.uri = "/api/list", .method = HTTP_GET, .handler = h_list},
        {.uri = "/photos/*", .method = HTTP_GET, .handler = h_photo},
        {.uri = "/thumbs/*", .method = HTTP_GET, .handler = h_thumb},
        {.uri = "/api/upload", .method = HTTP_POST, .handler = h_upload},
        {.uri = "/api/thumb", .method = HTTP_POST, .handler = h_thumb_up},
        {.uri = "/api/delete", .method = HTTP_POST, .handler = h_delete},
        {.uri = "/api/shuffle", .method = HTTP_POST, .handler = h_shuffle},
        {.uri = "/api/settings", .method = HTTP_GET, .handler = h_settings_get},
        {.uri = "/api/settings", .method = HTTP_POST, .handler = h_settings_post},
        {.uri = "/api/time", .method = HTTP_POST, .handler = h_time},
        {.uri = "/api/exit", .method = HTTP_POST, .handler = h_exit},
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) httpd_register_uri_handler(s_server, &uris[i]);
    httpd_register_err_handler(s_server, HTTPD_404_NOT_FOUND, h_redirect);
}

void web_stop(void)
{
    if (s_server) httpd_stop(s_server);
    s_server = NULL;
}
