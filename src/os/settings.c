#include "apps.h"
#include "platform.h"
#include "theme.h"

#define BRIGHTNESS_STEP 10
#define BRIGHTNESS_MIN 10
#define BRIGHTNESS_MAX 100

static void show_brightness(lv_obj_t * label)
{
    lv_label_set_text_fmt(label, "%d%%", os_settings()->brightness);
}

static void change_brightness(lv_event_t * e, int delta)
{
    int value = os_settings()->brightness + delta;
    if(value < BRIGHTNESS_MIN) value = BRIGHTNESS_MIN;
    if(value > BRIGHTNESS_MAX) value = BRIGHTNESS_MAX;
    os_settings()->brightness = value;
    plat_set_brightness(value);
    show_brightness(lv_event_get_user_data(e));
}

static void on_dimmer(lv_event_t * e)   { change_brightness(e, -BRIGHTNESS_STEP); }
static void on_brighter(lv_event_t * e) { change_brightness(e, BRIGHTNESS_STEP); }

static void on_clock_format(lv_event_t * e)
{
    os_settings()->use_24h = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
}

static lv_obj_t * make_switch(lv_obj_t * parent, bool on)
{
    lv_obj_t * toggle = lv_switch_create(parent);
    lv_obj_set_size(toggle, 100, 56);
    lv_obj_set_style_radius(toggle, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(toggle, lv_color_hex(C_FAINT), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(toggle, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(toggle, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(toggle, lv_color_hex(C_SELECT),
                              LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(toggle, LV_OPA_COVER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_radius(toggle, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_bg_color(toggle, lv_color_hex(C_INK), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(toggle, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_pad_all(toggle, -6, LV_PART_KNOB);
    if(on) lv_obj_add_state(toggle, LV_STATE_CHECKED);
    return toggle;
}

static lv_obj_t * create(void)
{
    lv_obj_t * screen = ui_screen();

    lv_obj_t * title = ui_label(screen, &font_body_28, C_DIM, "Settings");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -166);

    lv_obj_t * caption = ui_label(screen, &font_body_28, C_INK, "Brightness");
    lv_obj_align(caption, LV_ALIGN_CENTER, 0, -110);

    lv_obj_t * value = ui_label(screen, &font_head_36, C_SELECT, "");
    lv_obj_align(value, LV_ALIGN_CENTER, 0, -46);
    show_brightness(value);

    lv_obj_t * dimmer = ui_button(screen, 80, 80, C_SURFACE, C_SELECT, "\xE2\x88\x92", NULL);
    lv_obj_align(dimmer, LV_ALIGN_CENTER, -112, -46);
    lv_obj_add_event_cb(dimmer, on_dimmer, LV_EVENT_SHORT_CLICKED, value);
    lv_obj_t * brighter = ui_button(screen, 80, 80, C_SURFACE, C_SELECT, "+", NULL);
    lv_obj_align(brighter, LV_ALIGN_CENTER, 112, -46);
    lv_obj_add_event_cb(brighter, on_brighter, LV_EVENT_SHORT_CLICKED, value);
    lv_obj_set_style_text_font(lv_obj_get_child(dimmer, 0), &font_head_36, 0);
    lv_obj_set_style_text_font(lv_obj_get_child(brighter, 0), &font_head_36, 0);

    lv_obj_t * format = ui_label(screen, &font_body_28, C_INK, "24-hour time");
    lv_obj_align(format, LV_ALIGN_CENTER, -60, 52);
    lv_obj_t * toggle = make_switch(screen, os_settings()->use_24h);
    lv_obj_align(toggle, LV_ALIGN_CENTER, 112, 52);
    lv_obj_add_event_cb(toggle, on_clock_format, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t * about = ui_label(screen, &font_small_24, C_DIM, "MNS-B39 \xC2\xB7 demo data");
    lv_obj_align(about, LV_ALIGN_CENTER, 0, 132);

    return screen;
}

const os_app_desc_t app_settings = { .create = create };
