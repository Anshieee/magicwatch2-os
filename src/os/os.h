/* Public interface of the watch OS: start it, feed it button presses. */
#ifndef OS_H
#define OS_H

#include <stdbool.h>
#include "lvgl.h"

typedef enum {
    OS_APP_FACE,
    OS_APP_LAUNCHER,
    OS_APP_STOPWATCH,
    OS_APP_TIMER,
    OS_APP_SETTINGS,
    OS_APP_COUNT
} os_app_t;

typedef enum {
    OS_BTN_UPPER,   /* app list from the face, otherwise back to the face */
    OS_BTN_LOWER    /* the current screen's main action */
} os_btn_t;

typedef struct {
    int  brightness;  /* 10-100 */
    bool use_24h;
} os_settings_t;

/* Call once, after LVGL has a display and an input device. */
void os_init(void);

void os_button(os_btn_t button, bool long_press);

void os_open(os_app_t app);
void os_back(void);
void os_home(void);

os_app_t os_current_app(void);
bool os_alert_visible(void);
os_settings_t * os_settings(void);

#endif /* OS_H */
