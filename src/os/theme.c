#include "theme.h"

#include <string.h>

lv_obj_t * ui_screen(void)
{
    lv_obj_t * screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_color(screen, lv_color_hex(C_BG), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(C_INK), 0);
    lv_obj_set_style_text_font(screen, &font_body_28, 0);
    return screen;
}

lv_obj_t * ui_box(lv_obj_t * parent, int32_t w, int32_t h)
{
    lv_obj_t * box = lv_obj_create(parent);
    lv_obj_set_size(box, w, h);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_clickable(box, false);
    return box;
}

lv_obj_t * ui_label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_label_set_text(label, text);
    return label;
}

lv_obj_t * ui_button(lv_obj_t * parent, int32_t w, int32_t h, uint32_t bg, uint32_t fg,
                     const char * text, lv_event_cb_t on_click)
{
    lv_obj_t * button = lv_obj_create(parent);
    lv_obj_set_size(button, w, h);
    lv_obj_set_scrollable(button, false);
    lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    /* Pressed: dim the fill. It works for any colour and needs no extra layer. */
    lv_obj_set_style_bg_opa(button, LV_OPA_60, LV_STATE_PRESSED);

    lv_obj_t * caption = ui_label(button, &font_body_28, fg, text);
    lv_obj_center(caption);
    lv_obj_set_style_bg_color(button, lv_color_hex(bg), 0);

    if(on_click) lv_obj_add_event_cb(button, on_click, LV_EVENT_SHORT_CLICKED, NULL);
    return button;
}

void ui_button_set(lv_obj_t * button, uint32_t bg, uint32_t fg, const char * text)
{
    lv_obj_t * caption = lv_obj_get_child(button, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(bg), 0);
    ui_set_color(caption, fg);
    ui_set_text(caption, text);
}

void ui_set_text(lv_obj_t * label, const char * text)
{
    if(strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

void ui_set_color(lv_obj_t * label, uint32_t color)
{
    lv_color_t wanted = lv_color_hex(color);
    if(!lv_color_eq(lv_obj_get_style_text_color(label, LV_PART_MAIN), wanted)) {
        lv_obj_set_style_text_color(label, wanted, 0);
    }
}
