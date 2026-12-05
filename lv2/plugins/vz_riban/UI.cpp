/*
 * VZ-riban - native GUI (DPF / DGL, Cairo backend, X11UI)
 *
 * The view (layout, drawing) is VZView.hpp; this adds the host and the mouse:
 *   knob: drag up/down or scroll (Shift: fine), double-click: default · selector: click (right-click: back) or
 *   scroll · switch: click
 *
 * Light on the host: the view's static layer (panels, controls, the diagram but its bars) is drawn once into a
 * surface and redrawn only when a control, the layout, the name or the size changes; the level bars and the notes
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

class VZRibanUI : public UI
{
public:
    VZRibanUI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        setGeometryConstraints(static_cast<uint>(kW / 2), static_cast<uint>(kH / 2), true);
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
    // Input

    bool onMouse(const MouseEvent& ev) override
    {
        const double x = v.toX(ev.pos.getX()), y = v.toY(ev.pos.getY());
        if (!ev.press)
        {
            if (fDrag < 0 || ev.button != 1)
                return false;
            editParameter(static_cast<uint32_t>(fDrag), false);
            fDrag = -1;
            return true;
        }
        const int i = v.controlAt(x, y);
        if (i < 0)
            return false;
        const ParamDef& p(kParams[i]);
        if ((p.hints & kParameterIsBoolean) != 0)
        {
            if (ev.button == 1)
                setValueEdit(i, v.fValues[i] > 0.5f ? 0.0f : 1.0f);
            return true;
        }
        if (p.enumCount > 0)
        {
            if (ev.button == 1 || ev.button == 3)
            {
                float nv = v.fValues[i] + (ev.button == 1 ? 1.0f : -1.0f);
                if (nv > p.max) nv = p.min;
                if (nv < p.min) nv = p.max;
                setValueEdit(i, nv);
            }
            return true;
        }
        if (ev.button != 1)
            return false;
        const uint32_t now = ev.time;
        if (i == fLastClick && now - fLastClickTime < 350 && !VZView::isEditKnob(i))   // double-click: the default
        {
            setValueEdit(i, p.def);
            fLastClick = -1;
            return true;
        }
        fLastClick = i;
        fLastClickTime = now;
        fDrag = i;
        fDragY = y;
        float lo, hi;
        v.shown(static_cast<uint32_t>(i), lo, hi, fDragValue);
        editParameter(static_cast<uint32_t>(i), true);
        return true;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (fDrag < 0)
            return false;
        float lo, hi, cur;
        v.shown(static_cast<uint32_t>(fDrag), lo, hi, cur);
        const double range = hi - lo;
        const double perPixel = range / ((ev.mod & kModifierShift) ? 600.0 : 150.0);
        fDragValue = static_cast<float>(fDragValue + (fDragY - v.toY(ev.pos.getY())) * perPixel);
        fDragValue = std::fmax(lo, std::fmin(hi, fDragValue));
        fDragY = v.toY(ev.pos.getY());
        setValue(static_cast<uint32_t>(fDrag), fDragValue);
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const int i = v.controlAt(v.toX(ev.pos.getX()), v.toY(ev.pos.getY()));
        if (i < 0)
            return false;
        float lo, hi, cur;
        v.shown(static_cast<uint32_t>(i), lo, hi, cur);
        const float step = (ev.mod & kModifierShift) || hi - lo <= 16.0f ? 1.0f : std::round((hi - lo) / 50.0f);
        setValueEdit(i, cur + (ev.delta.getY() > 0 ? step : -step));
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
        return index >= kParamNotes && index <= kParamM8Env;
    }

    static double seconds()
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    int fDrag = -1, fLastClick = -1;
    uint32_t fLastClickTime = 0;
    double fDragY = 0.0;
    float fDragValue = 0.0f;

    void setValue(const uint32_t i, float val)
    {
        if (VZView::isEditKnob(i))   // a module editor knob: its value goes through <sym>_set, its outputs show it
        {
            const uint32_t k = i - kParamModLevel;
            float lo, hi, cur;
            v.shown(i, lo, hi, cur);
            val = std::round(std::fmax(lo, std::fmin(hi, val)));
            if (hi <= lo || val == cur)
                return;
            v.fValues[vze::valOut(k)] = val;
            setParameterValue(kParamModLevelSet + k, val);
            fStaticDirty = true;
            repaint();
            return;
        }
        const ParamDef& p(kParams[i]);
        val = std::fmax(p.min, std::fmin(p.max, val));
        val = std::round(val);   // every VZ-riban control is a step
        if (val == v.fValues[i])
            return;
        v.fValues[i] = val;
        setParameterValue(i, val);
        fStaticDirty = true;
        repaint();
    }

    void setValueEdit(const int i, const float val)
    {
        editParameter(static_cast<uint32_t>(i), true);
        setValue(static_cast<uint32_t>(i), val);
        editParameter(static_cast<uint32_t>(i), false);
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VZRibanUI)
};

UI* createUI()
{
    return new VZRibanUI();
}

END_NAMESPACE_DISTRHO
