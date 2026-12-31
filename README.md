# MagicWatch 2 custom OS

A new interface for the Honor MagicWatch 2: watch face, stopwatch, timer and settings.
You can try it on your computer right now. No watch needed.

<p align="center">
  <img src="docs/demo.gif" width="360" alt="The watch OS running: watch face, app list, stopwatch, timer and settings">
</p>

> [!IMPORTANT]
> **You can't install this on a watch yet.** It runs as a simulator on your computer.
> Please don't try to flash it onto anything. See [Will it run on a real watch?](#will-it-run-on-a-real-watch)

## Try it

It takes three steps and a few minutes.

### 1. Install the tools

Pick your system and run the command in a terminal.

**Ubuntu, Debian, Linux Mint, Pop!_OS**

```sh
sudo apt update && sudo apt install git build-essential cmake libsdl2-dev
```

**Fedora**

```sh
sudo dnf install git gcc gcc-c++ make cmake SDL2-devel
```

**Arch, Manjaro, CachyOS**

```sh
sudo pacman -S --needed base-devel git cmake sdl2-compat
```

<details>
<summary><b>macOS</b> (not tested yet)</summary>

Install [Homebrew](https://brew.sh) if you don't have it, then:

```sh
xcode-select --install
brew install cmake sdl2
```

</details>

<details>
<summary><b>Windows</b> (not tested yet)</summary>

Use WSL, which runs Linux inside Windows. Open PowerShell as administrator and run:

```powershell
wsl --install
```

Restart your computer, open **Ubuntu** from the Start menu, and follow the Ubuntu
instructions above and everything below inside that window.

</details>

### 2. Download and build

```sh
git clone https://github.com/Anshieee/magicwatch2-os.git
cd magicwatch2-os
cmake -B build
cmake --build build --parallel 4
```

The `cmake -B build` step downloads the graphics library (about 110 MB), so give it a
moment. It only happens the first time.

### 3. Run it

```sh
./build/mwos-sim
```

A round watch screen opens. Click on it, and you're using it.

## Controls

![How to control the watch with keyboard and mouse](docs/controls.png)

## What's in it

![Nine screens from the watch OS](docs/screens.png)

- **Watch face** with time, date, battery, heart rate and steps. A green dot marks the seconds.
- **Stopwatch** with laps.
- **Timer** from 1 to 99 minutes, with an alert when it ends.
- **Settings** for brightness and 12 or 24-hour time.

A running stopwatch or timer keeps going when you leave it, and shows up on the watch face.

Colours always mean the same thing:

| Colour | Meaning |
|---|---|
| Cyan | You can change this |
| Green | Running |
| Amber | Paused, or needs your attention |
| Magenta | Counting down |

Heart rate, steps and battery are made-up numbers, because there's no watch behind them.
Settings reset when you close the window.

## If something goes wrong

| What you see | What to do |
|---|---|
| `SDL2 development files not found` | Run the install command in step 1 again, then `cmake -B build`. |
| `No CMAKE_CXX_COMPILER could be found` | You're missing the C++ compiler (`g++` or `gcc-c++`). Run step 1 again. |
| The download stops or fails | Check your connection, delete the `build` folder, then run both `cmake` commands again. |
| `cmake: command not found` | Step 1 didn't finish. Run it again and read its last few lines. |
| Your computer freezes while building | Build with `--parallel 2` instead. |
| `Could not open a window` | You're probably on a server or over SSH. See below. On Windows, run `wsl --update` in PowerShell. |
| Keys do nothing | Click the watch window first. |

**No screen?** This saves a picture of every screen, as `.ppm` image files, into a folder
called `shots`:

```sh
./build/mwos-sim --shots shots
```

Still stuck? [Open an issue](https://github.com/Anshieee/magicwatch2-os/issues) and paste
the command you ran and what it printed.

## How it works

Getting around:

```mermaid
flowchart LR
    Face["Watch face"] -- "upper button or swipe left" --> Apps["App list"]
    Face -- "lower button" --> Stopwatch
    Apps --> Stopwatch
    Apps --> Timer
    Apps --> Settings
```

The interface never talks to hardware directly. It asks for time, battery and so on through
a short list of functions, so the same code can sit on a simulator or a watch:

```mermaid
flowchart TB
    OS["Interface<br/>src/os"] --> LVGL["LVGL<br/>draws the pixels"]
    OS --> HAL["Hardware functions<br/>src/platform/platform.h"]
    HAL --> SIM["Your computer<br/>src/sim"]
    HAL -.-> WATCH["Real watch<br/>not written yet"]
```

| Folder or file | What's there |
|---|---|
| `src/os/` | The interface: one file per screen |
| `src/platform/` | The hardware functions |
| `src/sim/` | The window and the fake sensors |
| `assets/fonts/` | The font, and the script that converts it |
| `docs/` | Pictures and the hardware guide |
| `AGENTS.md` | Notes for coding agents |

## Will it run on a real watch?

Not yet, and it might never. Here is where things stand.

The main processor appears to be an STM32L4R9, a well-documented microcontroller. This
comes from a [teardown of the closely related Huawei Watch GT 2](https://www.techinsights.com/products/ddt-2001-803),
not of this exact model. Wear OS and Play Store apps are out of reach on this hardware.

Whether custom software can be installed depends on a lock set at the factory, which
nobody here has checked yet.

- [x] Build the interface in a simulator
- [ ] Check whether the chip is locked
- [ ] Work out how the screen, touch and buttons are wired
- [ ] Write the drivers
- [ ] Sensors and Bluetooth

**Own a MagicWatch 2 or Watch GT 2 and like taking things apart?** Photos of the circuit
board would help a lot. Read the [hardware guide](docs/HARDWARE.md) first, because opening
the watch can break it.

## Credits

- [LVGL](https://lvgl.io) graphics library (MIT licence)
- [B612](https://github.com/polarsys/b612) font, designed for aircraft cockpits ([SIL Open Font Licence](assets/fonts/OFL.txt))

## Licence

The code is under the [MIT licence](LICENSE), so you can use, change and share it. The B612
font, and the files in `src/os/fonts/` made from it, stay under the
[SIL Open Font Licence](assets/fonts/OFL.txt).

This is a hobby project and isn't affiliated with Honor or Huawei.
