/*
 * VZ-riban - native GUI (DPF / DGL, Cairo backend, X11UI)
 *
 * The view (layout, drawing) is VZView.hpp; this adds the host and the mouse:
 *   knob: drag up/down or scroll (Shift: fine), double-click: default · selector: click (right-click: back) or
 *   scroll · switch: click
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#include "DistrhoUI.hpp"
#include "ParamDefs.hpp"
#include "VZView.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

START_NAMESPACE_DISTRHO

using DGL_NAMESPACE::CairoGraphicsContext;

class VZRibanUI : public UI
{
public:
    VZRibanUI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        setGeometryConstraints(static_cast<uint>(kW / 2), static_cast<uint>(kH / 2), true);
    }

protected:
    void parameterChanged(const uint32_t index, const float value) override
    {
        if (index >= kParamCount || v.fValues[index] == value)
            return;
        v.fValues[index] = value;
        repaint();
    }

    void onCairoDisplay(const CairoGraphicsContext& context) override
    {
        v.draw(context.handle, getWidth(), getHeight());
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
        if (i == fLastClick && now - fLastClickTime < 350)   // double-click: the default
        {
            setValueEdit(i, p.def);
            fLastClick = -1;
            return true;
        }
        fLastClick = i;
        fLastClickTime = now;
        fDrag = i;
        fDragY = y;
        fDragValue = v.fValues[i];
        editParameter(static_cast<uint32_t>(i), true);
        return true;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (fDrag < 0)
            return false;
        const ParamDef& p(kParams[fDrag]);
        const double range = p.max - p.min;
        const double perPixel = range / ((ev.mod & kModifierShift) ? 600.0 : 150.0);
        fDragValue = static_cast<float>(fDragValue + (fDragY - v.toY(ev.pos.getY())) * perPixel);
        fDragValue = std::fmax(p.min, std::fmin(p.max, fDragValue));
        fDragY = v.toY(ev.pos.getY());
        setValue(static_cast<uint32_t>(fDrag), fDragValue);
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const int i = v.controlAt(v.toX(ev.pos.getX()), v.toY(ev.pos.getY()));
        if (i < 0)
            return false;
        const ParamDef& p(kParams[i]);
        const float step = (ev.mod & kModifierShift) || p.max - p.min <= 16.0f ? 1.0f : std::round((p.max - p.min) / 50.0f);
        setValueEdit(i, v.fValues[i] + (ev.delta.getY() > 0 ? step : -step));
        return true;
    }

    void onResize(const ResizeEvent& ev) override
    {
        UI::onResize(ev);
        repaint();
    }

private:
    VZView v;
    int fDrag = -1, fLastClick = -1;
    uint32_t fLastClickTime = 0;
    double fDragY = 0.0;
    float fDragValue = 0.0f;

    void setValue(const uint32_t i, float val)
    {
        const ParamDef& p(kParams[i]);
        val = std::fmax(p.min, std::fmin(p.max, val));
        val = std::round(val);   // every VZ-riban control is a step
        if (val == v.fValues[i])
            return;
        v.fValues[i] = val;
        setParameterValue(i, val);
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
