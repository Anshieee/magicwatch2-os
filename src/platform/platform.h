/*
 * Everything the OS needs from the hardware.
 *
 * The simulator implements these in src/sim/sim_platform.c. A watch port
 * implements the same functions with real drivers. The port must also give
 * LVGL a display, a touch input and a millisecond tick (lv_tick_set_cb).
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>

typedef struct {
    int year;
    int month;       /* 1-12 */
    int day;         /* 1-31 */
    int weekday;     /* 0 = Sunday */
    int hour;        /* 0-23 */
    int minute;
    int second;
    int millisecond;
} plat_time_t;

void plat_get_time(plat_time_t * out);
int  plat_heart_rate_bpm(void);       /* -1 when there is no reading */
int  plat_step_count(void);
int  plat_battery_percent(void);      /* 0-100 */
void plat_set_brightness(int percent);
void plat_vibrate(uint32_t ms);

#endif /* PLATFORM_H */
