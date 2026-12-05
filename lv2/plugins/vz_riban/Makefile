#!/usr/bin/make -f
# VZ-riban - plugin Makefile (DPF)

NAME = vz_riban

FILES_DSP = Plugin.cpp
FILES_UI = UI.cpp X11Visible.cpp

# Native GUI with the Cairo backend (X11UI)
UI_TYPE = cairo

include ../../dpf/Makefile.plugins.mk

# The firmware's engine and tables (this repository): firmware/src/vz_engine.h, firmware/gen/vz_tables.h
BUILD_CXX_FLAGS += -I../../../firmware/src -I../../../firmware/gen -Wno-unused-function

# LV2 with DSP and UI in separate binaries (the DSP never loads GUI libraries)
TARGETS = lv2_sep

all: $(TARGETS)
