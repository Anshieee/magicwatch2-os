/* Navigation, hardware buttons, swipes, settings and the timer alert. */
#include "os.h"

#include "apps.h"
#include "platform.h"
#include "theme.h"

#define SLIDE_MS 180
#define STACK_MAX 4
#define ALERT_BUZZ_MS 1000
#define ALERT_BUZZ_MAX 30   /* then stay silent, to spare the battery */

static const os_app_desc_t * const APPS[OS_APP_COUNT] = {
    [OS_APP_FACE]      = &app_face,
    [OS_APP_LAUNCHER]  = &app_launcher,
    [OS_APP_STOPWATCH] = &app_stopwatch,
    [OS_APP_TIMER]     = &app_timer,
    [OS_APP_SETTINGS]  = &app_settings,
};

/* Where "back" goes. stack[0] is always the watch face. */
static os_app_t stack[STACK_MAX] = { OS_APP_FACE };
static int top;
static lv_obj_t * current_screen;

static lv_obj_t * alert;
static lv_timer_t * alert_buzz;
static int alert_buzzes;

static os_settings_t settings = { .brightness = 80, .use_24h = true };

os_settings_t * os_settings(void) { return &settings; }
os_app_t os_current_app(void) { return stack[top]; }
bool os_alert_visible(void) { return alert != NULL; }

static void on_gesture(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_indev_t * indev = lv_indev_active();
    lv_dir_t dir = lv_indev_get_gesture_dir(indev);

    if(dir == LV_DIR_RIGHT && top > 0) {
        lv_indev_wait_release(indev);   /* a swipe must not also click */
        os_back();
    }
    else if(dir == LV_DIR_LEFT && os_current_app() == OS_APP_FACE) {
        lv_indev_wait_release(indev);
        os_open(OS_APP_LAUNCHER);
    }
}

static void show(os_app_t app, lv_screen_load_anim_t anim, uint32_t time)
{
    lv_obj_t * screen = APPS[app]->create();
    lv_obj_add_event_cb(screen, on_gesture, LV_EVENT_GESTURE, NULL);
    current_screen = screen;
    lv_screen_load_anim(screen, anim, time, 0, true);
}

void os_open(os_app_t app)
{
    if(app == os_current_app()) return;
    if(top < STACK_MAX - 1) top++;
    stack[top] = app;
    show(app, LV_SCREEN_LOAD_ANIM_MOVE_LEFT, SLIDE_MS);
}

void os_back(void)
{
    if(top == 0) return;
    top--;
    show(stack[top], LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, SLIDE_MS);
}

void os_home(void)
{
    if(top == 0) return;
    top = 0;
    show(OS_APP_FACE, LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, SLIDE_MS);
}

/* ---- Timer alert: covers whatever is on screen ------------------------- */

static void alert_dismiss(void)
{
    if(!alert) return;
    lv_timer_delete(alert_buzz);
    lv_obj_delete_async(alert);
    alert_buzz = NULL;
    alert = NULL;
}

static void on_dismiss(lv_event_t * e)
{
    LV_UNUSED(e);
    alert_dismiss();
}

static void buzz(lv_timer_t * t)
{
    plat_vibrate(400);
    if(++alert_buzzes >= ALERT_BUZZ_MAX) lv_timer_pause(t);
}

static void alert_show(void)
{
    if(alert) return;

    alert = ui_box(lv_layer_top(), SCREEN_D, SCREEN_D);
    lv_obj_set_clickable(alert, true);               /* block the screen below */
    lv_obj_set_style_bg_color(alert, lv_color_hex(C_BG), 0);
    lv_obj_set_style_bg_opa(alert, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(alert, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(alert, lv_color_hex(C_CAUTION), 0);
    lv_obj_set_style_border_width(alert, 12, 0);

    lv_obj_t * title = ui_label(alert, &font_head_36, C_INK, "Time's up");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t * detail = ui_label(alert, &font_body_28, C_DIM, "");
    lv_label_set_text_fmt(detail, "%u min timer", (unsigned)(timer_set_ms() / 60000));
    lv_obj_align(detail, LV_ALIGN_CENTER, 0, -8);

    lv_obj_t * button = ui_button(alert, 220, 80, C_CAUTION, C_BG, "Dismiss", on_dismiss);
    lv_obj_align(button, LV_ALIGN_CENTER, 0, 90);

    alert_buzzes = 0;
    alert_buzz = lv_timer_create(buzz, ALERT_BUZZ_MS, NULL);
    buzz(alert_buzz);
}

static void watch_timer(lv_timer_t * t)
{
    LV_UNUSED(t);
    if(timer_take_expired()) alert_show();
}

/* ---- Hardware buttons --------------------------------------------------- */

void os_button(os_btn_t button, bool long_press)
{
    if(alert) {
        alert_dismiss();
        return;
    }
    if(button == OS_BTN_UPPER) {
        if(os_current_app() == OS_APP_FACE) os_open(OS_APP_LAUNCHER);
        else os_home();
        return;
    }
    const os_app_desc_t * app = APPS[os_current_app()];
    if(app->lower_button) app->lower_button(current_screen, long_press);
}

void os_init(void)
{
    plat_set_brightness(settings.brightness);
    lv_timer_create(watch_timer, 100, NULL);
    show(OS_APP_FACE, LV_SCREEN_LOAD_ANIM_NONE, 0);
}
