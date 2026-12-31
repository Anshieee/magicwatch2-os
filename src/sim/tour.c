/*
 * Headless run: walks through every screen with a fixed clock and scripted
 * touch, saves a screenshot of each, and reports how many pixels were redrawn
 * per frame. That count is what a watch processor would have to fill.
 */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "apps.h"
#include "os.h"
#include "sim.h"
#include "theme.h"

#define FRAME_MS 16
#define BUF_LINES 60

static uint16_t panel[SCREEN_D * SCREEN_D];
static uint8_t draw_buf[SCREEN_D * BUF_LINES * 2] __attribute__((aligned(4)));

static struct {
    uint32_t current;  /* pixels in the frame being flushed */
    uint32_t frames;
    uint32_t peak;
    uint64_t total;
} redraw;

static struct {
    int x, y;
    bool down;
} touch;

static const char * out_dir;
static int failures;

static void flush(lv_display_t * display, const lv_area_t * area, uint8_t * pixels)
{
    int width = lv_area_get_width(area);
    int height = lv_area_get_height(area);
    for(int row = 0; row < height; row++) {
        memcpy(&panel[(area->y1 + row) * SCREEN_D + area->x1], pixels + row * width * 2,
               (size_t)width * 2);
    }

    redraw.current += (uint32_t)(width * height);
    if(lv_display_flush_is_last(display)) {
        redraw.frames++;
        redraw.total += redraw.current;
        if(redraw.current > redraw.peak) redraw.peak = redraw.current;
        redraw.current = 0;
    }
    lv_display_flush_ready(display);
}

static void read_touch(lv_indev_t * indev, lv_indev_data_t * data)
{
    LV_UNUSED(indev);
    data->point.x = touch.x;
    data->point.y = touch.y;
    data->state = touch.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void run(uint32_t ms)
{
    for(uint32_t t = 0; t < ms; t += FRAME_MS) {
        sim_advance_clock(FRAME_MS);
        lv_timer_handler();
    }
}

static void stats_reset(void) { memset(&redraw, 0, sizeof(redraw)); }

static void tap(int x, int y)
{
    touch.x = x;
    touch.y = y;
    touch.down = true;
    run(64);
    touch.down = false;
    run(400);
}

static void swipe(int from_x, int to_x, int y)
{
    touch.y = y;
    touch.down = true;
    for(int i = 0; i <= 8; i++) {
        touch.x = from_x + (to_x - from_x) * i / 8;
        run(FRAME_MS);
    }
    touch.down = false;
    run(400);
}

static void press(os_btn_t button, bool long_press)
{
    os_button(button, long_press);
    run(400);
}

static void shot(const char * name, os_app_t expected)
{
    static const char * const APPS[] = { "face", "apps", "stopwatch", "timer", "settings" };
    os_app_t app = os_current_app();
    bool ok = app == expected;
    if(!ok) failures++;

    printf("%-22s on %-9s %s | frames %4u, pixels per frame: avg %6u, peak %6u\n",
           name, APPS[app], ok ? "ok  " : "WRONG", (unsigned)redraw.frames,
           (unsigned)(redraw.frames ? redraw.total / redraw.frames : 0), (unsigned)redraw.peak);
    stats_reset();

    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", out_dir, name);
    FILE * file = fopen(path, "wb");
    if(!file) {
        perror(path);
        failures++;
        return;
    }
    fprintf(file, "P6\n%d %d\n255\n", SCREEN_D, SCREEN_D);
    for(int i = 0; i < SCREEN_D * SCREEN_D; i++) {
        uint16_t p = panel[i];
        uint8_t rgb[3] = {
            (uint8_t)((p >> 11) * 255 / 31),
            (uint8_t)(((p >> 5) & 0x3F) * 255 / 63),
            (uint8_t)((p & 0x1F) * 255 / 31),
        };
        fwrite(rgb, 1, sizeof(rgb), file);
    }
    fclose(file);
}

static void expect(bool condition, const char * what)
{
    if(condition) return;
    printf("WRONG: %s\n", what);
    failures++;
}

int sim_run_tour(const char * dir)
{
    out_dir = dir;
    mkdir(dir, 0755);                   /* fine if it already exists */
    sim_use_virtual_clock();
    lv_tick_set_cb(sim_virtual_tick);

    lv_display_t * display = lv_display_create(SCREEN_D, SCREEN_D);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, draw_buf, NULL, sizeof(draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);

    lv_indev_t * pointer = lv_indev_create();
    lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer, read_touch);
    lv_indev_set_display(pointer, display);

    sim_add_bezel();
    os_init();

    run(500);
    stats_reset();                      /* skip the first full paint */
    run(2000);
    shot("01-face", OS_APP_FACE);

    press(OS_BTN_UPPER, false);         /* upper button: app list */
    shot("02-apps", OS_APP_LAUNCHER);

    tap(227, 133);                      /* tap "Stopwatch" */
    shot("03-stopwatch-zero", OS_APP_STOPWATCH);

    press(OS_BTN_LOWER, false);         /* lower button: start */
    stats_reset();
    run(12000);
    tap(151, 343);                      /* tap "Lap" */
    run(4000);
    tap(151, 343);                      /* second lap */
    stats_reset();
    run(2000);
    shot("04-stopwatch-running", OS_APP_STOPWATCH);

    press(OS_BTN_LOWER, false);         /* stop */
    shot("05-stopwatch-paused", OS_APP_STOPWATCH);
    press(OS_BTN_LOWER, false);         /* resume */

    press(OS_BTN_UPPER, false);         /* home */
    shot("06-face-stopwatch", OS_APP_FACE);

    swipe(340, 90, 200);                /* swipe left on the face: app list */
    shot("07-swiped-to-apps", OS_APP_LAUNCHER);

    tap(227, 227);                      /* tap "Timer" */
    shot("08-timer-idle", OS_APP_TIMER);

    /* A swipe that starts on a button must navigate without pressing it. */
    uint32_t minutes = timer_set_ms();
    swipe(151, 400, 257);               /* starts on "-1 min" */
    expect(os_current_app() == OS_APP_LAUNCHER, "swipe on a button did not go back");
    expect(timer_set_ms() == minutes, "swipe also pressed the button");
    swipe(110, 360, 227);               /* starts on the "Timer" row */
    expect(os_current_app() == OS_APP_FACE, "swipe on a row did not go back");
    press(OS_BTN_UPPER, false);
    tap(227, 227);

    tap(303, 257);                      /* +1 min */
    tap(151, 257);                      /* -1 min */
    tap(303, 257);                      /* +1 min: 6 minutes */
    tap(227, 349);                      /* Start */
    stats_reset();
    run(61000);
    shot("09-timer-running", OS_APP_TIMER);

    swipe(110, 360, 190);               /* swipe right: back */
    shot("10-apps-live", OS_APP_LAUNCHER);

    press(OS_BTN_UPPER, false);
    shot("11-face-both", OS_APP_FACE);

    run(300000);                        /* let the timer run out */
    expect(os_alert_visible(), "timer alert did not appear");
    shot("12-timer-alert", OS_APP_FACE);
    tap(227, 317);                      /* Dismiss */
    expect(!os_alert_visible(), "Dismiss did not close the alert");

    press(OS_BTN_UPPER, false);
    tap(227, 321);                      /* tap "Settings" */
    shot("13-settings", OS_APP_SETTINGS);

    int brightness = os_settings()->brightness;
    tap(339, 181);                      /* brightness + */
    expect(os_settings()->brightness == brightness + 10, "brightness did not go up");
    tap(339, 279);                      /* 24-hour switch off */
    expect(!os_settings()->use_24h, "24-hour switch did not turn off");
    shot("14-settings-changed", OS_APP_SETTINGS);

    swipe(339, 440, 279);               /* swipe back, starting on the switch */
    expect(os_current_app() == OS_APP_LAUNCHER, "swipe on the switch did not go back");
    expect(!os_settings()->use_24h, "swipe also flipped the switch");
    tap(227, 321);

    press(OS_BTN_UPPER, false);
    stats_reset();
    run(1000);
    shot("15-face-12h", OS_APP_FACE);

    press(OS_BTN_LOWER, false);         /* face shortcut */
    press(OS_BTN_LOWER, true);          /* long press: reset */
    shot("16-stopwatch-reset", OS_APP_STOPWATCH);

    /* Catch a slide half way, and hammer navigation to shake out crashes. */
    os_back();
    run(80);
    shot("17-mid-slide", OS_APP_FACE);
    for(int i = 0; i < 200; i++) {
        os_open((os_app_t)(1 + i % (OS_APP_COUNT - 1)));
        run(FRAME_MS * (1 + i % 5));
        os_home();
        run(FRAME_MS * (i % 3));
    }
    run(600);
    shot("18-after-hammering", OS_APP_FACE);

    lv_mem_monitor_t mem;
    lv_mem_monitor(&mem);
    printf("UI heap: peak %u KB of %u KB, %u KB in use at the end\n",
           (unsigned)(mem.max_used / 1024), (unsigned)(mem.total_size / 1024),
           (unsigned)((mem.total_size - mem.free_size) / 1024));
    printf("%s (%d problem%s)\n", failures ? "TOUR FAILED" : "TOUR OK", failures,
           failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
