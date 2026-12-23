#include "album.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "driver/sdmmc_host.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_vfs_fat.h"
#include "nvs.h"
#include "sdmmc_cmd.h"

static const char *TAG = "album";

// SD card wiring on the PhotoPainter (4-bit SDMMC), from the Waveshare demo.
#define SD_CLK 39
#define SD_CMD 41
#define SD_D0  40
#define SD_D1  1
#define SD_D2  2
#define SD_D3  38

static sdmmc_card_t *s_card;
static RTC_DATA_ATTR char s_current[NAME_LEN];     // survives deep sleep
static RTC_DATA_ATTR int32_t s_current_pos;       // its place in the order, for when it gets deleted
static RTC_DATA_ATTR uint32_t s_current_magic;     // 0xA1B0 once s_current is valid

bool album_mount(void)
{
    esp_vfs_fat_sdmmc_mount_config_t mount = {
        .format_if_mount_failed = false,
        .max_files = 6,
        .allocation_unit_size = 16 * 1024,
    };
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 4;
    slot.clk = SD_CLK;
    slot.cmd = SD_CMD;
    slot.d0 = SD_D0;
    slot.d1 = SD_D1;
    slot.d2 = SD_D2;
    slot.d3 = SD_D3;
    esp_err_t err = esp_vfs_fat_sdmmc_mount("/sdcard", &host, &slot, &mount, &s_card);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SD card not mounted: %s", esp_err_to_name(err));
        return false;
    }
    mkdir(PHOTO_DIR, 0775);
    mkdir(THUMB_DIR, 0775);
    return true;
}

bool album_name_ok(const char *name, bool strict_chars)
{
    size_t n = strlen(name);
    if (n < 5 || n >= NAME_LEN - 5 || strcasecmp(name + n - 4, ".bmp") != 0) return false;
    if (strchr(name, '/') || strchr(name, '\\') || strstr(name, "..") || name[0] == '.') return false;
    if (strict_chars) {
        for (size_t i = 0; i < n - 4; i++) {
            unsigned char c = (unsigned char) name[i];
            if (!(isalnum(c) || c == '_' || c == '-')) return false;
        }
    }
    return true;
}

static int cmp_photo(const void *a, const void *b)
{
    return strcasecmp(((const photo_t *) a)->name, ((const photo_t *) b)->name);
}

static int scan_dir(photo_t *out, int max)
{
    DIR *d = opendir(PHOTO_DIR);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) && n < max) {
        if (e->d_type == DT_DIR) continue;
        if (strncasecmp(e->d_name, "sys_", 4) == 0) continue;   // stock firmware's working file
        if (!album_name_ok(e->d_name, false)) continue;
        strlcpy(out[n].name, e->d_name, NAME_LEN);
        n++;
    }
    closedir(d);
    qsort(out, n, sizeof(photo_t), cmp_photo);
    return n;
}

// The slideshow order: the names saved in ORDER_FILE first (as saved), then any photo not in
// it (new ones) in name order. With no order file, it is simply the name order.
int album_list(photo_t *out, int max)
{
    int n = scan_dir(out, max);
    FILE *f = fopen(ORDER_FILE, "r");
    if (!f || n < 2) {
        if (f) fclose(f);
        return n;
    }
    photo_t *tmp = heap_caps_malloc(sizeof(photo_t) * n, MALLOC_CAP_SPIRAM);
    bool *used = calloc(n, sizeof(bool));
    if (!tmp || !used) {
        free(tmp);
        free(used);
        fclose(f);
        return n;
    }
    int k = 0;
    char line[NAME_LEN + 4];
    while (k < n && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        for (int i = 0; i < n; i++) {
            if (!used[i] && strcasecmp(out[i].name, line) == 0) {
                used[i] = true;
                tmp[k++] = out[i];
                break;
            }
        }
    }
    fclose(f);
    for (int i = 0; i < n; i++)
        if (!used[i]) tmp[k++] = out[i];
    memcpy(out, tmp, sizeof(photo_t) * n);
    free(tmp);
    free(used);
    return n;
}

int album_shuffle(void)
{
    photo_t *list = heap_caps_malloc(sizeof(photo_t) * MAX_PHOTOS, MALLOC_CAP_SPIRAM);
    if (!list) return -1;
    int n = scan_dir(list, MAX_PHOTOS);
    for (int i = n - 1; i > 0; i--) {   // Fisher-Yates with the hardware RNG
        int j = esp_random() % (i + 1);
        photo_t t = list[i];
        list[i] = list[j];
        list[j] = t;
    }
    FILE *f = fopen(ORDER_FILE ".tmp", "w");
    if (!f) {
        free(list);
        return -1;
    }
    for (int i = 0; i < n; i++) fprintf(f, "%s\n", list[i].name);
    bool ok = fclose(f) == 0;
    unlink(ORDER_FILE);
    ok = ok && rename(ORDER_FILE ".tmp", ORDER_FILE) == 0;
    // The photo on the frame now is the start of the new round.
    if (ok && n) {
        strlcpy(s_current, list[0].name, sizeof(s_current));
        s_current_pos = 0;
        s_current_magic = 0xA1B0;
        album_set_current(list[0].name);
    }
    free(list);
    return ok ? n : -1;
}

typedef struct __attribute__((packed)) {
    uint16_t type;
    uint32_t file_size;
    uint32_t reserved;
    uint32_t offset;
    uint32_t hdr_size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bpp;
    uint32_t compression;
} bmp_head_t;

static bool read_head(FILE *f, bmp_head_t *h)
{
    if (fread(h, 1, sizeof(*h), f) != sizeof(*h)) return false;
    if (h->type != 0x4D42 || h->bpp != 24 || h->compression != 0) return false;
    int w = h->width, ht = abs(h->height);
    return (w == 800 && ht == 480) || (w == 480 && ht == 800);
}

bool album_bmp_size(const char *path, int *w, int *h)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    bmp_head_t hd;
    bool ok = read_head(f, &hd);
    fclose(f);
    if (ok) {
        *w = hd.width;
        *h = abs(hd.height);
    }
    return ok;
}

// Nearest of the six panel colours. Pictures made by the converter only hold the
// exact values; anything else (a BMP from elsewhere) still gets a fair mapping.
static uint8_t panel_colour(uint8_t b, uint8_t g, uint8_t r)
{
    static const uint8_t pal[6][4] = {
        // r, g, b, panel index
        {0, 0, 0, 0}, {255, 255, 255, 1}, {255, 255, 0, 2}, {255, 0, 0, 3}, {0, 0, 255, 5}, {0, 255, 0, 6},
    };
    int best = 0, bestd = 1 << 30;
    for (int i = 0; i < 6; i++) {
        int dr = r - pal[i][0], dg = g - pal[i][1], db = b - pal[i][2];
        int d = dr * dr + dg * dg + db * db;
        if (d < bestd) {
            bestd = d;
            best = i;
        }
    }
    return pal[best][3];
}

static inline void put_px(uint8_t *fb, int x, int y, uint8_t c)
{
    // The panel is mounted upside down: draw with a 180° turn, like the Waveshare code.
    x = 799 - x;
    y = 479 - y;
    uint8_t *p = &fb[y * 400 + x / 2];
    *p = (x & 1) ? ((*p & 0xF0) | c) : ((*p & 0x0F) | (c << 4));
}

bool album_render_bmp(const char *path, uint8_t *fb)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    bmp_head_t h;
    if (!read_head(f, &h) || fseek(f, h.offset, SEEK_SET) != 0) {
        fclose(f);
        ESP_LOGW(TAG, "not a frame BMP: %s", path);
        return false;
    }
    int w = h.width, ht = abs(h.height);
    bool bottom_up = h.height > 0;
    size_t row = ((size_t) w * 3 + 3) & ~3u;
    uint8_t *buf = heap_caps_malloc(row, MALLOC_CAP_DEFAULT);
    if (!buf) {
        fclose(f);
        return false;
    }
    memset(fb, 0x11, FB_SIZE);   // white
    bool ok = true;
    for (int r = 0; r < ht; r++) {
        if (fread(buf, 1, row, f) != row) {
            ok = false;
            break;
        }
        int y = bottom_up ? ht - 1 - r : r;
        for (int x = 0; x < w; x++) {
            uint8_t c = panel_colour(buf[x * 3], buf[x * 3 + 1], buf[x * 3 + 2]);
            if (w == 800) {
                put_px(fb, x, y, c);
            } else {
                // Portrait picture: turned a quarter clockwise, so the frame is hung with its
                // right edge up (the picture's top is on the frame's right side).
                put_px(fb, 799 - y, x, c);
            }
        }
    }
    free(buf);
    fclose(f);
    return ok;
}

// ---- slideshow position ----

static void load_current(void)
{
    if (s_current_magic == 0xA1B0) return;
    s_current[0] = 0;
    nvs_handle_t h;
    if (nvs_open("album", NVS_READONLY, &h) == ESP_OK) {
        size_t len = sizeof(s_current);
        if (nvs_get_str(h, "current", s_current, &len) != ESP_OK) s_current[0] = 0;
        nvs_close(h);
    }
    s_current_magic = 0xA1B0;
}

const char *album_current(void)
{
    load_current();
    return s_current;
}

void album_set_current(const char *name)
{
    load_current();
    if (strcmp(s_current, name) == 0) return;
    strlcpy(s_current, name, sizeof(s_current));
    nvs_handle_t h;
    if (nvs_open("album", NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_str(h, "current", s_current);
        nvs_commit(h);
        nvs_close(h);
    }
}

static photo_t *list_alloc(int *n)
{
    photo_t *list = heap_caps_malloc(sizeof(photo_t) * MAX_PHOTOS, MALLOC_CAP_SPIRAM);
    *n = list ? album_list(list, MAX_PHOTOS) : 0;
    return list;
}

static int find(const photo_t *list, int n, const char *name)
{
    for (int i = 0; i < n; i++)
        if (strcasecmp(list[i].name, name) == 0) return i;
    return -1;
}

static void pick(const photo_t *list, int i, char *out)
{
    strlcpy(out, list[i].name, NAME_LEN);
    s_current_pos = i;
    album_set_current(out);
}

bool album_advance(char *out)
{
    int n;
    photo_t *list = list_alloc(&n);
    if (n == 0) {
        free(list);
        return false;
    }
    int at = album_current()[0] ? find(list, n, album_current()) : -1;
    // Current photo deleted: the one that took its place comes next.
    int next = at >= 0 ? (at + 1) % n : (album_current()[0] ? s_current_pos % n : 0);
    pick(list, next, out);
    free(list);
    return true;
}

bool album_resolve_current(char *out)
{
    int n;
    photo_t *list = list_alloc(&n);
    if (n == 0) {
        free(list);
        return false;
    }
    int at = album_current()[0] ? find(list, n, album_current()) : -1;
    if (at < 0) at = album_current()[0] ? s_current_pos % n : 0;
    pick(list, at, out);
    free(list);
    return true;
}
