/* Internal: the app table and the state apps share with each other. */
#ifndef APPS_H
#define APPS_H

#include "os.h"

typedef struct {
    /* Build and return a new screen. It is deleted when the user leaves. */
    lv_obj_t * (*create)(void);
    /* Lower button on this screen. May be NULL. */
    void (*lower_button)(lv_obj_t * screen, bool long_press);
} os_app_desc_t;

extern const os_app_desc_t app_face;
extern const os_app_desc_t app_launcher;
extern const os_app_desc_t app_stopwatch;
extern const os_app_desc_t app_timer;
extern const os_app_desc_t app_settings;

/* Stopwatch state outlives its screen. */
bool     stopwatch_running(void);
uint32_t stopwatch_elapsed_ms(void);

/* Timer state outlives its screen. */
bool     timer_running(void);
bool     timer_paused(void);
uint32_t timer_remaining_ms(void);
uint32_t timer_set_ms(void);
bool     timer_take_expired(void);  /* true once, when the countdown ends */

#endif /* APPS_H */
