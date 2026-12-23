#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PHOTO_DIR  "/sdcard/06_user_Foundation_img"   // same folder as the stock firmware's mode 1
#define THUMB_DIR  "/sdcard/album_miniatures"         // small JPEGs made by the web page
#define ORDER_FILE "/sdcard/album_ordre.txt"          // slideshow order, one name per line
#define NAME_LEN   64
#define MAX_PHOTOS 400

#define FB_SIZE (800 * 480 / 2)                       // panel buffer: 4 bits per pixel

typedef struct {
    char name[NAME_LEN];
} photo_t;

bool album_mount(void);
// The photos (*.bmp, except the stock firmware's sys_* files) in slideshow order. Returns the count.
int album_list(photo_t *out, int max);
// Shuffle the slideshow order (saved on the card). Returns the photo count, or -1.
int album_shuffle(void);
// True for a name the album shows and the web API accepts (no path, ends in .bmp).
bool album_name_ok(const char *name, bool strict_chars);
// Decode a 24-bit 800x480 (or 480x800) BMP into the panel buffer. Returns false if unreadable.
bool album_render_bmp(const char *path, uint8_t *fb);
// Read width/height of a BMP; false if it is not a 24-bit uncompressed BMP the frame can show.
bool album_bmp_size(const char *path, int *w, int *h);

// Slideshow position, kept across deep sleep and power cuts.
const char *album_current(void);
void album_set_current(const char *name);
// Pick the photo after `current` (or the first). Returns false if the album is empty.
bool album_advance(char *out_name);
// Make sure `current` names an existing photo (after deletions). Returns false if the album is empty.
bool album_resolve_current(char *out_name);
