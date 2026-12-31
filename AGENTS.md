# AGENTS.md

Custom watch UI for the Honor MagicWatch 2 (MNS-B39, 454x454 round), written in C with
LVGL 9.6.1. It runs only in the SDL2 simulator.

## Verify

```sh
cmake -B build && cmake --build build --parallel 8
./build/mwos-sim --shots build/shots
```

A change is done when all of these hold:

- the build prints no warnings from `src/`;
- the tour ends with `TOUR OK (0 problems)`;
- for a visual change, you have opened the affected `build/shots/*.ppm` images
  (convert with `magick x.ppm x.png`) and they show no clipped or overlapping content.

`src/sim/tour.c` taps fixed screen coordinates. Moving a control means updating its
coordinates there in the same change.

The tour calls `os_button()` directly, so it does not cover keyboard handling in
`src/sim/main.c`. Run the window to check that.

## Rules for `src/os/`

- It must compile for a microcontroller: no SDL, POSIX or file access. Reach hardware
  only through `src/platform/platform.h`.
- Keep redraws small. LVGL redraws a widget on every setter call, even with an unchanged
  value, so update live widgets through `ui_set_text` and `ui_set_color`, and move objects
  only when their position changes.
- Per-screen objects and timers go in a `view_t` allocated in `create()` and freed on
  `LV_EVENT_DELETE`. The old screen is deleted after the slide ends, possibly after a new
  one exists, so file-level widget pointers get clobbered.
- State that must survive leaving a screen (stopwatch, timer) is file-level and exposed
  through `apps.h`.
- LVGL's theme is disabled. Style every widget explicitly.
- Use `lv_obj_set_hidden`, `lv_obj_set_clickable` and `lv_obj_set_scrollable`; the
  `lv_obj_add_flag` family is deprecated in this version.
- Colours carry meaning, defined in `theme.h`. Pick by meaning.
- The screen is a circle. Content near the top or bottom has much less width than 454 px.

## Fonts

The fonts hold only selected glyphs (`font_time_128` and `font_num_92` are digits and
punctuation). A missing glyph renders as nothing or a box. Add ranges in
`assets/fonts/generate.sh` and rerun it (needs Node.js).

## Adding an app

1. Add a value to `os_app_t` in `os.h`.
2. Write `src/os/<name>.c` exporting an `os_app_desc_t`, and declare it in `apps.h`.
3. Register it in `APPS` in `os.c`, `ENTRIES` in `launcher.c` (check the rows still fit),
   `CMakeLists.txt`, and the tour's name list and steps in `tour.c`.

## Hardware facts

- Likely main MCU: STM32L4R9ZI (Cortex-M4, 120 MHz, 640 KB SRAM), with the Kirin A1 as the
  Bluetooth chip. Source: a teardown of the Huawei Watch GT 2. Unconfirmed for MNS-B39.
- Board wiring, display controller and readout protection level are unknown. Describe the
  project as simulator-only until a build has run on a watch.
- Changing STM32 option bytes (RDP) can erase the factory firmware permanently. Any
  hardware step stays read-only unless the watch owner explicitly approves the write.

## Frame cost

The tour prints pixels redrawn per frame. A full-screen redraw (206,116 px) at 120 MHz and
60 fps leaves about 10 cycles per pixel, so treat large animated areas as expensive. The
face and running timers stay under 34,000 px.
