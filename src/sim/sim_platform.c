/* The hardware interface, faked on a PC. All sensor values are invented. */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#include "lvgl.h"
#include "platform.h"
#include "sim.h"
#include "theme.h"

/* Start of the virtual clock: Thursday 31 December 2026, 10:09:30. */
#define VIRTUAL_START_MS ((10u * 3600 + 9 * 60 + 30) * 1000u)

static bool virtual_clock;
static uint32_t virtual_ms;
static lv_obj_t * dimmer;

void sim_use_virtual_clock(void) { virtual_clock = true; }
void sim_advance_clock(uint32_t ms) { virtual_ms += ms; }
uint32_t sim_virtual_tick(void) { return virtual_ms; }

void plat_get_time(plat_time_t * out)
{
    if(virtual_clock) {
        uint32_t ms = VIRTUAL_START_MS + virtual_ms;
        *out = (plat_time_t) {
            .year = 2026, .month = 12, .day = 31, .weekday = 4,
            .hour = (int)(ms / 3600000 % 24), .minute = (int)(ms / 60000 % 60),
            .second = (int)(ms / 1000 % 60), .millisecond = (int)(ms % 1000),
        };
        return;
    }

    struct timespec ts;
    struct tm local;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &local);
    *out = (plat_time_t) {
        .year = local.tm_year + 1900, .month = local.tm_mon + 1, .day = local.tm_mday,
        .weekday = local.tm_wday, .hour = local.tm_hour, .minute = local.tm_min,
        .second = local.tm_sec, .millisecond = (int)(ts.tv_nsec / 1000000),
    };
}

int plat_heart_rate_bpm(void) { return 72 + (int)lroundf(3 * sinf(lv_tick_get() / 4000.0f)); }
int plat_step_count(void) { return 6240 + (int)(lv_tick_get() / 2000); }
int plat_battery_percent(void) { return 84; }

void plat_set_brightness(int percent)
{
    if(dimmer) lv_obj_set_style_bg_opa(dimmer, (lv_opa_t)((100 - percent) * 2), 0);
}

void plat_vibrate(uint32_t ms)
{
    printf("[vibrate %u ms]\n", (unsigned)ms);
}

void sim_add_bezel(void)
{
    lv_obj_t * layer = lv_layer_sys();

    dimmer = lv_obj_create(layer);
    lv_obj_set_size(dimmer, SCREEN_D, SCREEN_D);
    lv_obj_set_clickable(dimmer, false);
    lv_obj_set_scrollable(dimmer, false);
    lv_obj_set_style_bg_color(dimmer, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(dimmer, LV_OPA_TRANSP, 0);

    /* A thick outline around a circle hides the corners the panel lacks. */
    lv_obj_t * mask = lv_obj_create(layer);
    lv_obj_set_size(mask, SCREEN_D, SCREEN_D);
    lv_obj_set_clickable(mask, false);
    lv_obj_set_scrollable(mask, false);
    lv_obj_set_style_radius(mask, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_outline_width(mask, 120, 0);
    lv_obj_set_style_outline_color(mask, lv_color_hex(0x2B2F35), 0);
    lv_obj_set_style_outline_opa(mask, LV_OPA_COVER, 0);
}
