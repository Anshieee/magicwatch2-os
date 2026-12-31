#include <stdio.h>

#include "apps.h"
#include "theme.h"

#define LAPS_SHOWN 2

static struct {
    bool running;
    uint32_t started;           /* tick when last started */
    uint32_t banked;            /* time from earlier runs */
    uint32_t lap_mark;          /* elapsed time at the last lap */
    uint32_t lap_count;
    uint32_t laps[LAPS_SHOWN];  /* newest first */
} sw;

typedef struct {
    lv_timer_t * timer;
    lv_obj_t * main;
    lv_obj_t * fraction;
    lv_obj_t * laps[LAPS_SHOWN];
    lv_obj_t * left;   /* Lap / Reset */
    lv_obj_t * right;  /* Start / Stop */
} view_t;

bool stopwatch_running(void) { return sw.running; }

uint32_t stopwatch_elapsed_ms(void)
{
    return sw.banked + (sw.running ? lv_tick_elaps(sw.started) : 0);
}

static void toggle(void)
{
    if(sw.running) {
        sw.banked = stopwatch_elapsed_ms();
        sw.running = false;
    }
    else {
        sw.started = lv_tick_get();
        sw.running = true;
    }
}

static void reset(void)
{
    sw.running = false;
    sw.banked = 0;
    sw.lap_mark = 0;
    sw.lap_count = 0;
    for(int i = 0; i < LAPS_SHOWN; i++) sw.laps[i] = 0;
}

static void lap(void)
{
    uint32_t elapsed = stopwatch_elapsed_ms();
    for(int i = LAPS_SHOWN - 1; i > 0; i--) sw.laps[i] = sw.laps[i - 1];
    sw.laps[0] = elapsed - sw.lap_mark;
    sw.lap_mark = elapsed;
    sw.lap_count++;
}

static void refresh(view_t * view)
{
    uint32_t ms = stopwatch_elapsed_ms();
    uint32_t seconds = ms / 1000;
    char text[32];

    if(seconds < 3600) {
        snprintf(text, sizeof(text), "%02u:%02u",
                 (unsigned)(seconds / 60), (unsigned)(seconds % 60));
    }
    else {
        snprintf(text, sizeof(text), "%u:%02u:%02u", (unsigned)(seconds / 3600),
                 (unsigned)(seconds / 60 % 60), (unsigned)(seconds % 60));
    }
    ui_set_text(view->main, text);
    snprintf(text, sizeof(text), ".%02u", (unsigned)(ms / 10 % 100));
    ui_set_text(view->fraction, text);

    uint32_t color = sw.running ? C_ACTIVE : (ms > 0 ? C_CAUTION : C_INK);
    ui_set_color(view->main, color);
    ui_set_color(view->fraction, color);

    for(uint32_t i = 0; i < LAPS_SHOWN; i++) {
        if(i < sw.lap_count) {
            uint32_t t = sw.laps[i];
            snprintf(text, sizeof(text), "Lap %u   %02u:%02u.%02u",
                     (unsigned)(sw.lap_count - i), (unsigned)(t / 60000),
                     (unsigned)(t / 1000 % 60), (unsigned)(t / 10 % 100));
        }
        else {
            text[0] = '\0';
        }
        ui_set_text(view->laps[i], text);
    }
}

/* Button colours and captions only change on a state change. */
static void update_buttons(view_t * view)
{
    if(sw.running) {
        ui_button_set(view->left, C_SURFACE, C_INK, "Lap");
        ui_button_set(view->right, C_CAUTION, C_BG, "Stop");
    }
    else {
        bool has_time = stopwatch_elapsed_ms() > 0;
        ui_button_set(view->left, C_SURFACE, has_time ? C_INK : C_DIM, "Reset");
        ui_button_set(view->right, C_ACTIVE, C_BG, has_time ? "Resume" : "Start");
    }
}

static void changed(view_t * view)
{
    update_buttons(view);
    refresh(view);
}

static void on_left(lv_event_t * e)
{
    view_t * view = lv_obj_get_user_data(lv_obj_get_screen(lv_event_get_target(e)));
    if(sw.running) lap();
    else reset();
    changed(view);
}

static void on_right(lv_event_t * e)
{
    view_t * view = lv_obj_get_user_data(lv_obj_get_screen(lv_event_get_target(e)));
    toggle();
    changed(view);
}

static void on_tick(lv_timer_t * t)
{
    if(sw.running) refresh(lv_timer_get_user_data(t));
}

static void on_delete(lv_event_t * e)
{
    view_t * view = lv_event_get_user_data(e);
    lv_timer_delete(view->timer);
    lv_free(view);
}

static lv_obj_t * create(void)
{
    view_t * view = lv_malloc_zeroed(sizeof(*view));
    LV_ASSERT_MALLOC(view);

    lv_obj_t * screen = ui_screen();
    lv_obj_set_user_data(screen, view);
    lv_obj_add_event_cb(screen, on_delete, LV_EVENT_DELETE, view);

    lv_obj_t * title = ui_label(screen, &font_body_28, C_DIM, "Stopwatch");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -166);

    lv_obj_t * time = ui_box(screen, 440, 80);
    lv_obj_align(time, LV_ALIGN_CENTER, 0, -68);
    lv_obj_set_flex_flow(time, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(time, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    view->main = ui_label(time, &font_num_92, C_INK, "");
    view->fraction = ui_label(time, &font_head_36, C_INK, "");
    lv_obj_set_style_translate_y(view->fraction, 7, 0);  /* share the baseline */

    for(int i = 0; i < LAPS_SHOWN; i++) {
        view->laps[i] = ui_label(screen, &font_small_24, C_DIM, "");
        lv_obj_align(view->laps[i], LV_ALIGN_CENTER, 0, 6 + i * 34);
    }

    view->left = ui_button(screen, 140, 80, C_SURFACE, C_INK, "", on_left);
    lv_obj_align(view->left, LV_ALIGN_CENTER, -76, 116);
    view->right = ui_button(screen, 140, 80, C_ACTIVE, C_BG, "", on_right);
    lv_obj_align(view->right, LV_ALIGN_CENTER, 76, 116);

    view->timer = lv_timer_create(on_tick, LV_DEF_REFR_PERIOD, view);
    changed(view);
    return screen;
}

static void lower_button(lv_obj_t * screen, bool long_press)
{
    view_t * view = lv_obj_get_user_data(screen);
    if(long_press) reset();
    else toggle();
    changed(view);
}

const os_app_desc_t app_stopwatch = { .create = create, .lower_button = lower_button };
