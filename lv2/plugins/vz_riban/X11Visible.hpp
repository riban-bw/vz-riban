/*
 * VZ-riban - is the GUI's window on screen? (see X11Visible.cpp)
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <cstdint>

// window: the native window (X11 Window id). display: a connection kept by the caller (opened on the first call).
// True when the window is viewable, or when that can't be known.
bool vzWindowViewable(void** display, uintptr_t window);
void vzCloseDisplay(void* display);
