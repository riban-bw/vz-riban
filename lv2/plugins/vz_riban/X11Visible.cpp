/*
 * VZ-riban - is the GUI's window on screen? (X11; kept out of UI.cpp, whose DPF names Xlib's macros would clash with)
 *
 * A host may keep a plugin's window unmapped, or embedded in a window it has not shown (zynthian runs the GUI in
 * jalv.gtk3 and shows it only on demand): drawing there costs the plugin and the X server and is never seen. The GUI
 * asks this a few times a second and draws only when the window is viewable (mapped, and every parent mapped too).
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#include "X11Visible.hpp"

#ifdef HAVE_X11
#include <X11/Xlib.h>

bool vzWindowViewable(void** const display, const uintptr_t window)
{
    if (window == 0)
        return true;
    if (*display == nullptr)
        *display = XOpenDisplay(nullptr);
    if (*display == nullptr)
        return true;   // no way to know: draw
    XWindowAttributes a;
    if (XGetWindowAttributes(static_cast<Display*>(*display), static_cast<Window>(window), &a) == 0)
        return true;
    return a.map_state == IsViewable;
}

void vzCloseDisplay(void* const display)
{
    if (display != nullptr)
        XCloseDisplay(static_cast<Display*>(display));
}
#else
bool vzWindowViewable(void**, uintptr_t) { return true; }
void vzCloseDisplay(void*) {}
#endif
