/* App list. Each row shows what that app is doing right now. */
#include <stdint.h>
#include <stdio.h>

#include "apps.h"
#include "theme.h"

#define ROWS 3
#define ROW_W 330
#define ROW_H 82
#define ROW_STEP 94
#define STATUS_MS 200

typedef struct {
    lv_timer_t * timer;
    lv_obj_t * status[ROWS];
} launcher_t;

static const struct {
    const char * name;
    os_app_t app;
} ENTRIES[ROWS] = {
    { "Stopwatch", OS_APP_STOPWATCH },
    { "Timer",     OS_APP_TIMER },
    { "Settings",  OS_APP_SETTINGS },
};

static void set_status(lv_obj_t * label, uint32_t color, const char * text)
{
    ui_set_text(label, text);
    ui_set_color(label, color);
}

static void refresh(launcher_t * view)
{
    char text[32];

    uint32_t elapsed = stopwatch_elapsed_ms() / 1000;
    if(stopwatch_running() || stopwatch_elapsed_ms() > 0) {
        snprintf(text, sizeof(text), "%02u:%02u %s", (unsigned)(elapsed / 60),
                 (unsigned)(elapsed % 60), stopwatch_running() ? "running" : "paused");
        set_status(view->status[0], stopwatch_running() ? C_ACTIVE : C_CAUTION, text);
    }
    else {
        set_status(view->status[0], C_DIM, "Ready");
    }

    uint32_t left = (timer_remaining_ms() + 999) / 1000;
    if(timer_running() || timer_paused()) {
        snprintf(text, sizeof(text), "%02u:%02u %s", (unsigned)(left / 60),
                 (unsigned)(left % 60), timer_running() ? "left" : "paused");
        set_status(view->status[1], timer_running() ? C_TARGET : C_CAUTION, text);
    }
    else {
        snprintf(text, sizeof(text), "%u min", (unsigned)(timer_set_ms() / 60000));
        set_status(view->status[1], C_SELECT, text);
    }

    snprintf(text, sizeof(text), "Brightness %d%%", os_settings()->brightness);
    set_status(view->status[2], C_DIM, text);
}

static void on_tick(lv_timer_t * t)
{
    refresh(lv_timer_get_user_data(t));
}

static void on_row(lv_event_t * e)
{
    os_open((os_app_t)(uintptr_t)lv_event_get_user_data(e));
}

static void on_delete(lv_event_t * e)
{
    launcher_t * view = lv_event_get_user_data(e);
    lv_timer_delete(view->timer);
    lv_free(view);
}

static lv_obj_t * create(void)
{
    launcher_t * view = lv_malloc_zeroed(sizeof(*view));
    LV_ASSERT_MALLOC(view);

    lv_obj_t * screen = ui_screen();
    lv_obj_add_event_cb(screen, on_delete, LV_EVENT_DELETE, view);

    for(int i = 0; i < ROWS; i++) {
        lv_obj_t * row = ui_box(screen, ROW_W, ROW_H);
        lv_obj_set_clickable(row, true);
        lv_obj_align(row, LV_ALIGN_CENTER, 0, (i - 1) * ROW_STEP);
        lv_obj_set_style_radius(row, ROW_H / 2, 0);
        lv_obj_set_style_bg_color(row, lv_color_hex(C_SURFACE), 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(row, lv_color_hex(C_PRESSED), LV_STATE_PRESSED);
        lv_obj_add_event_cb(row, on_row, LV_EVENT_SHORT_CLICKED,
                            (void *)(uintptr_t)ENTRIES[i].app);

        lv_obj_t * name = ui_label(row, &font_head_36, C_INK, ENTRIES[i].name);
        lv_obj_align(name, LV_ALIGN_TOP_LEFT, 36, 4);
        view->status[i] = ui_label(row, &font_small_24, C_DIM, "");
        lv_obj_align(view->status[i], LV_ALIGN_TOP_LEFT, 36, 47);
    }

    view->timer = lv_timer_create(on_tick, STATUS_MS, view);
    refresh(view);
    return screen;
}

const os_app_desc_t app_launcher = { .create = create };
