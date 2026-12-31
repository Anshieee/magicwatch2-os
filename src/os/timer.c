#include <stdio.h>

#include "apps.h"
#include "theme.h"

#define MINUTE_MS 60000u
#define MIN_MINUTES 1
#define MAX_MINUTES 99
#define RING_STEPS 3600

typedef enum { IDLE, RUNNING, PAUSED } state_t;

static struct {
    state_t state;
    uint32_t set_ms;     /* chosen duration */
    uint32_t banked_ms;  /* time left when last started or paused */
    uint32_t started;    /* tick when last started */
} tm_ = { .state = IDLE, .set_ms = 5 * MINUTE_MS };

typedef struct {
    lv_timer_t * timer;
    lv_obj_t * ring;
    lv_obj_t * time;
    lv_obj_t * minus;
    lv_obj_t * plus;
    lv_obj_t * start;
    lv_obj_t * reset;
    lv_obj_t * pause;
    state_t shown;       /* state the buttons currently reflect */
} view_t;

bool timer_running(void) { return tm_.state == RUNNING; }
bool timer_paused(void) { return tm_.state == PAUSED; }
uint32_t timer_set_ms(void) { return tm_.set_ms; }

uint32_t timer_remaining_ms(void)
{
    if(tm_.state == IDLE) return tm_.set_ms;
    if(tm_.state == PAUSED) return tm_.banked_ms;
    uint32_t used = lv_tick_elaps(tm_.started);
    return used < tm_.banked_ms ? tm_.banked_ms - used : 0;
}

bool timer_take_expired(void)
{
    if(tm_.state != RUNNING || timer_remaining_ms() > 0) return false;
    tm_.state = IDLE;
    return true;
}

static void start_or_pause(void)
{
    if(tm_.state == RUNNING) {
        tm_.banked_ms = timer_remaining_ms();
        tm_.state = PAUSED;
    }
    else {
        if(tm_.state == IDLE) tm_.banked_ms = tm_.set_ms;
        tm_.started = lv_tick_get();
        tm_.state = RUNNING;
    }
}

static void adjust(int minutes)
{
    if(tm_.state != IDLE) return;
    int value = (int)(tm_.set_ms / MINUTE_MS) + minutes;
    if(value < MIN_MINUTES) value = MIN_MINUTES;
    if(value > MAX_MINUTES) value = MAX_MINUTES;
    tm_.set_ms = (uint32_t)value * MINUTE_MS;
}

/* Show the controls that fit the state. */
static void update_controls(view_t * view)
{
    bool idle = tm_.state == IDLE;
    lv_obj_set_hidden(view->minus, !idle);
    lv_obj_set_hidden(view->plus, !idle);
    lv_obj_set_hidden(view->start, !idle);
    lv_obj_set_hidden(view->reset, idle);
    lv_obj_set_hidden(view->pause, idle);
    lv_obj_set_hidden(view->ring, idle);

    bool paused = tm_.state == PAUSED;
    ui_button_set(view->pause, paused ? C_ACTIVE : C_CAUTION, C_BG,
                  paused ? "Resume" : "Pause");
    lv_obj_set_style_arc_color(view->ring, lv_color_hex(paused ? C_CAUTION : C_TARGET),
                               LV_PART_INDICATOR);
    ui_set_color(view->time, idle ? C_SELECT : (paused ? C_CAUTION : C_INK));
    view->shown = tm_.state;
}

static void refresh(view_t * view)
{
    if(view->shown != tm_.state) update_controls(view);

    uint32_t left = timer_remaining_ms();
    uint32_t seconds = (left + 999) / 1000;  /* show 00:01 until it is over */
    char text[16];
    snprintf(text, sizeof(text), "%02u:%02u",
             (unsigned)(seconds / 60), (unsigned)(seconds % 60));
    ui_set_text(view->time, text);
    lv_arc_set_value(view->ring, (int32_t)((uint64_t)left * RING_STEPS / tm_.set_ms));
}

static view_t * view_of(lv_event_t * e)
{
    return lv_obj_get_user_data(lv_obj_get_screen(lv_event_get_target(e)));
}

static void on_minus(lv_event_t * e) { adjust(-1); refresh(view_of(e)); }
static void on_plus(lv_event_t * e)  { adjust(1);  refresh(view_of(e)); }
static void on_start(lv_event_t * e) { start_or_pause(); refresh(view_of(e)); }
static void on_reset(lv_event_t * e) { tm_.state = IDLE; refresh(view_of(e)); }

static void on_tick(lv_timer_t * t)
{
    refresh(lv_timer_get_user_data(t));
}

static void on_delete(lv_event_t * e)
{
    view_t * view = lv_event_get_user_data(e);
    lv_timer_delete(view->timer);
    lv_free(view);
}

static lv_obj_t * make_ring(lv_obj_t * screen)
{
    lv_obj_t * ring = lv_arc_create(screen);
    lv_obj_set_size(ring, 436, 436);
    lv_obj_center(ring);
    lv_obj_set_clickable(ring, false);
    lv_arc_set_rotation(ring, 270);
    lv_arc_set_bg_angles(ring, 0, 360);
    lv_arc_set_range(ring, 0, RING_STEPS);
    lv_obj_set_style_arc_width(ring, 10, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ring, 10, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ring, lv_color_hex(C_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(ring, true, LV_PART_INDICATOR);
    lv_obj_set_style_opa(ring, LV_OPA_TRANSP, LV_PART_KNOB);
    return ring;
}

static lv_obj_t * create(void)
{
    view_t * view = lv_malloc_zeroed(sizeof(*view));
    LV_ASSERT_MALLOC(view);

    lv_obj_t * screen = ui_screen();
    lv_obj_set_user_data(screen, view);
    lv_obj_add_event_cb(screen, on_delete, LV_EVENT_DELETE, view);

    view->ring = make_ring(screen);

    lv_obj_t * title = ui_label(screen, &font_body_28, C_DIM, "Timer");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -150);

    view->time = ui_label(screen, &font_num_92, C_SELECT, "");
    lv_obj_align(view->time, LV_ALIGN_CENTER, 0, -64);

    view->minus = ui_button(screen, 140, 72, C_SURFACE, C_SELECT, "\xE2\x88\x92" "1 min", on_minus);
    lv_obj_align(view->minus, LV_ALIGN_CENTER, -76, 30);
    lv_obj_add_event_cb(view->minus, on_minus, LV_EVENT_LONG_PRESSED_REPEAT, NULL);
    view->plus = ui_button(screen, 140, 72, C_SURFACE, C_SELECT, "+1 min", on_plus);
    lv_obj_align(view->plus, LV_ALIGN_CENTER, 76, 30);
    lv_obj_add_event_cb(view->plus, on_plus, LV_EVENT_LONG_PRESSED_REPEAT, NULL);

    view->start = ui_button(screen, 200, 80, C_ACTIVE, C_BG, "Start", on_start);
    lv_obj_align(view->start, LV_ALIGN_CENTER, 0, 122);

    view->reset = ui_button(screen, 140, 80, C_SURFACE, C_INK, "Reset", on_reset);
    lv_obj_align(view->reset, LV_ALIGN_CENTER, -76, 80);
    view->pause = ui_button(screen, 140, 80, C_CAUTION, C_BG, "Pause", on_start);
    lv_obj_align(view->pause, LV_ALIGN_CENTER, 76, 80);

    view->timer = lv_timer_create(on_tick, 100, view);
    update_controls(view);
    refresh(view);
    return screen;
}

static void lower_button(lv_obj_t * screen, bool long_press)
{
    if(long_press) tm_.state = IDLE;
    else start_or_pause();
    refresh(lv_obj_get_user_data(screen));
}

const os_app_desc_t app_timer = { .create = create, .lower_button = lower_button };
