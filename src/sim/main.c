/*
 * Desktop simulator.
 *   mwos-sim               open a window (mouse = touch screen)
 *   mwos-sim --shots DIR   no window; drive the UI and save screenshots
 * Up or A is the watch's upper button, Down or S the lower one.
 */
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "os.h"
#include "sim.h"
#include "theme.h"

#define LONG_PRESS_MS 600

static struct {
    bool down;
    bool long_sent;
    bool short_pending;
    bool long_pending;
    uint32_t since;
} keys[2];

/* Only record key state here; act on it from the main loop. */
static int watch_keys(void * unused, SDL_Event * event)
{
    (void)unused;
    if(event->type != SDL_KEYDOWN && event->type != SDL_KEYUP) return 0;

    os_btn_t button;
    switch(event->key.keysym.sym) {
        case SDLK_UP:
        case SDLK_a:
            button = OS_BTN_UPPER;
            break;
        case SDLK_DOWN:
        case SDLK_s:
            button = OS_BTN_LOWER;
            break;
        default:
            return 0;
    }

    if(event->type == SDL_KEYDOWN) {
        if(!event->key.repeat) {
            keys[button].down = true;
            keys[button].long_sent = false;
            keys[button].since = SDL_GetTicks();
        }
    }
    else {
        if(keys[button].down && !keys[button].long_sent) {
            /* Judge by duration: the loop may not have seen the hold yet. */
            if(SDL_GetTicks() - keys[button].since >= LONG_PRESS_MS) {
                keys[button].long_pending = true;
            }
            else {
                keys[button].short_pending = true;
            }
        }
        keys[button].down = false;
    }
    return 0;
}

static void service_buttons(void)
{
    for(int i = 0; i < 2; i++) {
        if(keys[i].down && !keys[i].long_sent && SDL_GetTicks() - keys[i].since >= LONG_PRESS_MS) {
            keys[i].long_sent = true;
            os_button((os_btn_t)i, true);
        }
        if(keys[i].short_pending) {
            keys[i].short_pending = false;
            os_button((os_btn_t)i, false);
        }
        if(keys[i].long_pending) {
            keys[i].long_pending = false;
            os_button((os_btn_t)i, true);
        }
    }
}

int main(int argc, char ** argv)
{
    lv_init();
    if(argc == 3 && strcmp(argv[1], "--shots") == 0) return sim_run_tour(argv[2]);

    lv_display_t * display = lv_sdl_window_create(SCREEN_D, SCREEN_D);
    if(!display) {
        fprintf(stderr, "Could not open a window: %s\n"
                "With no screen (SSH, a server), run: mwos-sim --shots shots\n", SDL_GetError());
        return 1;
    }
    lv_sdl_window_set_title(display, "MagicWatch OS simulator (demo data)");
    lv_sdl_mouse_create();
    SDL_AddEventWatch(watch_keys, NULL);

    sim_add_bezel();
    os_init();

    for(;;) {   /* closing the window exits the process */
        uint32_t wait = lv_timer_handler();
        service_buttons();
        SDL_Delay(wait < 5 ? wait : 5);
    }
}
