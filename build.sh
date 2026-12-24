#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"

mkdir -p build
g++ -std=c++17 -O2 -Wall src/main.cpp src/atspi_text.cpp src/overlay_ui.cpp src/kbd_x11.cpp -o build/global-highlighter \
    $(pkg-config --cflags --libs gtk+-3.0 atspi-2 x11 xtst) -lpthread

echo "Compilato: $(pwd)/build/global-highlighter"
