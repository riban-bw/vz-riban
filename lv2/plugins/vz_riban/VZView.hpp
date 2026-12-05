/*
 * VZ-riban - the GUI's view: layout, drawing (Cairo) and hit testing, without DPF's UI classes, so the tests can
 * draw it to a PNG (tests/gui_shot.cpp). UI.cpp adds the host and the mouse.
 *
 * On top, the voice as it sounds (from the plugin's outputs, as the zynthian widget): its name, the notes sounding,
 * the 4 lines of 2 modules, each module with a level bar (its envelope now, the loudest note's), orange when the
 * module is heard, blue when it only shapes another (a modulator: the first of a PHASE or RING line, or both of a
 * line that EXT PHASE sends on), dashed when off; EXT PHASE as an arrow between lines.
 * Drawn in two layers: drawStatic (everything but the bars and the notes: redrawn only when a control, the layout,
 * the name or the size changes; the UI keeps it in a surface) and drawDynamic (the bars and the notes, ~15 Hz).
 * Below, every control by page: Voice, Lines, Ext phase, Vibrato, Tremolo, then Module 1 .. 8.
 * Drawn in a 960 x 560 frame, scaled to the window.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include "ParamDefs.hpp"
#include "vz_edit.hpp"

#include <cairo.h>
#include <cmath>
#include <cstdio>
#include <cstring>

START_NAMESPACE_DISTRHO

static constexpr double kW = 960.0, kH = 1040.0;   // the design frame
static constexpr uint32_t kInputs = kParamNotes;  // the controls; the outputs follow

struct Rect { double x, y, w, h; bool has(double px, double py) const { return px >= x && px < x + w && py >= y && py < y + h; } };

struct VZView
{
    VZView()
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kParams[i].def;
        layout();
    }

    // the whole view, in a window w x h
    void draw(cairo_t* const cr, const double w, const double h)
    {
        drawStatic(cr, w, h);
        drawDynamic(cr, w, h);
    }

    // everything that changes only with a control, the layout, the name or the size
    void drawStatic(cairo_t* const cr, const double w, const double h)
    {
        fWinW = w;
        fWinH = h;
        cairo_set_source_rgb(cr, 0.07, 0.08, 0.10);
        cairo_paint(cr);
        cairo_save(cr);
        cairo_translate(cr, offX(), offY());
        cairo_scale(cr, scale(), scale());
        drawDiagram(cr);
        for (uint32_t g = 0; g < kGroupCount; ++g)
            drawPanel(cr, g);
        for (uint32_t i = 0; i < kInputs; ++i)
            if (kParams[i].group >= 0)   // (<sym>_set: the host's, not drawn)
                drawControl(cr, i);
        cairo_restore(cr);
    }

    // the outputs that move as notes play: the modules' level bars and the notes sounding (on top of drawStatic)
    void drawDynamic(cairo_t* const cr, const double w, const double h)
    {
        fWinW = w;
        fWinH = h;
        cairo_save(cr);
        cairo_translate(cr, offX(), offY());
        cairo_scale(cr, scale(), scale());
        const int notes = static_cast<int>(fValues[kParamNotes]);
        if (notes > 0)
        {
            char s[24];
            std::snprintf(s, sizeof s, "%d note%s", notes, notes == 1 ? "" : "s");
            cairo_set_source_rgb(cr, 0.55, 0.58, 0.62);
            text(cr, s, kW - 14, 46, 14, 1);
        }
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        for (uint32_t m = 0; m < 8; ++m)
        {
            if (!((lay >> (11 + m)) & 1))
                continue;
            const double frac = levelFrac(fValues[kParamM1Env + m]);
            if (frac <= 0.0)
                continue;
            const Rect t = barTrack(m);
            const double bh = t.h * frac;
            if (heard(lay, m))
                cairo_set_source_rgb(cr, 0.98, 0.62, 0.2);
            else
                cairo_set_source_rgb(cr, 0.25, 0.68, 0.95);
            cairo_rectangle(cr, t.x, t.y + t.h - bh, t.w, bh);
            cairo_fill(cr);
        }
        cairo_restore(cr);
    }

    // a level output (linear 0..1) as a bar's height 0..1: in dB, -48 dB and below empty
    static double levelFrac(const double env)
    {
        return env <= 0.0 ? 0.0 : std::fmax(0.0, 1.0 + 20.0 * std::log10(std::fmin(1.0, env)) / 48.0);
    }

    // module m is heard (else it only modulates): its line is not sent on by EXT PHASE, and it is the line's second
    // module or the line mixes the two
    static bool heard(const uint32_t lay, const uint32_t m)
    {
        const uint32_t l = m / 2;
        if (l < 3 && ((lay >> (8 + l)) & 1))
            return false;
        const uint32_t mode = (lay >> (2 * l)) & 3;
        return (m & 1) || mode == 0;
    }

    float fValues[kParamCount];
    Rect fPanel[kGroupCount];
    Rect fCtl[kParamCount];
    int fDrag = -1, fLastClick = -1;
    uint32_t fLastClickTime = 0;
    double fDragY = 0.0;
    float fDragValue = 0.0f;

    // ---- the frame, scaled to the window, centred
    double fWinW = kW, fWinH = kH;
    double scale() const { return std::fmin(fWinW / kW, fWinH / kH); }
    double offX() const { return (fWinW - kW * scale()) / 2; }
    double offY() const { return (fWinH - kH * scale()) / 2; }
    double toX(const double x) const { return (x - offX()) / scale(); }
    double toY(const double y) const { return (y - offY()) / scale(); }

    // ---- layout: the diagram (y 0..170), the first row of panels (Voice, Lines, Ext, Vibrato, Tremolo), then the
    // other panels (Mode, the module editor's, After touch, Part 1..8...), as many a row as fit, a selector as wide as
    // its longest name
    void layout()
    {
        const double pad = 10, cell = 44, flowCell = 42, panelH = 112;   // (flowCell: 5 panels of 4 a row)
        const uint32_t row1[] = {kGroupVoice, kGroupLines, kGroupExt, kGroupVib, kGroupTrem};
        double x = pad, y = 178;
        for (uint32_t g : row1)
        {
            const double w = countIn(g) * cell + 12;
            fPanel[g] = {x, y, w, panelH};
            x += w + 8;
        }
        bool flowed[kGroupCount] = {};
        x = pad;
        double fy = y + panelH + 8;
        for (uint32_t g = 0; g < kGroupCount; ++g)
        {
            bool fixed = false;
            for (uint32_t r : row1)
                fixed = fixed || r == g;
            if (fixed)
                continue;
            double w = 12;
            for (uint32_t i = 0; i < kInputs; ++i)
                if (kParams[i].group == static_cast<int>(g))
                    w += ctlWidth(i, flowCell);
            if (x + w > kW - pad)
            {
                x = pad;
                fy += panelH + 8;
            }
            fPanel[g] = {x, fy, w, panelH};
            double cx = x + 6;
            for (uint32_t i = 0; i < kInputs; ++i)
                if (kParams[i].group == static_cast<int>(g))
                {
                    fCtl[i] = {cx, fy + 24, ctlWidth(i, flowCell), panelH - 28};
                    cx += fCtl[i].w;
                }
            flowed[g] = true;
            x += w + 8;
        }
        for (uint32_t g = 0; g < kGroupCount; ++g)
        {
            if (flowed[g])
                continue;
            const uint32_t n = countIn(g);
            const double cw = (fPanel[g].w - 12) / n;
            uint32_t k = 0;
            for (uint32_t i = 0; i < kInputs; ++i)
                if (kParams[i].group == static_cast<int>(g))
                    fCtl[i] = {fPanel[g].x + 6 + cw * k++, fPanel[g].y + 24, cw, panelH - 28};
        }
    }

    // a control's cell in a flowed panel: a selector as wide as its longest name
    static double ctlWidth(const uint32_t i, const double cell)
    {
        size_t longest = 0;
        for (uint32_t e = 0; e < kParams[i].enumCount; ++e)
            longest = std::fmax(longest, std::strlen(kParams[i].enumLabels[e]));
        return longest > 6 ? std::fmax(cell, longest * 5.6 + 12) : cell;
    }

    static uint32_t countIn(const uint32_t g)
    {
        uint32_t n = 0;
        for (uint32_t i = 0; i < kInputs; ++i)
            n += kParams[i].group == static_cast<int>(g);
        return n;
    }

    int controlAt(const double x, const double y) const
    {
        for (uint32_t i = 0; i < kInputs; ++i)
            if (kParams[i].group >= 0 && fCtl[i].has(x, y))
                return static_cast<int>(i);
        return -1;
    }

public:
    // ---- the module editor's knobs: their value and range for the module selected are in their outputs
    // (<sym>_val / _min / _max, from the DSP)
    static bool isEditKnob(const uint32_t i) { return i >= kParamModLevel && i <= kParamKfrRate6; }
    static vze::Kind editKind(const uint32_t i) { return vze::kDyn[i - kParamModLevel].kind; }
    // the range and value a control shows
    void shown(const uint32_t i, float& lo, float& hi, float& val) const
    {
        if (isEditKnob(i))
        {
            const uint32_t o = vze::valOut(i - kParamModLevel);
            val = fValues[o];
            lo = fValues[o + 1];
            hi = fValues[o + 2];
            return;
        }
        lo = kParams[i].min;
        hi = kParams[i].max;
        val = fValues[i];
    }

private:
    // a control's label in its panel: without the panel's prefix ("M1 level" -> "level")
    static const char* shortName(const uint32_t i)
    {
        const char* n = kParams[i].name;
        if ((n[0] == 'M' || n[0] == 'P') && n[1] >= '1' && n[1] <= '8' && n[2] == ' ')   // "M1 level", "P2 voice"
            return n + 3;
        if (std::strncmp(n, "Vibr ", 5) == 0 || std::strncmp(n, "Trem ", 5) == 0)
            return n + 5;
        if (std::strncmp(n, "AT ", 3) == 0)
            return n + 3;
        if (std::strncmp(n, "Rate KF key ", 12) == 0)   // in the Rate key follow panels: "key 1", "rate 1"
            return n + 8;
        if (std::strncmp(n, "Rate KF ", 8) == 0)
        {
            static char rate[8];
            std::snprintf(rate, sizeof rate, "rate %s", n + 8);
            return rate;
        }
        if (std::strncmp(n, "KF ", 3) == 0)   // in the Key follow panels: "key 1", "level 1"
            return n + 3;
        return n;
    }

    // ---- drawing helpers
    static void text(cairo_t* cr, const char* s, double x, double y, double size, int align, bool bold = false)
    {
        cairo_select_font_face(cr, "sans-serif", CAIRO_FONT_SLANT_NORMAL, bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, size);
        cairo_text_extents_t e;
        cairo_text_extents(cr, s, &e);
        const double ax = align < 0 ? x : align == 0 ? x - e.width / 2 - e.x_bearing : x - e.width - e.x_bearing;
        cairo_move_to(cr, ax, y);
        cairo_show_text(cr, s);
    }

    // a control's label, centred on x, its last line on y; on two lines when it is wider than maxW
    static void label(cairo_t* cr, const char* s, double x, double y, double maxW)
    {
        const double size = 10.5;
        cairo_select_font_face(cr, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, size);
        cairo_text_extents_t e;
        cairo_text_extents(cr, s, &e);
        const char* const sp = std::strrchr(s, ' ');
        if (e.width <= maxW || sp == nullptr)
        {
            text(cr, s, x, y, size, 0);
            return;
        }
        char first[32];
        std::snprintf(first, sizeof first, "%.*s", static_cast<int>(sp - s), s);
        text(cr, first, x, y - size - 1, size, 0);
        text(cr, sp + 1, x, y, size, 0);
    }

    static void roundRect(cairo_t* cr, double x, double y, double w, double h, double r)
    {
        cairo_new_sub_path(cr);
        cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
        cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
        cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
        cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
        cairo_close_path(cr);
    }

    // ---- the voice diagram, from the outputs
    static constexpr double kColW = (kW - 20) / 4, kBoxW = 64, kBoxH = 86, kY0 = 78;
    static double boxX(const uint32_t m)
    {
        const double symW = kColW - 2 * kBoxW - 46;
        return 10 + (m / 2) * kColW + 4 + (m & 1) * (kBoxW + symW);
    }
    // the area of module m's box its level bar fills, from the bottom
    static Rect barTrack(const uint32_t m)
    {
        return {boxX(m) + 10, kY0 + 28, kBoxW - 20, kBoxH - 36};
    }

    void drawDiagram(cairo_t* cr)
    {
        char name[13];
        for (uint32_t k = 0; k < 4; ++k)
        {
            const uint32_t x = static_cast<uint32_t>(fValues[kParamName1 + k]);
            for (uint32_t c = 0; c < 3; ++c)
            {
                const char ch = static_cast<char>((x >> (7 * (2 - c))) & 0x7F);
                name[3 * k + c] = ch >= 32 && ch < 127 ? ch : ' ';
            }
        }
        name[12] = '\0';
        cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
        text(cr, name, 14, 40, 30, -1, true);
        cairo_set_source_rgb(cr, 0.55, 0.58, 0.62);
        text(cr, "VZ-riban", kW - 14, 26, 14, 1, true);
        // the legend of the level bars
        cairo_set_source_rgb(cr, 0.98, 0.62, 0.2);
        cairo_rectangle(cr, 470, 30, 10, 10);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.25, 0.68, 0.95);
        cairo_rectangle(cr, 560, 30, 10, 10);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.75, 0.77, 0.80);
        text(cr, "Module levels:", 462, 40, 12, 1);
        text(cr, "heard", 485, 40, 12, -1);
        text(cr, "modulating", 575, 40, 12, -1);

        static const char* const modes[] = {"MIX", "PHASE", "RING"};
        static const char* const syms[] = {"+", ">", "\xc3\x97"};
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        const double colW = kColW, boxW = kBoxW, boxH = kBoxH, y0 = kY0;
        for (uint32_t l = 0; l < 4; ++l)
        {
            const double x = 10 + l * colW;
            uint32_t mode = (lay >> (2 * l)) & 3;
            if (mode > 2) mode = 0;
            char label[24];
            std::snprintf(label, sizeof label, "%c  %s", 'A' + l, modes[mode]);
            cairo_set_source_rgb(cr, 0.85, 0.85, 0.85);
            text(cr, label, x + 4, y0 - 8, 15, -1, true);
            const double symW = colW - 2 * boxW - 46;
            for (uint32_t k = 0; k < 2; ++k)
            {
                const uint32_t m = 2 * l + k;
                const double bx = x + 4 + k * (boxW + symW);
                const bool on = (lay >> (11 + m)) & 1;
                roundRect(cr, bx, y0, boxW, boxH, 5);
                char s[8];
                std::snprintf(s, sizeof s, "M%u", m + 1);
                if (on)
                {
                    cairo_set_source_rgb(cr, 0.16, 0.18, 0.21);
                    cairo_fill_preserve(cr);
                    cairo_set_source_rgb(cr, 0.85, 0.85, 0.85);
                    cairo_set_line_width(cr, 1.2);
                    cairo_stroke(cr);
                    const Rect t = barTrack(m);       // the bar's track (drawDynamic fills it)
                    cairo_set_source_rgb(cr, 0.10, 0.11, 0.13);
                    cairo_rectangle(cr, t.x, t.y, t.w, t.h);
                    cairo_fill(cr);
                    cairo_set_source_rgb(cr, 1, 1, 1);
                    text(cr, s, bx + boxW / 2, y0 + 20, 15, 0, true);
                }
                else
                {
                    const double dash[] = {3, 3};
                    cairo_set_dash(cr, dash, 2, 0);
                    cairo_set_source_rgb(cr, 0.35, 0.38, 0.43);
                    cairo_set_line_width(cr, 1.2);
                    cairo_stroke(cr);
                    cairo_set_dash(cr, nullptr, 0, 0);
                    text(cr, s, bx + boxW / 2, y0 + boxH / 2 + 6, 17, 0, true);
                }
            }
            cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
            text(cr, syms[mode], x + 4 + boxW + symW / 2, y0 + boxH / 2 + 9, 26, 0, true);
            if (l < 3 && ((lay >> (8 + l)) & 1))
            {
                const double ax0 = x + 4 + 2 * boxW + symW + 6, ax1 = x + colW + 2, ay = y0 + boxH / 2;
                cairo_set_source_rgb(cr, 0.2, 0.8, 0.3);
                cairo_set_line_width(cr, 3);
                cairo_move_to(cr, ax0, ay);
                cairo_line_to(cr, ax1 - 8, ay);
                cairo_stroke(cr);
                cairo_move_to(cr, ax1, ay);
                cairo_line_to(cr, ax1 - 10, ay - 6);
                cairo_line_to(cr, ax1 - 10, ay + 6);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
        }
    }

    void drawPanel(cairo_t* cr, const uint32_t g)
    {
        const Rect& r = fPanel[g];
        roundRect(cr, r.x, r.y, r.w, r.h, 6);
        cairo_set_source_rgb(cr, 0.13, 0.145, 0.17);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.62, 0.66, 0.72);
        text(cr, kGroups[g].name, r.x + 8, r.y + 16, 12, -1, true);
    }

    void drawControl(cairo_t* cr, const uint32_t i)
    {
        const ParamDef& p(kParams[i]);
        const Rect& r = fCtl[i];
        float lo, hi, fv;
        shown(i, lo, hi, fv);
        const double cx = r.x + r.w / 2, v = fv;
        char s[24];
        cairo_set_source_rgb(cr, 0.75, 0.77, 0.80);
        label(cr, shortName(i), cx, r.y + r.h - 4, r.w - 2);
        if (isEditKnob(i) && hi <= lo)               // nothing to set on this page
        {
            cairo_set_source_rgb(cr, 0.35, 0.37, 0.40);
            text(cr, "-", cx, r.y + 38, 14, 0, true);
            return;
        }

        if ((p.hints & kParameterIsBoolean) != 0)   // a switch
        {
            const bool on = v > 0.5f;
            roundRect(cr, cx - 16, r.y + 18, 32, 30, 4);
            cairo_set_source_rgb(cr, on ? 0.2 : 0.2, on ? 0.75 : 0.22, on ? 0.3 : 0.26);
            cairo_fill(cr);
            cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
            text(cr, on ? "ON" : "OFF", cx, r.y + 38, 11, 0, true);
            return;
        }
        if (p.enumCount > 0)                         // a selector
        {
            const int e = static_cast<int>(std::lround(v - p.min));
            roundRect(cr, r.x + 2, r.y + 18, r.w - 4, 30, 4);
            cairo_set_source_rgb(cr, 0.21, 0.23, 0.27);
            cairo_fill(cr);
            cairo_set_source_rgb(cr, 0.98, 0.62, 0.2);
            text(cr, e >= 0 && e < static_cast<int>(p.enumCount) ? p.enumLabels[e] : "?", cx, r.y + 38,
                 std::strlen(p.enumLabels[0]) > 4 || p.enumCount > 3 ? 9.5 : 11, 0, true);
            return;
        }
        // a knob: an arc from the minimum (or from 0 when the range spans it) to the value
        const double rad = std::fmin(r.w * 0.36, 19.0), cy = r.y + 32;
        const double a0 = M_PI * 0.75, a1 = M_PI * 2.25;
        const double n = (v - lo) / (hi - lo);
        const double zero = lo < 0 && hi > 0 ? -lo / (hi - lo) : 0.0;
        cairo_set_line_width(cr, 4);
        cairo_set_source_rgb(cr, 0.24, 0.26, 0.30);
        cairo_new_path(cr);
        cairo_arc(cr, cx, cy, rad, a0, a1);
        cairo_stroke(cr);
        const double az = a0 + zero * (a1 - a0), av = a0 + n * (a1 - a0);
        cairo_set_source_rgb(cr, 0.98, 0.62, 0.2);
        cairo_new_path(cr);
        if (av >= az) cairo_arc(cr, cx, cy, rad, az, av);
        else cairo_arc(cr, cx, cy, rad, av, az);
        cairo_stroke(cr);
        cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
        if (isEditKnob(i))
            vze::text(editKind(i), static_cast<int32_t>(std::lround(v)), s, sizeof s);
        else
            std::snprintf(s, sizeof s, "%d", static_cast<int>(std::lround(v)));
        text(cr, s, cx, cy + 4.5, 12, 0, true);
    }

};

END_NAMESPACE_DISTRHO
