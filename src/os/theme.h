/*
 * Look of the OS. Colours follow cockpit-display convention, so each one means
 * something: cyan = you can change it, green = running, amber = paused or
 * needs attention, magenta = counting down to a target. The background is pure
 * black because unlit AMOLED pixels draw no power.
 */
#ifndef THEME_H
#define THEME_H

#include "lvgl.h"

#define SCREEN_D 454
#define SCREEN_R (SCREEN_D / 2)

#define C_BG            0x000000
#define C_INK           0xF2F5F7
#define C_DIM           0x9AA4AE
#define C_FAINT         0x3A434C
#define C_SURFACE       0x1B2127
#define C_PRESSED       0x303A44
#define C_SELECT        0x39D5FF
#define C_ACTIVE        0x4CE07A
#define C_CAUTION       0xFFB02E
#define C_TARGET        0xFF5CC8

LV_FONT_DECLARE(font_time_128)
LV_FONT_DECLARE(font_num_92)
LV_FONT_DECLARE(font_head_36)
LV_FONT_DECLARE(font_body_28)
LV_FONT_DECLARE(font_small_24)

/* A black, non-scrolling root screen. */
lv_obj_t * ui_screen(void);

/* A plain, invisible, non-scrolling container. */
lv_obj_t * ui_box(lv_obj_t * parent, int32_t w, int32_t h);

lv_obj_t * ui_label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text);

/* A pill button. `on_click` runs on a short tap. */
lv_obj_t * ui_button(lv_obj_t * parent, int32_t w, int32_t h, uint32_t bg, uint32_t fg,
                     const char * text, lv_event_cb_t on_click);

/* Change a button's colours and caption. */
void ui_button_set(lv_obj_t * button, uint32_t bg, uint32_t fg, const char * text);

/*
 * Set a label's text or colour only when it differs. LVGL redraws a widget on
 * every set, even to the same value, and redraws are what the watch pays for.
 */
void ui_set_text(lv_obj_t * label, const char * text);
void ui_set_color(lv_obj_t * label, uint32_t color);

#endif /* THEME_H */
