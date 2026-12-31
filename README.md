# Custom OS for the Honor MagicWatch 2 (MNS-B39, 46 mm)

Version 1 of a watch interface: watch face, app list, stopwatch, timer and settings.

**It runs in a simulator on a PC. It cannot be installed on the watch yet.** There are
no hardware drivers, and we do not know whether the chip can be reprogrammed. The next
step is in [docs/HARDWARE.md](docs/HARDWARE.md).

![Screens](docs/screens.png)

## Run it

Needs GCC or Clang, CMake, Ninja and SDL2.

```sh
# Only if third_party/lvgl is missing:
git clone --depth 1 --branch v9.6.1 https://github.com/lvgl/lvgl.git third_party/lvgl

cmake -S . -B build -G Ninja
cmake --build build
./build/mwos-sim
```

## Controls

The mouse is the touch screen.

| Input | Watch face | Elsewhere |
|---|---|---|
| Upper button (Up or A) | Open the app list | Return to the watch face |
| Lower button (Down or S) | Open the stopwatch | Stopwatch and timer: start or pause |
| Hold lower button | | Stopwatch and timer: reset |
| Swipe right | | Go back one screen |
| Swipe left | Open the app list | |

When a timer ends, any button or **Dismiss** closes the alert. "Vibration" is printed to
the terminal.

## Colours

Cyan means you can change it, green means running, amber means paused or needs
attention, magenta means counting down. The background is black because unlit AMOLED
pixels draw no power.

## What is not real

- Heart rate, steps and battery are invented values.
- Settings are forgotten when the program closes.
- There are no notifications, phone connection or health tracking.

## Layout

| Path | Contents |
|---|---|
| `src/os/` | The OS. No PC-specific code; this is the part that would move to the watch. |
| `src/platform/platform.h` | The functions a watch port must implement. |
| `src/sim/` | PC window, fake sensors and the screenshot tour. |
| `lv_conf.h` | Graphics library settings. |
| `assets/fonts/` | B612 font (SIL Open Font License) and the script that converts it. |
| `third_party/lvgl/` | LVGL 9.6.1 graphics library (MIT licence). |

## Screenshot tour

```sh
mkdir -p build/shots
./build/mwos-sim --shots build/shots
```

This drives every screen with scripted taps, swipes and button presses, checks that it
lands where expected, and saves PPM images. It also prints how many pixels each step
redrew per frame.

## Speed

These are redraw sizes from the simulator. They are **not** frame rates measured on the
watch. A 120 MHz processor has 2,000,000 cycles per frame at 60 fps.

| Situation | Pixels redrawn per frame | Cycles available per pixel |
|---|---|---|
| Watch face, seconds dot moving (the frame where the minute changes is larger) | under 8,000 | over 250 |
| Stopwatch or timer running | under 34,000 | over 50 |
| Sliding between screens (whole screen) | 206,116 | about 10 |

The first two leave plenty of room. The slide animation is the likely problem on real
hardware, and may need to be shortened or removed (`SLIDE_MS` in `src/os/os.c`).

The seconds dot moves about 22 pixels a second, so it visibly changes about 22 times a
second even though the screen can refresh at 60 Hz.
