#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

// Slideshow schedule, saved in NVS and edited from the web page.
typedef struct {
    uint16_t interval_min;   // 10, 30, 60, 180 or 1440
    bool night;              // no photo change at night
    uint8_t night_from;      // hour (local time) the pause starts, 0-23
    uint8_t night_to;        // hour it ends
} schedule_t;

// Read the PCF85063 clock into the system time (UTC) and set the French time zone.
// Must run after power_init() (the clock is on the same I2C bus).
void clock_init(void);
// True once the clock has been set (by the web page) and kept running since.
bool clock_valid(void);
// Set both the system time and the PCF85063 (UTC seconds).
bool clock_set(time_t utc);

void schedule_load(schedule_t *s);
bool schedule_save(const schedule_t *s);
// Seconds to sleep before the next photo, honouring the night pause when the time is known.
uint32_t schedule_next_sleep(const schedule_t *s);
// True when the night pause is on and it is night now (a timer wake-up then changes nothing).
bool schedule_is_night(const schedule_t *s);

// Frame preferences, also in NVS.
typedef enum { LANG_FR = 0, LANG_EN = 1 } lang_t;
lang_t prefs_lang(void);
bool prefs_set_lang(lang_t lang);
// False until the first-start sequence has been completed (or skipped) once.
bool prefs_setup_done(void);
bool prefs_set_setup_done(bool done);
