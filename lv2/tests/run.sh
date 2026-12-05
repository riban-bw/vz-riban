#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# VZ-riban LV2 tests: the built bundle (make first) in an offline LV2 host, against the firmware's engine.
# Needs liblilv-dev. From lv2/: sh tests/run.sh
set -e
cd "$(dirname "$0")/.."
ROOT=..
mkdir -p build/tests
cc -O2 -Wno-unused-function -I$ROOT/firmware/src -I$ROOT/firmware/gen -o build/tests/vz_voice_render $ROOT/tools/voices/render.c
c++ -O2 -Wall -std=c++17 -o build/tests/lv2_test tests/lv2_test.cpp $(pkg-config --cflags --libs lilv-0)
LV2_PATH="$PWD/bin" build/tests/lv2_test build/tests/vz_voice_render $ROOT/assets/banks/VZ-riban-1.syx $ROOT/assets/banks/VZ-riban-2.syx
# the native GUI's view, drawn offline (look at it: build/tests/gui.png)
c++ -O1 -std=c++17 -Wall -Iplugins/vz_riban -Idpf/distrho -o build/tests/gui_shot tests/gui_shot.cpp $(pkg-config --cflags --libs cairo)
build/tests/gui_shot build/tests/gui.png && echo "ok    GUI drawn: build/tests/gui*.png"
