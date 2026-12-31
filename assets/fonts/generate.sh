#!/bin/sh
# Rebuild the bitmap fonts in src/os/fonts from the B612 TTF files.
# Needs Node.js. Run from anywhere: sh assets/fonts/generate.sh
set -eu
cd "$(dirname "$0")/../.."
OUT=src/os/fonts

conv() { # name, ttf, size, ranges
    npx -y lv_font_conv@1.5.3 --font "assets/fonts/$2" --size "$3" -r "$4" \
        --bpp 4 --no-compress --format lvgl --lv-include lvgl.h \
        --lv-font-name "$1" -o "$OUT/$1.c"
}

# Digits only for the two large sizes, to keep flash use small.
conv font_time_128 B612-Bold.ttf    128 0x20,0x30-0x3A
conv font_num_92   B612-Bold.ttf     92 0x20,0x2E,0x30-0x3A
conv font_head_36  B612-Bold.ttf     36 0x20-0x7E,0xB7,0x2212
conv font_body_28  B612-Regular.ttf  28 0x20-0x7E,0xB7,0x2212
conv font_small_24 B612-Regular.ttf  24 0x20-0x7E,0xB7,0x2212
