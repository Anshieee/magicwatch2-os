/* LVGL settings for the simulator. Only values that differ from LVGL's defaults. */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565
#define LV_DEF_REFR_PERIOD 16      /* ms between refreshes, about 60 Hz */
#define LV_MEM_SIZE (128 * 1024U)  /* UI heap; the STM32L4R9 has 640 KB of SRAM */

/* The OS styles every widget itself. */
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE 0
#define LV_USE_THEME_MONO 0

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#define LV_USE_SDL 1               /* simulator only */
/* Draw the window in software. Virtual machines, WSL and remote desktops often
 * have no GPU renderer, and asking for one makes the window fail to open. */
#define LV_SDL_ACCELERATED 0

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif /* LV_CONF_H */
