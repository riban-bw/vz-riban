/*
 * VZ-riban - native GUI (DPF / DGL, Cairo backend, X11UI)
 *
 * The view (layout, drawing) is VZView.hpp; this adds the host and the mouse:
 *   the panel's keys: click · the VALUE dial: drag up / down (Shift: slower) or scroll (Ctrl: 10 at a time) ·
 *   the LCD: click a row for the cursor, scroll for its value · a graph (DISPLAY): drag an envelope's step or a key
 *   follow's point (across: the rate or the key; up / down: the level)
 *
 * Light on the host: the view's static layer (the LCD, the keys: all but the level bars) is drawn once into a
 * surface and redrawn only when a value, the page or the size changes; the level bars and the notes
 * (outputs that move as notes play) are drawn on top at most kMeterFps times a second, and only when one changed;
 * nothing is drawn while the window is not on screen (X11Visible.cpp).
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#include "DistrhoUI.hpp"
#include "ParamDefs.hpp"
#include "VZView.hpp"
#include "X11Visible.hpp"

#include <cairo.h>
#include <chrono>

#include <cmath>
#include <cstdio>
#include <cstring>

START_NAMESPACE_DISTRHO

using DGL_NAMESPACE::CairoGraphicsContext;

static constexpr double kMeterFps = 15.0;        // the level bars' redraws a second, at most
static constexpr double kVisibleCheck = 0.5;     // seconds between asking whether the window is on screen

class VZRibanUI : public UI, private VZView::Host
{
public:
    VZRibanUI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        setGeometryConstraints(static_cast<uint>(kW / 2), static_cast<uint>(kH / 2), true);
        v.fHost = this;
    }

    ~VZRibanUI() override
    {
        if (fStatic != nullptr)
            cairo_surface_destroy(fStatic);
        vzCloseDisplay(fDisplay);
    }

protected:
    void parameterChanged(const uint32_t index, const float value) override
    {
        if (index >= kParamCount || v.fValues[index] == value)
            return;
        v.fValues[index] = value;
        if (index == kParamModule && value < 8.0f)   // the host chose a module: MENU 1 edits it
            v.fModule = static_cast<uint32_t>(value);
        if (isMeter(index))
            fMeterDirty = true;          // drawn by uiIdle, at most kMeterFps a second
        else
        {
            fStaticDirty = true;         // a control, the layout or the name: now
            if (fVisible)
                repaint();
        }
    }

    void uiIdle() override
    {
        const double now = seconds();
        if (now - fLastVisibleCheck >= kVisibleCheck)
        {
            fLastVisibleCheck = now;
            const bool was = fVisible;
            fVisible = vzWindowViewable(&fDisplay, getWindow().getNativeWindowHandle());
            if (fVisible && !was)
                repaint();               // what changed while hidden
        }
        if (fMeterDirty && fVisible && now - fLastMeterPaint >= 1.0 / kMeterFps)
        {
            fMeterDirty = false;
            fLastMeterPaint = now;
            repaint();
        }
    }

    void onCairoDisplay(const CairoGraphicsContext& context) override
    {
        cairo_t* const cr = context.handle;
        const uint w = getWidth(), h = getHeight();
        if (fStatic == nullptr || fStaticW != w || fStaticH != h)
        {
            if (fStatic != nullptr)
                cairo_surface_destroy(fStatic);
            // on the X server, as the window: drawing it there is a copy
            fStatic = cairo_surface_create_similar(cairo_get_target(cr), CAIRO_CONTENT_COLOR, static_cast<int>(w), static_cast<int>(h));
            fStaticW = w;
            fStaticH = h;
            fStaticDirty = true;
        }
        if (fStaticDirty)
        {
            cairo_t* const sc = cairo_create(fStatic);
            v.drawStatic(sc, w, h);
            cairo_destroy(sc);
            fStaticDirty = false;
        }
        cairo_set_source_surface(cr, fStatic, 0, 0);
        cairo_paint(cr);
        v.drawDynamic(cr, w, h);
        fMeterDirty = false;
    }
    // ----------------------------------------------------------------------------------------------------------------
    // Input: the panel's keys (click), the VALUE dial (drag up / down, or scroll), - / + (click; held: repeats);
    // on the LCD a click puts the cursor on the row, scrolling changes the value at the cursor

    bool onMouse(const MouseEvent& ev) override
    {
        const double x = v.toX(ev.pos.getX()), y = v.toY(ev.pos.getY());
        if (ev.button != 1)
            return false;
        if (!ev.press)
        {
            const bool was = fDialDrag || v.dragging();
            fDialDrag = false;
            if (v.dragging())
            {
                v.releaseNode();   // (the graph's scale may change now)
                redraw();
            }
            return was;
        }
        const int node = v.nodeAt(x, y);
        if (node >= 0)
        {
            v.grabNode(node);
            redraw();
            return true;
        }
        const int h = v.hit(x, y);
        if (h == VZView::kKeyNone)
            return false;
        if (VZView::isDial(h))
        {
            fDialDrag = true;
            fDragY = y;
            return true;
        }
        if (VZView::lcdRow(h) >= 0)
        {
            if (v.clickRow(VZView::lcdRow(h)))
                redraw();
            return true;
        }
        v.press(h);
        redraw();
        return true;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (v.dragging())
        {
            if (v.dragNode(v.toX(ev.pos.getX()), v.toY(ev.pos.getY())))
                redraw();
            return true;
        }
        if (!fDialDrag)
            return false;
        const double y = v.toY(ev.pos.getY()), px = (ev.mod & kModifierShift) ? 24.0 : 8.0;   // a step every px
        const int steps = static_cast<int>((fDragY - y) / px);
        if (steps != 0)
        {
            fDragY -= steps * px;
            v.change(steps);
            redraw();
        }
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const double x = v.toX(ev.pos.getX()), y = v.toY(ev.pos.getY());
        const int h = v.hit(x, y);
        const bool onLcd = x >= VZView::kLcdX && x < VZView::kLcdX + VZView::kLcdW && y >= VZView::kLcdY &&
                           y < VZView::kLcdY + VZView::kLcdH;
        if (!VZView::isDial(h) && !onLcd && h != VZView::kKeyMinus && h != VZView::kKeyPlus)
            return false;
        const int d = ev.delta.getY() > 0 ? 1 : ev.delta.getY() < 0 ? -1 : 0;
        v.change((ev.mod & kModifierControl) ? 10 * d : d);
        redraw();
        return true;
    }

    void onResize(const ResizeEvent& ev) override
    {
        UI::onResize(ev);
        fStaticDirty = true;
        repaint();
    }

private:
    VZView v;
    cairo_surface_t* fStatic = nullptr;   // the static layer
    uint fStaticW = 0, fStaticH = 0;
    bool fStaticDirty = true, fMeterDirty = false, fVisible = true;
    double fLastMeterPaint = 0.0, fLastVisibleCheck = -1.0;
    void* fDisplay = nullptr;             // X11Visible's connection

    static bool isMeter(const uint32_t index)
    {
        return (index >= kParamNotes && index <= kParamM8Env) || (index >= kParamEnvTarget && index <= kParamEnvPos8);
    }

    static double seconds()
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    bool fDialDrag = false;
    double fDragY = 0.0;

    // VZView::Host: a control the panel changed
    void set(const uint32_t index, const float value) override
    {
        editParameter(index, true);
        setParameterValue(index, value);
        editParameter(index, false);
    }

    void redraw()
    {
        fStaticDirty = true;
        repaint();
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VZRibanUI)
};

UI* createUI()
{
    return new VZRibanUI();
}

END_NAMESPACE_DISTRHO
