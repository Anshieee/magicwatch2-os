/*
 * Watch face. The seconds are a small dot running around the minute track, so
 * a normal frame redraws only a few hundred pixels.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "apps.h"
#include "platform.h"
#include "theme.h"

#define DEG_TO_RAD 0.017453292f
#define TICK_OUTER 221
#define MARKER_ORBIT 214
#define MARKER_D 16
#define LOW_BATTERY 20

typedef struct {
    lv_timer_t * timer;
    lv_obj_t * marker;
    lv_obj_t * date;
    lv_obj_t * time;
    lv_obj_t * ampm;
    lv_obj_t * status_timer;
    lv_obj_t * status_stopwatch;
    lv_obj_t * bpm;
    lv_obj_t * steps;
    lv_obj_t * battery;
    int32_t marker_x, marker_y;
} face_t;

static const char * const WEEKDAYS[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char * const MONTHS[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

static void draw_rim(lv_event_t * e)
{
    lv_layer_t * layer = lv_event_get_layer(e);
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target(e), &area);
    float cx = area.x1 + SCREEN_R;
    float cy = area.y1 + SCREEN_R;

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.round_start = 1;
    line.round_end = 1;

    for(int i = 0; i < 60; i++) {
        bool five = (i % 5) == 0;
        float angle = (i * 6 - 90) * DEG_TO_RAD;
        float inner = five ? 205 : 214;
        line.width = five ? 4 : 2;
        line.color = lv_color_hex(five ? C_DIM : C_FAINT);
        line.p1.x = (lv_value_precise_t)lroundf(cx + cosf(angle) * inner);
        line.p1.y = (lv_value_precise_t)lroundf(cy + sinf(angle) * inner);
        line.p2.x = (lv_value_precise_t)lroundf(cx + cosf(angle) * TICK_OUTER);
        line.p2.y = (lv_value_precise_t)lroundf(cy + sinf(angle) * TICK_OUTER);
        lv_draw_line(layer, &line);
    }
}

static void set_status(lv_obj_t * label, const char * name, bool shown, bool running,
                       uint32_t running_color, uint32_t seconds)
{
    if(lv_obj_is_hidden(label) == shown) lv_obj_set_hidden(label, !shown);
    if(!shown) return;

    char text[32];
    snprintf(text, sizeof(text), "%s %02u:%02u", name,
             (unsigned)(seconds / 60), (unsigned)(seconds % 60));
    ui_set_text(label, text);
    ui_set_color(label, running ? running_color : C_CAUTION);
}

static void refresh(face_t * face)
{
    plat_time_t now;
    plat_get_time(&now);
    char text[32];

    float angle = ((now.second + now.millisecond / 1000.0f) * 6 - 90) * DEG_TO_RAD;
    int32_t x = (int32_t)lroundf(SCREEN_R + cosf(angle) * MARKER_ORBIT) - MARKER_D / 2;
    int32_t y = (int32_t)lroundf(SCREEN_R + sinf(angle) * MARKER_ORBIT) - MARKER_D / 2;
    if(x != face->marker_x || y != face->marker_y) {
        face->marker_x = x;
        face->marker_y = y;
        lv_obj_set_pos(face->marker, x, y);
    }

    snprintf(text, sizeof(text), "%s %d %s",
             WEEKDAYS[now.weekday], now.day, MONTHS[now.month - 1]);
    ui_set_text(face->date, text);

    const char * half = "";
    if(os_settings()->use_24h) {
        snprintf(text, sizeof(text), "%02d:%02d", now.hour, now.minute);
    }
    else {
        int hour = now.hour % 12 ? now.hour % 12 : 12;
        snprintf(text, sizeof(text), "%d:%02d", hour, now.minute);
        half = now.hour < 12 ? "am" : "pm";
    }
    if(strcmp(lv_label_get_text(face->time), text) != 0) {
        lv_label_set_text(face->time, text);
        lv_label_set_text(face->ampm, half);
        /* The time's width varies in 12-hour mode; keep am/pm on its corner. */
        lv_obj_update_layout(face->time);
        lv_obj_align_to(face->ampm, face->time, LV_ALIGN_OUT_TOP_RIGHT, -4, 2);
    }

    set_status(face->status_timer, "Timer", timer_running() || timer_paused(),
               timer_running(), C_TARGET, (timer_remaining_ms() + 999) / 1000);
    uint32_t elapsed = stopwatch_elapsed_ms();
    set_status(face->status_stopwatch, "Stopwatch", stopwatch_running() || elapsed > 0,
               stopwatch_running(), C_ACTIVE, elapsed / 1000);

    int bpm = plat_heart_rate_bpm();
    if(bpm < 0) snprintf(text, sizeof(text), "--");
    else snprintf(text, sizeof(text), "%d", bpm);
    ui_set_text(face->bpm, text);

    int steps = plat_step_count();
    if(steps >= 1000) snprintf(text, sizeof(text), "%d,%03d", steps / 1000, steps % 1000);
    else snprintf(text, sizeof(text), "%d", steps);
    ui_set_text(face->steps, text);

    int battery = plat_battery_percent();
    snprintf(text, sizeof(text), "%d%% battery", battery);
    ui_set_text(face->battery, text);
    ui_set_color(face->battery, battery <= LOW_BATTERY ? C_CAUTION : C_DIM);
}

static void on_tick(lv_timer_t * t)
{
    refresh(lv_timer_get_user_data(t));
}

static void on_delete(lv_event_t * e)
{
    face_t * face = lv_event_get_user_data(e);
    lv_timer_delete(face->timer);
    lv_free(face);
}

/* One reading with its unit underneath. Returns the value label. */
static lv_obj_t * reading(lv_obj_t * screen, int32_t x, const char * unit)
{
    lv_obj_t * value = ui_label(screen, &font_head_36, C_INK, "");
    lv_obj_align(value, LV_ALIGN_CENTER, x, 112);
    lv_obj_t * caption = ui_label(screen, &font_small_24, C_DIM, unit);
    lv_obj_align(caption, LV_ALIGN_CENTER, x, 146);
    return value;
}

static lv_obj_t * create(void)
{
    face_t * face = lv_malloc_zeroed(sizeof(*face));
    LV_ASSERT_MALLOC(face);

    lv_obj_t * screen = ui_screen();
    lv_obj_add_event_cb(screen, on_delete, LV_EVENT_DELETE, face);

    lv_obj_t * rim = ui_box(screen, SCREEN_D, SCREEN_D);
    lv_obj_add_event_cb(rim, draw_rim, LV_EVENT_DRAW_MAIN, NULL);

    face->date = ui_label(screen, &font_body_28, C_DIM, "");
    lv_obj_align(face->date, LV_ALIGN_CENTER, 0, -112);

    face->time = ui_label(screen, &font_time_128, C_INK, "");
    lv_obj_align(face->time, LV_ALIGN_CENTER, 0, -24);

    face->ampm = ui_label(screen, &font_small_24, C_DIM, "");

    lv_obj_t * status = ui_box(screen, 360, 32);
    lv_obj_align(status, LV_ALIGN_CENTER, 0, 64);
    lv_obj_set_flex_flow(status, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(status, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(status, 20, 0);
    face->status_timer = ui_label(status, &font_small_24, C_TARGET, "");
    face->status_stopwatch = ui_label(status, &font_small_24, C_ACTIVE, "");

    /* Two columns below: wide enough for a five-digit step count. */
    face->bpm = reading(screen, -72, "bpm");
    face->steps = reading(screen, 72, "steps");
    face->battery = ui_label(screen, &font_small_24, C_DIM, "");
    lv_obj_align(face->battery, LV_ALIGN_CENTER, 0, -154);

    face->marker = ui_box(screen, MARKER_D, MARKER_D);
    lv_obj_set_style_radius(face->marker, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(face->marker, lv_color_hex(C_ACTIVE), 0);
    lv_obj_set_style_bg_opa(face->marker, LV_OPA_COVER, 0);

    face->timer = lv_timer_create(on_tick, LV_DEF_REFR_PERIOD, face);
    refresh(face);
    return screen;
}

static void lower_button(lv_obj_t * screen, bool long_press)
{
    LV_UNUSED(screen);
    LV_UNUSED(long_press);
    os_open(OS_APP_STOPWATCH);   /* shortcut */
}

const os_app_desc_t app_face = { .create = create, .lower_button = lower_button };
