/*
 * VZ-riban - the GUI's view: a panel that works as the VZ-1's (as the firmware's own UI, firmware/src/vz_ui.h and
 * docs/PANEL.md): a backlit LCD, the MODE keys, PLAY / MENU 1 / MENU 2 / DISPLAY, the FUNCTION and CURSOR keys, a
 * VALUE dial with - / +, and the module keys M1..M8 and PITCH. Layout, drawing (Cairo), hit testing and what the
 * keys do, without DPF's UI classes, so the tests can draw it to a PNG (tests/gui_shot.cpp); UI.cpp adds the host
 * and the mouse, and sets the controls the view asks it to (Host::set).
 *
 * The LCD:
 *   PLAY    the voice's name and lines (NORMAL), the key assign and the patches (COMBINATION, OPERATION MEMORY),
 *           the areas (MULTI CHANNEL)
 *   MENU 1  the voice, function by function as the VZ-1 numbers them (00 LINE .. 17 VEL RATE): the function's
 *           parameters, the one at the cursor inverted. The per-module functions edit the module chosen (M1..M8),
 *           the DCO ones the pitch (PITCH). DISPLAY draws the function as a graph (the lines, an envelope, a key
 *           follow curve, a velocity curve) with the cursor's parameter below it.
 *   MENU 2  the performance: key assign and split points, pitch bend, after touch, the parts (P1..P8: the module
 *           keys pick the part)
 * The values are the controls' (the plugin's parameters) and the module editor's outputs (<sym>_val / _min / _max,
 * vz_edit.hpp): what is set here goes through the same ports zynthian uses, so both stay in step.
 *
 * Drawn in two layers: drawStatic (all but the module keys' level bars and the notes: redrawn only when a value or
 * the page changes; the UI keeps it in a surface) and drawDynamic (the bars and the notes, ~15 Hz).
 * Drawn in a 960 x 520 frame, scaled to the window.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include "ParamDefs.hpp"
#include "vz_edit.hpp"

#include <algorithm>
#include <cairo.h>
#include <cmath>
#include <cstdio>
#include <cstring>

START_NAMESPACE_DISTRHO

static constexpr double kW = 960.0, kH = 520.0;   // the design frame
static constexpr uint32_t kInputs = kParamNotes;  // the controls; the outputs follow

struct Rect { double x, y, w, h; bool has(double px, double py) const { return px >= x && px < x + w && py >= y && py < y + h; } };

struct VZView
{
    // what the view asks the host to set (UI.cpp): a control, by index
    struct Host { virtual void set(uint32_t index, float value) = 0; virtual ~Host() {} };

    enum Page : uint32_t { kPlay, kMenu1, kMenu2 };
    enum Key : int {
        kKeyNone = -1,
        kKeyNormal, kKeyCombi, kKeyOpMem, kKeyMulti,   // MODE
        kKeyPlay, kKeyMenu1, kKeyMenu2, kKeyDisplay,
        kKeyFnPrev, kKeyFnNext, kKeyCurUp, kKeyCurDown,
        kKeyMinus, kKeyPlus,
        kKeyM1, kKeyPitch = kKeyM1 + 8,                // the module keys (MENU 2: P1..P8)
        kKeyCount
    };
    enum Graph : uint32_t { kGraphNone, kGraphLines, kGraphEnv, kGraphKf, kGraphKfr, kGraphVel };
    enum Target : uint32_t { kTargetNone, kTargetModule, kTargetPitch, kTargetPart };

    // a parameter of a function: a control (a plugin parameter, or a module editor knob), or one bit of one
    struct Item { const char* label; int param; int bit; };

    VZView()
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kParams[i].def;
        layout();
    }

    float fValues[kParamCount];
    Host* fHost = nullptr;

    // the panel's state (not the plugin's: a new window starts at PLAY)
    uint32_t fPage = kPlay;
    uint32_t fFn[3] = {0, 9, 0};         // the function shown, per menu
    uint32_t fCur[3][20] = {};           // the cursor, per function
    bool fGraphic = false;               // DISPLAY
    uint32_t fModule = 0;                // the module last chosen (M1..M8), for the per-module functions
    uint32_t fPart = 0;                  // MENU 2: the part (0..7)

    // the graph's nodes as last drawn (an envelope's steps, a key follow's points), for the mouse; and the drag
    struct Node { double x, y, px; };    // px: an envelope step's start (the step before's end, after its hold)
    Node fNodes[8] = {};
    uint32_t fNodeCount = 0;
    int fDragNode = -1;                  // the node dragged, -1: none
    // the envelope as last drawn, for its playhead (drawDynamic): each step's line, the sustain's hold, the end
    struct Seg { double x0, y0, x1, y1; };
    Seg fEnvSeg[8] = {};
    bool fEnvShown = false;              // the LCD shows an envelope graph
    int fEnvSus = 0, fEnvEnd = 0;        // (1-based; sustain 0: none)
    double fEnvHoldX = 0, fEnvZeroY = 0; // the hold's end; the level 0's y (the release fade goes there)
    double fDragUnits = 0;               // an envelope's width in units while a step is dragged (its scale holds)

    // ---------------------------------------------------------------------------------------------------------------
    // The menus

    struct Fn { const char* title; uint32_t target; uint32_t graph; };
    static constexpr uint32_t kM1Count = 18, kM2Count = 4;
    static const Fn& menuFn(const uint32_t menu, const uint32_t f)
    {
        static const Fn m1[kM1Count] = {
            {"LINE", kTargetNone, kGraphLines},           {"WAVE FORM", kTargetModule, kGraphNone},
            {"DETUNE", kTargetModule, kGraphNone},        {"DCO ENVELOPE", kTargetPitch, kGraphEnv},
            {"DCO ENV DEPTH", kTargetPitch, kGraphNone},  {"DCO KF LEVEL", kTargetPitch, kGraphKf},
            {"DCO VEL LEVEL", kTargetPitch, kGraphVel},   {"VIBRATO", kTargetNone, kGraphNone},
            {"OCTAVE", kTargetNone, kGraphNone},          {"DCA ENVELOPE", kTargetModule, kGraphEnv},
            {"DCA ENV DEPTH", kTargetModule, kGraphNone}, {"DCA KF LEVEL", kTargetModule, kGraphKf},
            {"DCA VEL LEVEL", kTargetModule, kGraphVel},  {"TREMOLO", kTargetNone, kGraphNone},
            {"AMP SENS", kTargetModule, kGraphNone},      {"TOTAL LEVEL", kTargetNone, kGraphNone},
            {"KF RATE", kTargetNone, kGraphKfr},          {"VEL RATE", kTargetModule, kGraphVel},
        };
        static const Fn m2[kM2Count] = {
            {"KEY ASSIGN", kTargetNone, kGraphNone}, {"PITCH BEND", kTargetNone, kGraphNone},
            {"AFTER TOUCH", kTargetNone, kGraphNone}, {"PART", kTargetPart, kGraphNone},
        };
        return menu == 2 ? m2[f < kM2Count ? f : 0] : m1[f < kM1Count ? f : 0];
    }
    static uint32_t fnCount(const uint32_t menu) { return menu == 2 ? kM2Count : kM1Count; }
    uint32_t menu() const { return fPage == kMenu2 ? 2 : 1; }
    const Fn& curFn() const { return menuFn(menu(), fFn[menu()]); }
    uint32_t& cursor() { return fCur[menu()][fFn[menu()]]; }
    uint32_t cursorC() const { return fCur[menu()][fFn[menu()]]; }

    static int paramOf(const char* sym)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (std::strcmp(kParams[i].symbol, sym) == 0)
                return static_cast<int>(i);
        return -1;
    }
    static int partParam(const uint32_t part, const char* what)   // p<part+1>_<what>, -1 when there is none
    {
        char sym[24];
        std::snprintf(sym, sizeof sym, "p%u_%s", part + 1, what);
        return paramOf(sym);
    }

    // the function's parameters (as the firmware's fn_params)
    uint32_t items(Item* it) const
    {
        uint32_t n = 0;
        auto add = [&](const char* l, const int p, const int bit = -1) { it[n++] = {l, p, bit}; };
        static const char* const RATE[8] = {"RATE 1", "RATE 2", "RATE 3", "RATE 4", "RATE 5", "RATE 6", "RATE 7", "RATE 8"};
        static const char* const LEVEL[8] = {"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4", "LEVEL 5", "LEVEL 6", "LEVEL 7", "LEVEL 8"};
        static const char* const KEY[6] = {"KEY 1", "KEY 2", "KEY 3", "KEY 4", "KEY 5", "KEY 6"};
        static const char* const STEP[8] = {"VEL RATE STEP 1", "VEL RATE STEP 2", "VEL RATE STEP 3", "VEL RATE STEP 4",
                                            "VEL RATE STEP 5", "VEL RATE STEP 6", "VEL RATE STEP 7", "VEL RATE STEP 8"};
        if (fPage == kMenu2)
        {
            switch (fFn[2])
            {
            case 0:
                add("KEY ASSIGN", kParamKeyAssign); add("SPLIT POINT", kParamSplit);
                add("SPLIT 1/2", kParamSplit12); add("SPLIT 2/3", kParamSplit23); add("SPLIT 3/4", kParamSplit34);
                break;
            case 1: add("BEND RANGE", kParamBend); break;
            case 2:
                add("SENSITIVITY", kParamAtSens); add("PITCH", kParamAtPitch); add("VIB DEPTH", kParamAtVibDepth);
                add("VIB RATE", kParamAtVibRate); add("TREM DEPTH", kParamAtTremDepth); add("TREM RATE", kParamAtTremRate);
                add("ENV BIAS", kParamAtBias);
                break;
            default:
                add("VOICE", partParam(fPart, "voice"));   // (part 1: none, it plays the plugin's own voice)
                add("MIDI CH", partParam(fPart, "ch"));
                add("POLY", partParam(fPart, "poly"));
                add("LEVEL", partParam(fPart, "level"));
                break;
            }
            return n;
        }
        switch (fFn[1])
        {
        case 0:
            add("LINE A", kParamLineA); add("LINE B", kParamLineB); add("LINE C", kParamLineC); add("LINE D", kParamLineD);
            add("EXT PHASE A>B", kParamExtAb); add("EXT PHASE B>C", kParamExtBc); add("EXT PHASE C>D", kParamExtCd);
            break;
        case 1: add("WAVE", kParamModWave); break;
        case 2:
            add("PITCH FIX", kParamModFixed); add("NOTE", kParamModCoarse); add("FINE", kParamModFine);
            add("FIX RANGE", kParamModFixRange);
            break;
        case 3: case 9:
            for (uint32_t s = 0; s < 8; ++s)
            {
                add(RATE[s], static_cast<int>(kParamEnvRate1 + 2 * s));
                add(LEVEL[s], static_cast<int>(kParamEnvLevel1 + 2 * s));
            }
            add("SUSTAIN", kParamEnvSustain); add("END", kParamEnvEnd);
            break;
        case 4: add("DEPTH", kParamModLevel); add("RANGE", kParamEnvRange); break;
        case 5: case 11: case 16:
            for (uint32_t p = 0; p < 6; ++p)
            {
                const int base = fFn[1] == 16 ? kParamKfrKey1 : kParamKfKey1;
                add(KEY[p], base + static_cast<int>(2 * p));
                add(fFn[1] == 16 ? RATE[p] : LEVEL[p], base + static_cast<int>(2 * p + 1));
            }
            break;
        case 6: case 12: add("CURVE", kParamVelCurve); add("SENSITIVITY", kParamVelSens); break;
        case 7:
            add("WAVE", kParamVibWave); add("DEPTH", kParamVibDepth); add("RATE", kParamVibRate); add("DELAY", kParamVibDelay);
            break;
        case 8: add("OCTAVE", kParamOctave); break;
        case 10: add("DEPTH", kParamModLevel); break;
        case 13:
            add("WAVE", kParamTremWave); add("DEPTH", kParamTremDepth); add("RATE", kParamTremRate); add("DELAY", kParamTremDelay);
            break;
        case 14: add("AMP SENS", kParamModAmpSens); break;
        case 15: add("TOTAL LEVEL", kParamLevel); break;
        case 17:
            add("CURVE", kParamVelRateCurve); add("SENSITIVITY", kParamVelRateSens);
            for (int s = 0; s < 8; ++s)
                add(STEP[s], kParamEnvVelRate, s);
            break;
        default: break;
        }
        return n;
    }

    static bool isEditKnob(const int i) { return i >= static_cast<int>(kParamModLevel) && i <= static_cast<int>(kParamKfrRate6); }

    // an item's value and range; false when it has nothing to set (min == max, or no control)
    bool itemValue(const Item& it, float& v, float& lo, float& hi) const
    {
        v = lo = hi = 0;
        if (it.param < 0)
            return false;
        if (isEditKnob(it.param))
        {
            const uint32_t o = vze::valOut(static_cast<uint32_t>(it.param) - kParamModLevel);
            v = fValues[o];
            lo = fValues[o + 1];
            hi = fValues[o + 2];
            if (it.bit >= 0)
            {
                if (hi <= lo)
                    return false;
                v = static_cast<float>((static_cast<int>(v) >> it.bit) & 1);
                lo = 0;
                hi = 1;
            }
            return hi > lo;
        }
        v = fValues[it.param];
        lo = kParams[it.param].min;
        hi = kParams[it.param].max;
        return true;
    }

    void itemText(const Item& it, char* s, const size_t n) const
    {
        float v, lo, hi;
        if (!itemValue(it, v, lo, hi))
        {
            std::snprintf(s, n, "%s", it.param < 0 && fPage == kMenu2 ? "THIS VOICE" : "--");
            return;
        }
        const int x = static_cast<int>(std::lround(v));
        const ParamDef* const p = isEditKnob(it.param) ? nullptr : &kParams[it.param];
        if (it.bit >= 0)
            std::snprintf(s, n, "%s", x ? "ON" : "OFF");
        else if (p == nullptr)
            vze::text(vze::kDyn[it.param - kParamModLevel].kind, x, s, static_cast<uint32_t>(n));
        else if (p->enumCount > 0)
        {
            const int e = x - static_cast<int>(p->min);
            std::snprintf(s, n, "%s", e >= 0 && e < static_cast<int>(p->enumCount) ? p->enumLabels[e] : "?");
        }
        else if ((p->hints & kParameterIsBoolean) != 0)
            std::snprintf(s, n, "%s", x ? "ON" : "OFF");
        else if (it.param >= static_cast<int>(kParamSplit) && it.param <= static_cast<int>(kParamSplit34))
            vze::text(vze::kKfKey, x, s, static_cast<uint32_t>(n));
        else
            std::snprintf(s, n, "%d", x);
    }

    // ---------------------------------------------------------------------------------------------------------------
    // What the keys do

    void set(const uint32_t index, const float value)
    {
        if (fHost != nullptr)
            fHost->set(index, value);
    }

    // the module (or the pitch) the function edits: the module editor's Module control
    void applyTarget()
    {
        if (fPage != kMenu1)
            return;
        const uint32_t t = curFn().target;
        if (t != kTargetModule && t != kTargetPitch)
            return;
        const uint32_t want = t == kTargetPitch ? vze::kPitch : fModule;
        if (static_cast<uint32_t>(fValues[kParamModule]) != want)
        {
            fValues[kParamModule] = static_cast<float>(want);
            set(kParamModule, static_cast<float>(want));
        }
    }

    // the value at the cursor, by delta steps
    void change(const int delta)
    {
        if (fPage == kPlay || delta == 0)
            return;
        applyTarget();
        Item it[24];
        const uint32_t n = items(it);
        if (n == 0)
            return;
        const Item& i = it[cursorC() < n ? cursorC() : n - 1];
        float v, lo, hi;
        if (!itemValue(i, v, lo, hi))
            return;
        float nv = std::fmax(lo, std::fmin(hi, std::round(v) + static_cast<float>(delta)));
        if (nv == std::round(v))
            return;
        if (isEditKnob(i.param))
        {
            const uint32_t k = static_cast<uint32_t>(i.param) - kParamModLevel;
            if (i.bit >= 0)   // a bit of the mask
            {
                const int mask = static_cast<int>(fValues[vze::valOut(k)]);
                nv = static_cast<float>(nv > 0.5f ? mask | (1 << i.bit) : mask & ~(1 << i.bit));
            }
            fValues[vze::valOut(k)] = nv;   // (until the DSP's output says so)
            set(kParamModLevelSet + k, nv);
            return;
        }
        fValues[i.param] = nv;
        set(static_cast<uint32_t>(i.param), nv);
    }

    // a key of the panel
    void press(const int key)
    {
        if (key == kKeyNone)
            return;
        if (key >= kKeyNormal && key <= kKeyMulti)
        {
            fValues[kParamMode] = static_cast<float>(key - kKeyNormal);
            set(kParamMode, fValues[kParamMode]);
            return;
        }
        switch (key)
        {
        case kKeyPlay: fPage = kPlay; break;
        case kKeyMenu1: fPage = kMenu1; break;
        case kKeyMenu2: fPage = kMenu2; break;
        case kKeyDisplay: fGraphic = !fGraphic; break;
        case kKeyFnPrev: case kKeyFnNext:
            if (fPage == kPlay)
                fPage = kMenu1;
            else
            {
                const uint32_t m = menu(), c = fnCount(m);
                fFn[m] = (fFn[m] + (key == kKeyFnNext ? 1 : c - 1)) % c;
            }
            break;
        case kKeyCurUp: case kKeyCurDown: {
            if (fPage == kPlay)
                break;
            Item it[24];
            const uint32_t n = items(it);
            uint32_t& c = cursor();
            if (key == kKeyCurUp && c > 0) --c;
            if (key == kKeyCurDown && c + 1 < n) ++c;
            break;
        }
        case kKeyMinus: change(-1); break;
        case kKeyPlus: change(1); break;
        default:
            if (key >= kKeyM1 && key <= kKeyPitch)
                pressModule(static_cast<uint32_t>(key - kKeyM1));
            break;
        }
        applyTarget();
    }

    // a module key: in MENU 2 the part; else the module (a DCO function goes to its DCA one) or PITCH (a DCA function
    // goes to its DCO one; one only a module has, to DCO ENVELOPE)
    void pressModule(const uint32_t m)
    {
        if (fPage == kMenu2)
        {
            if (m < 8)
            {
                fPart = m;
                fFn[2] = 3;
            }
            return;
        }
        if (fPage == kPlay)
            fPage = kMenu1;
        uint32_t& f = fFn[1];
        if (m < 8)
        {
            fModule = m;
            if (f >= 3 && f <= 6)
                f += 6;
            else if (curFn().target != kTargetModule)
                f = 9;
        }
        else if (f >= 9 && f <= 12)
            f -= 6;
        else if (curFn().target != kTargetPitch)
            f = 3;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Dragging a graph's nodes: an envelope's step (across: its rate, the step's width; up / down: its level) or a key
    // follow's point (across: its key, kept between its neighbours'; up / down: its level or rate)

        static constexpr double kNodeGrab = 16;   // how near a node a press takes it

    bool nodesShown() const
    {
        if (fPage != kMenu1 || !fGraphic)
            return false;
        const uint32_t g = curFn().graph;
        return g == kGraphEnv || g == kGraphKf || g == kGraphKfr;
    }
    uint32_t nodeKnob1() const   // the first node's across knob (an envelope: Rate 1; a key follow: key 1)
    {
        const uint32_t g = curFn().graph;
        return g == kGraphEnv ? kParamEnvRate1 : g == kGraphKfr ? kParamKfrKey1 : kParamKfKey1;
    }

    // the node nearest (x, y) in reach, else -1
    int nodeAt(const double x, const double y) const
    {
        if (!nodesShown())
            return -1;
        int best = -1;
        double bd = kNodeGrab * kNodeGrab;
        for (uint32_t i = 0; i < fNodeCount; ++i)
        {
            const double dx = x - fNodes[i].x, dy = y - fNodes[i].y, d = dx * dx + dy * dy;
            if (d <= bd)
            {
                bd = d;
                best = static_cast<int>(i);
            }
        }
        return best;
    }

    // a press on node i: the cursor goes to it (its level), the envelope's scale holds until the release
    void grabNode(const int i)
    {
        if (i < 0 || static_cast<uint32_t>(i) >= fNodeCount)
            return;
        applyTarget();
        fDragNode = i;
        fDragUnits = envUnits();
        cursor() = 2 * static_cast<uint32_t>(i) + 1;
    }
    void releaseNode() { fDragNode = -1; }
    bool dragging() const { return fDragNode >= 0; }

    // the node dragged to (x, y): sets what changed; true if anything did
    bool dragNode(const double x, const double y)
    {
        if (fDragNode < 0 || !nodesShown())
            return false;
        const uint32_t i = static_cast<uint32_t>(fDragNode), k1 = nodeKnob1() + 2 * i, k2 = k1 + 1;
        double across, up;
        if (curFn().graph == kGraphEnv)
        {
            const double sx = (kGx1 - kGx0) / std::fmax(fDragUnits, 1);
            across = 99 - ((x - fNodes[i].px) / sx - 4) * 99 / 22;   // len = 4 + (99 - rate) * 22 / 99
            const bool pitch = out(kParamEnvLevel1, 1) < 0;
            up = pitch ? ((kGy0 + kGy1) / 2 - y) * 128 / (kGy1 - kGy0) : (kGy1 - y) * 99 / (kGy1 - kGy0);
        }
        else
        {
            across = (x - kGx0) * 127 / (kGx1 - kGx0);
            if (i > 0) across = std::fmax(across, out(k1 - 2));       // the keys stay in order
            if (i < 5) across = std::fmin(across, out(k1 + 2));
            up = (kGy1 - y) * std::fmax(1.0f, out(k2, 2)) / (kGy1 - kGy0);
        }
        const bool a = setKnob(k1, across), b = setKnob(k2, up);
        if (a && !b)
            cursor() = 2 * i;
        else if (b)
            cursor() = 2 * i + 1;
        return a || b;
    }

    // a module editor knob to v (rounded, in its range); true if it changed
    bool setKnob(const uint32_t knob, const double v)
    {
        const uint32_t k = knob - kParamModLevel, o = vze::valOut(k);
        const float lo = fValues[o + 1], hi = fValues[o + 2];
        if (hi <= lo)
            return false;
        const float nv = std::fmax(lo, std::fmin(hi, static_cast<float>(std::lround(v))));
        if (nv == std::round(fValues[o]))
            return false;
        fValues[o] = nv;   // (until the DSP's output says so)
        set(kParamModLevelSet + k, nv);
        return true;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Layout

    static constexpr double kLcdX = 20, kLcdY = 58, kLcdW = 560, kLcdH = 330;   // the bezel
    static constexpr double kScrX = kLcdX + 14, kScrY = kLcdY + 14, kScrW = kLcdW - 28, kScrH = kLcdH - 28;
    static constexpr double kGx0 = kScrX + 24, kGx1 = kScrX + kScrW - 24, kGy0 = kScrY + 58, kGy1 = kScrY + kScrH - 66;   // a graph
    static constexpr double kRowH = 27, kRowsY = kScrY + 42;
    static constexpr uint32_t kRows = 9;
    static constexpr double kDialX = 700, kDialY = 430, kDialR = 58;
    Rect fKey[kKeyCount];

    void layout()
    {
        const double rx = 608, bw = 156, bh = 44, g = 12;   // the right side: 2 x 156 + 12
        fKey[kKeyNormal] = {rx, 78, bw, bh};
        fKey[kKeyCombi] = {rx + bw + g, 78, bw, bh};
        fKey[kKeyOpMem] = {rx, 78 + bh + g, bw, bh};
        fKey[kKeyMulti] = {rx + bw + g, 78 + bh + g, bw, bh};
        const double sw = (2 * bw + g - 3 * 8) / 4;
        for (int k = 0; k < 4; ++k)
        {
            fKey[kKeyPlay + k] = {rx + k * (sw + 8), 214, sw, 44};    // PLAY, MENU 1, MENU 2, DISPLAY
            fKey[kKeyFnPrev + k] = {rx + k * (sw + 8), 292, sw, 44};  // FUNCTION < >, CURSOR up down
        }
        fKey[kKeyMinus] = {792, 388, 64, 52};                         // VALUE - +
        fKey[kKeyPlus] = {792 + 64 + 12, 388, 64, 52};
        const double mw = (kLcdW - 8 * 6) / 9;                        // the module keys, under the LCD
        for (int m = 0; m < 9; ++m)
            fKey[kKeyM1 + m] = {kLcdX + m * (mw + 6), 416, mw, 70};
    }

    // what is at (x, y): a key, the dial (kKeyCount), an LCD row (kKeyCount + 1 + row), else kKeyNone
    int hit(const double x, const double y) const
    {
        for (int k = 0; k < kKeyCount; ++k)
            if (fKey[k].has(x, y) && keyShown(k))
                return k;
        const double dx = x - kDialX, dy = y - kDialY;
        if (dx * dx + dy * dy <= kDialR * kDialR)
            return kKeyCount;
        if (fPage != kPlay && !(fGraphic && curFn().graph != kGraphNone) && x >= kScrX && x < kScrX + kScrW &&
            y >= kRowsY && y < kRowsY + kRows * kRowH)
            return kKeyCount + 1 + static_cast<int>((y - kRowsY) / kRowH);
        return kKeyNone;
    }
    static bool isDial(const int h) { return h == kKeyCount; }
    static int lcdRow(const int h) { return h > kKeyCount ? h - kKeyCount - 1 : -1; }
    bool keyShown(const int k) const { return k != kKeyPitch || fPage != kMenu2; }

    // an LCD row clicked: the cursor goes there; true when it moved
    bool clickRow(const int r)
    {
        Item it[24];
        const uint32_t n = items(it), c = rowsTop(n) + static_cast<uint32_t>(r);
        if (c >= n || c == cursorC())
            return false;
        cursor() = c;
        return true;
    }
    uint32_t rowsTop(const uint32_t n) const
    {
        if (n <= kRows)
            return 0;
        const uint32_t c = cursorC();
        const uint32_t top = c < 1 ? 0 : c - 1;
        return std::min(top, n - kRows);
    }

    // ---- the frame, scaled to the window, centred
    double fWinW = kW, fWinH = kH;
    double scale() const { return std::fmin(fWinW / kW, fWinH / kH); }
    double offX() const { return (fWinW - kW * scale()) / 2; }
    double offY() const { return (fWinH - kH * scale()) / 2; }
    double toX(const double x) const { return (x - offX()) / scale(); }
    double toY(const double y) const { return (y - offY()) / scale(); }

    // ---------------------------------------------------------------------------------------------------------------
    // Drawing

    void draw(cairo_t* const cr, const double w, const double h)
    {
        drawStatic(cr, w, h);
        drawDynamic(cr, w, h);
    }

    void drawStatic(cairo_t* const cr, const double w, const double h)
    {
        fWinW = w;
        fWinH = h;
        cairo_set_source_rgb(cr, 0.07, 0.075, 0.085);
        cairo_paint(cr);
        cairo_save(cr);
        cairo_translate(cr, offX(), offY());
        cairo_scale(cr, scale(), scale());
        roundRect(cr, 6, 6, kW - 12, kH - 12, 10);
        cairo_set_source_rgb(cr, 0.17, 0.175, 0.19);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.92, 0.92, 0.92);
        text(cr, "VZ-riban", 24, 42, 26, -1, true);
        cairo_set_source_rgb(cr, 0.55, 0.57, 0.6);
        text(cr, "iPD SYNTHESIZER", 158, 42, 13, -1, true);
        drawLcd(cr);
        drawKeys(cr);
        drawDial(cr);
        cairo_restore(cr);
    }

    // the notes sounding (top right) and the module keys' level bars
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
            cairo_set_source_rgb(cr, 0.98, 0.66, 0.16);
            text(cr, s, kW - 26, 42, 15, 1, true);
        }
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        if (fPage != kMenu2)
            for (uint32_t m = 0; m < 8; ++m)
            {
                if (!((lay >> (11 + m)) & 1))
                    continue;
                const double frac = levelFrac(fValues[kParamM1Env + m]);
                if (frac <= 0.0)
                    continue;
                const Rect t = barTrack(m);
                cairo_set_source_rgb(cr, 0.98, 0.62, 0.2);
                cairo_rectangle(cr, t.x, t.y + t.h - t.h * frac, t.w, t.h * frac);
                cairo_fill(cr);
            }
        drawEnvPos(cr);
        cairo_restore(cr);
    }

    // the envelope's playheads: a dot for each note, where it is on the graph (env_target, env_pos_1..8: two notes
    // each, vz_slot.inc slot_env_pos), a little translucent so notes on the same spot show darker
    void drawEnvPos(cairo_t* cr)
    {
        if (!fEnvShown || fValues[kParamEnvTarget] != fValues[kParamModule])
            return;
        cairo_set_source_rgba(cr, 1.0, 0.27, 0.78, 0.75);   // magenta (#ff45c8): no other mark is
        for (uint32_t n = 0; n < 16; ++n)
        {
            const uint32_t pos = static_cast<uint32_t>(fValues[kParamEnvPos1 + n / 2]) >> (n & 1 ? 12 : 0) & 0xFFF;
            const uint32_t phase = pos >> 10 & 3;
            const int step = static_cast<int>(pos >> 7 & 7);
            const double f = (pos & 127) / 127.0;
            if (pos == 0 || step >= fEnvEnd)
                continue;
            const Seg& g = fEnvSeg[step];
            double x = g.x0 + (g.x1 - g.x0) * f, y = g.y0 + (g.y1 - g.y0) * f;
            if (phase == 1 && step + 1 == fEnvSus)       // sustained: at the hold's middle
                x = (g.x1 + fEnvHoldX) / 2;
            else if (phase == 3)                         // the fade after the end: down from the end step
            {
                x = fEnvSus == fEnvEnd ? fEnvHoldX : g.x1;   // (a sustain at the end: after its hold)
                y = g.y1 + (fEnvZeroY - g.y1) * f;
            }
            cairo_new_sub_path(cr);
            cairo_arc(cr, x, y, 6, 0, 6.283185307179586);
            cairo_fill(cr);
        }
    }

    Rect barTrack(const uint32_t m) const
    {
        const Rect& k = fKey[kKeyM1 + m];
        return {k.x + k.w - 11, k.y + 12, 5, k.h - 24};
    }

    static double levelFrac(const double env)   // 48 dB
    {
        return env <= 0.0 ? 0.0 : std::fmax(0.0, 1.0 + 20.0 * std::log10(std::fmin(1.0, env)) / 48.0);
    }

    // ---- the LCD (the firmware's colours: the VZ-1's yellow-green backlight, dark dots)
    static void lcd(cairo_t* cr) { cairo_set_source_rgb(cr, 172 / 255.0, 186 / 255.0, 92 / 255.0); }
    static void dot(cairo_t* cr) { cairo_set_source_rgb(cr, 28 / 255.0, 36 / 255.0, 20 / 255.0); }
    static void dim(cairo_t* cr) { cairo_set_source_rgb(cr, 110 / 255.0, 124 / 255.0, 60 / 255.0); }

    static void mono(cairo_t* cr, const char* s, double x, double y, double size, int align = -1)
    {
        cairo_select_font_face(cr, "monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, size);
        cairo_text_extents_t e;
        cairo_text_extents(cr, s, &e);
        const double ax = align < 0 ? x : align == 0 ? x - e.x_advance / 2 : x - e.x_advance;
        cairo_move_to(cr, ax, y);
        cairo_show_text(cr, s);
    }

    void voiceName(char* name) const
    {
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
    }

    void drawLcd(cairo_t* cr)
    {
        roundRect(cr, kLcdX, kLcdY, kLcdW, kLcdH, 8);
        cairo_set_source_rgb(cr, 0.05, 0.05, 0.06);
        cairo_fill(cr);
        cairo_rectangle(cr, kScrX, kScrY, kScrW, kScrH);
        lcd(cr);
        cairo_fill(cr);
        cairo_save(cr);
        cairo_rectangle(cr, kScrX, kScrY, kScrW, kScrH);
        cairo_clip(cr);
        // the top line: where you are
        const int mode = static_cast<int>(fValues[kParamMode]);
        char s[64];
        dot(cr);
        if (fPage == kPlay)
            mono(cr, kEnumMode[mode >= 0 && mode < 4 ? mode : 0], kScrX + 10, kScrY + 26, 18);
        else
        {
            const uint32_t m = menu(), f = fFn[m];
            std::snprintf(s, sizeof s, "MENU %u-%02u %s", m, f, curFn().title);
            mono(cr, s, kScrX + 10, kScrY + 26, 18);
            const uint32_t t = curFn().target;
            if (t == kTargetModule) std::snprintf(s, sizeof s, "M%u", fModule + 1);
            else if (t == kTargetPart) std::snprintf(s, sizeof s, "P%u", fPart + 1);
            else std::snprintf(s, sizeof s, "%s", t == kTargetPitch ? "PITCH" : "");
            mono(cr, s, kScrX + kScrW - 10, kScrY + 26, 18, 1);
        }
        cairo_set_line_width(cr, 2);
        cairo_move_to(cr, kScrX + 6, kScrY + 36);
        cairo_line_to(cr, kScrX + kScrW - 6, kScrY + 36);
        cairo_stroke(cr);

        fEnvShown = false;
        if (fPage == kPlay)
            drawPlay(cr, mode);
        else if (fGraphic && curFn().graph != kGraphNone)
            drawGraph(cr);
        else
            drawRows(cr);
        cairo_restore(cr);
    }

    void row(cairo_t* cr, const double y, const char* l, const char* v, const bool inv)
    {
        if (inv)
        {
            dot(cr);
            cairo_rectangle(cr, kScrX + 4, y, kScrW - 8, kRowH - 2);
            cairo_fill(cr);
            lcd(cr);
        }
        else
            dot(cr);
        mono(cr, l, kScrX + 12, y + 20, 18);
        mono(cr, v, kScrX + kScrW - 14, y + 20, 18, 1);
    }

    void drawRows(cairo_t* cr)
    {
        Item it[24];
        const uint32_t n = items(it), top = rowsTop(n), c = cursorC();
        char v[32];
        for (uint32_t i = top; i < n && i < top + kRows; ++i)
        {
            itemText(it[i], v, sizeof v);
            row(cr, kRowsY + (i - top) * kRowH, it[i].label, v, i == c);
        }
        if (n > kRows)   // a scroll bar
        {
            dim(cr);
            const double h = kRows * kRowH;
            cairo_rectangle(cr, kScrX + kScrW - 5, kRowsY + h * top / n, 3, h * kRows / n);
            cairo_fill(cr);
        }
    }

    void partVoice(const uint32_t k, char* out, const size_t n) const
    {
        const int p = partParam(k, "voice");
        if (p < 0)   // part 1: the plugin's own voice
        {
            voiceName(out);
            return;
        }
        const int e = static_cast<int>(fValues[p] - kParams[p].min);
        std::snprintf(out, n, "%s", e >= 0 && e < static_cast<int>(kParams[p].enumCount) ? kParams[p].enumLabels[e] : "?");
    }
    int partValue(const uint32_t k, const char* what) const
    {
        const int p = partParam(k, what);
        return p < 0 ? 0 : static_cast<int>(fValues[p]);
    }

    void drawPlay(cairo_t* cr, const int mode)
    {
        char s[64], name[40];
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        dot(cr);
        if (mode == 0)   // NORMAL
        {
            voiceName(name);
            mono(cr, name, kScrX + 16, kScrY + 106, 46);
            static const char* const MN[3] = {"MIX", "PHS", "RNG"};
            for (uint32_t k = 0; k < 4; ++k)
            {
                uint32_t md = (lay >> (2 * k)) & 3;
                if (md > 2) md = 0;
                std::snprintf(s, sizeof s, "%c:%s%s", 'A' + k, MN[md], k < 3 && ((lay >> (8 + k)) & 1) ? ">" : "");
                mono(cr, s, kScrX + 16 + k * 128, kScrY + 166, 18);
            }
            std::snprintf(s, sizeof s, "OCT %+d  BEND %d  LEVEL %d", static_cast<int>(fValues[kParamOctave]),
                          static_cast<int>(fValues[kParamBend]), static_cast<int>(fValues[kParamLevel]));
            mono(cr, s, kScrX + 16, kScrY + 206, 18);
            dim(cr);
            mono(cr, "MENU 1 OR M1..M8, PITCH: EDIT THE VOICE", kScrX + 16, kScrY + kScrH - 14, 14);
            return;
        }
        if (mode == 1 || mode == 2)   // COMBINATION, OPERATION MEMORY: the key assign and the 4 patches
        {
            const int ka = static_cast<int>(fValues[kParamKeyAssign]);
            std::snprintf(s, sizeof s, "KEY ASSIGN %s", ka >= 0 && ka < 9 ? kEnumKeyAssign[ka] : "?");
            mono(cr, s, kScrX + 12, kScrY + 66, 18);
            for (uint32_t k = 0; k < 4; ++k)
            {
                partVoice(k, name, sizeof name);
                char lv[16];
                std::snprintf(lv, sizeof lv, "LV %d", partValue(k, "level"));
                std::snprintf(s, sizeof s, "%u: %s", k + 1, name);
                row(cr, kScrY + 84 + k * 32, s, lv, false);
            }
            dim(cr);
            mono(cr, "MENU 2: KEY ASSIGN, SPLIT, PARTS", kScrX + 16, kScrY + kScrH - 14, 14);
            return;
        }
        mono(cr, "AREA VOICE            CH POLY LV", kScrX + 12, kScrY + 62, 16);   // MULTI CHANNEL
        for (uint32_t k = 0; k < 8; ++k)
        {
            partVoice(k, name, sizeof name);
            std::snprintf(s, sizeof s, "%u    %-17.17s %2d  %2d  %2d", k + 1, name, partValue(k, "ch"),
                          partValue(k, "poly"), partValue(k, "level"));
            mono(cr, s, kScrX + 12, kScrY + 90 + k * 25, 16);
        }
    }

    // ---- the graphs (as the firmware's draw_lines_graph, draw_env_graph, draw_kf_graph, draw_vel_graph)
    float out(const uint32_t knob, const uint32_t which = 0) const { return fValues[vze::valOut(knob - kParamModLevel) + which]; }

    void drawGraph(cairo_t* cr)
    {
        Item it[24];
        const uint32_t n = items(it), c = cursorC() < n ? cursorC() : 0;
        const double x0 = kGx0, x1 = kGx1, y0 = kGy0, y1 = kGy1;
        fNodeCount = 0;
        switch (curFn().graph)
        {
        case kGraphLines: drawLinesGraph(cr, kScrX + 100, kScrY + 60); break;
        case kGraphEnv: drawEnvGraph(cr, x0, y0, x1, y1, c); break;
        case kGraphKf: case kGraphKfr: drawKfGraph(cr, x0, y0, x1, y1, c); break;
        case kGraphVel: drawVelGraph(cr, x0, y0, x1, y1); break;
        default: break;
        }
        if (n > 0)   // the cursor's parameter, below
        {
            char v[32];
            itemText(it[c], v, sizeof v);
            row(cr, kScrY + kScrH - kRowH - 4, it[c].label, v, true);
        }
    }

    void drawLinesGraph(cairo_t* cr, const double x0, const double y0)
    {
        static const char* const MN[3] = {"MIX", "PHASE", "RING"};
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        cairo_set_line_width(cr, 2);
        char s[8];
        for (uint32_t l = 0; l < 4; ++l)
        {
            const double y = y0 + l * 52;
            uint32_t mode = (lay >> (2 * l)) & 3;
            if (mode > 2) mode = 0;
            for (uint32_t k = 0; k < 2; ++k)
            {
                const uint32_t m = 2 * l + k;
                const double bx = x0 + k * 140;
                if ((lay >> (11 + m)) & 1) dot(cr); else dim(cr);
                cairo_rectangle(cr, bx, y, 70, 32);
                cairo_fill(cr);
                lcd(cr);
                std::snprintf(s, sizeof s, "M%u", m + 1);
                mono(cr, s, bx + 35, y + 23, 18, 0);
            }
            dot(cr);
            mono(cr, MN[mode], x0 + 105, y - 4, 14, 0);
            cairo_move_to(cr, x0 + 70, y + 16);
            cairo_line_to(cr, x0 + 140, y + 16);
            cairo_stroke(cr);
            cairo_move_to(cr, x0 + 210, y + 16);
            if (l < 3 && ((lay >> (8 + l)) & 1))   // EXT PHASE: into the next line
            {
                cairo_line_to(cr, x0 + 250, y + 16);
                cairo_line_to(cr, x0 + 250, y + 68);
                cairo_line_to(cr, x0 + 210, y + 68);
                cairo_stroke(cr);
                mono(cr, "EXT", x0 + 262, y + 46, 16);
            }
            else
            {
                cairo_line_to(cr, x0 + 300, y + 16);
                cairo_stroke(cr);
                std::snprintf(s, sizeof s, "%c", 'A' + l);
                mono(cr, s, x0 + 312, y + 23, 18);
            }
        }
    }

    static constexpr double kEnvHold = 24;   // the sustain's hold, in units
    double envLen(const int s) const { return 4 + (99 - out(kParamEnvRate1 + 2 * s)) * 22 / 99; }   // a step's width
    double envUnits() const
    {
        const int end = std::max(1, std::min(8, static_cast<int>(out(kParamEnvEnd))));
        const int sus = static_cast<int>(out(kParamEnvSustain));
        double units = sus >= 1 && sus <= end ? kEnvHold : 0;
        for (int s = 0; s < end; ++s)
            units += envLen(s);
        return units;
    }

    void drawEnvGraph(cairo_t* cr, const double x0, const double y0, const double x1, const double y1, const uint32_t cur)
    {
        const bool pitch = out(kParamEnvLevel1, 1) < 0;   // PITCH: -63..63
        const int end = std::max(1, std::min(8, static_cast<int>(out(kParamEnvEnd))));
        const int sus = static_cast<int>(out(kParamEnvSustain));
        const int curStep = cur < 16 ? static_cast<int>(cur / 2) : -1;
        const double hold = kEnvHold;
        auto len = [&](const int s) { return envLen(s); };
        const double units = fDragNode >= 0 ? fDragUnits : envUnits();   // (dragged: the scale holds)
        const double sx = (x1 - x0) / std::fmax(units, 1), mid = (y0 + y1) / 2;
        auto ly = [&](const double l) { return pitch ? mid - l * (y1 - y0) / 128 : y1 - l * (y1 - y0) / 99; };
        dim(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, x0, y1); cairo_line_to(cr, x1, y1);
        if (pitch) { cairo_move_to(cr, x0, mid); cairo_line_to(cr, x1, mid); }
        cairo_stroke(cr);
        double px = x0, py = ly(0);
        char s[8];
        for (int st = 0; st < end; ++st)
        {
            const double nx = px + len(st) * sx, ny = ly(out(kParamEnvLevel1 + 2 * st));
            dot(cr);
            cairo_set_line_width(cr, st == curStep ? 5 : 2.5);
            cairo_move_to(cr, px, py);
            cairo_line_to(cr, nx, ny);
            cairo_stroke(cr);
            const double r = st == fDragNode ? 6 : 3.5;
            cairo_rectangle(cr, nx - r, ny - r, 2 * r, 2 * r);
            cairo_fill(cr);
            fNodes[fNodeCount++] = {nx, ny, px};
            fEnvSeg[st] = {px, py, nx, ny};
            std::snprintf(s, sizeof s, "%d", st + 1);
            mono(cr, s, (px + nx) / 2, y1 + 18, 14, 0);
            px = nx;
            py = ny;
            if (st + 1 == sus)   // the sustain: held there until the key goes up
            {
                const double dash[] = {5, 4};
                cairo_set_dash(cr, dash, 2, 0);
                cairo_set_line_width(cr, 2);
                cairo_move_to(cr, px, py);
                cairo_line_to(cr, px + hold * sx, py);
                cairo_stroke(cr);
                cairo_set_dash(cr, nullptr, 0, 0);
                mono(cr, "SUS", px + hold * sx / 2, py - 8, 13, 0);
                px += hold * sx;
                fEnvHoldX = px;
            }
        }
        fEnvShown = true;
        fEnvSus = sus >= 1 && sus <= end ? sus : 0;
        fEnvEnd = end;
        fEnvZeroY = ly(0);
        std::snprintf(s, sizeof s, "END %d", end);
        mono(cr, s, x1, y0 - 6, 14, 1);
    }

    void drawKfGraph(cairo_t* cr, const double x0, const double y0, const double x1, const double y1, const uint32_t cur)
    {
        const uint32_t key1 = curFn().graph == kGraphKfr ? kParamKfrKey1 : kParamKfKey1;
        const double top = std::fmax(1.0f, out(key1 + 1, 2));
        dim(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, x0, y1); cairo_line_to(cr, x1, y1);
        cairo_stroke(cr);
        char s[8];
        for (int o = 1; o <= 9; o += 2)   // C0, C2, .. C8
        {
            const double x = x0 + 12 * (o + 1) * (x1 - x0) / 127;
            std::snprintf(s, sizeof s, "C%d", o - 1);
            mono(cr, s, x, y1 + 18, 13, 0);
        }
        dot(cr);
        cairo_set_line_width(cr, 2.5);
        double px = x0, py = 0;
        for (uint32_t p = 0; p < 6; ++p)
        {
            const double x = x0 + out(key1 + 2 * p) * (x1 - x0) / 127, y = y1 - out(key1 + 2 * p + 1) * (y1 - y0) / top;
            cairo_move_to(cr, p == 0 ? x0 : px, p == 0 ? y : py);
            cairo_line_to(cr, x, y);
            cairo_stroke(cr);
            const double r = p == cur / 2 ? 6 : 3.5;
            cairo_rectangle(cr, x - r, y - r, 2 * r, 2 * r);
            cairo_fill(cr);
            fNodes[fNodeCount++] = {x, y, 0};
            px = x;
            py = y;
        }
        cairo_move_to(cr, px, py);
        cairo_line_to(cr, x1, py);
        cairo_stroke(cr);
    }

    // the firmware's velocity curves (tools/gen_vz_tables.py, VZ_VELCURVE): 1 linear, 2..4 convex, 5..7 concave, 8 S
    static double velCurve(const int c, const double v)
    {
        const double x = v / 127;
        switch (c)
        {
        case 1: return x;
        case 2: case 3: case 4: return 1 - std::pow(1 - x, c);
        case 5: case 6: case 7: return std::pow(x, c - 3);
        default: return 0.5 - 0.5 * std::cos(M_PI * x);
        }
    }

    void drawVelGraph(cairo_t* cr, const double x0, const double y0, const double x1, const double y1)
    {
        const bool rate = fFn[1] == 17;
        const int c = static_cast<int>(out(rate ? kParamVelRateCurve : kParamVelCurve));
        const double sens = out(rate ? kParamVelRateSens : kParamVelSens) / 31.0;
        dim(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_move_to(cr, x0, y1); cairo_line_to(cr, x1, y1);
        cairo_move_to(cr, x0, y0); cairo_line_to(cr, x0, y1);
        cairo_stroke(cr);
        // the curve (thin), and what it does at this sensitivity (thick): the level by velocity, or how much faster
        for (int pass = 0; pass < 2; ++pass)
        {
            if (pass == 0) dim(cr); else dot(cr);
            cairo_set_line_width(cr, pass ? 3 : 1.5);
            for (int v = 0; v <= 128; v += 4)
            {
                const double f = velCurve(c, std::min(v, 127));
                const double y = pass == 0 ? f : rate ? f * sens : 1 - (1 - f) * sens;
                const double px = x0 + std::min(v, 127) * (x1 - x0) / 127, py = y1 - y * (y1 - y0);
                if (v == 0) cairo_move_to(cr, px, py); else cairo_line_to(cr, px, py);
            }
            cairo_stroke(cr);
        }
        dot(cr);
        mono(cr, rate ? "FASTER" : "LEVEL", x0 + 8, y0 + 6, 13);
        mono(cr, "VELOCITY", x1, y1 + 18, 13, 1);
    }

    // ---- the keys
    static void keyFace(cairo_t* cr, const Rect& r, const bool lit, const bool led)
    {
        roundRect(cr, r.x, r.y, r.w, r.h, 6);
        cairo_set_source_rgb(cr, 0.28, 0.29, 0.31);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.1, 0.1, 0.11);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
        if (led)
        {
            cairo_rectangle(cr, r.x + 8, r.y + 7, 16, 5);
            if (lit) cairo_set_source_rgb(cr, 1.0, 0.55, 0.12); else cairo_set_source_rgb(cr, 0.2, 0.12, 0.08);
            cairo_fill(cr);
        }
    }

    bool keySelected(const int k) const   // the module / part being edited
    {
        if (k < kKeyM1)
            return false;
        if (fPage == kMenu2)
            return k < kKeyPitch && static_cast<uint32_t>(k - kKeyM1) == fPart && curFn().target == kTargetPart;
        if (fPage != kMenu1)
            return false;
        if (k == kKeyPitch)
            return curFn().target == kTargetPitch;
        return curFn().target == kTargetModule && static_cast<uint32_t>(k - kKeyM1) == fModule;
    }

    void drawKeys(cairo_t* cr)
    {
        static const char* const NAME[kKeyCount] = {
            "NORMAL", "COMBINATION", "OPERATION MEM", "MULTI CHANNEL", "PLAY", "MENU 1", "MENU 2", "DISPLAY",
            "", "", "", "", "\xe2\x80\x93", "+",   // (the arrows are drawn: not every font has them)
            "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "PITCH"};
        const int mode = static_cast<int>(fValues[kParamMode]);
        const uint32_t lay = static_cast<uint32_t>(fValues[kParamLayout]);
        cairo_set_source_rgb(cr, 0.6, 0.62, 0.65);
        text(cr, "MODE", fKey[kKeyNormal].x, 70, 12, -1, true);
        text(cr, "FUNCTION", fKey[kKeyFnPrev].x, 284, 12, -1, true);
        text(cr, "CURSOR", fKey[kKeyCurUp].x, 284, 12, -1, true);
        text(cr, "VALUE", fKey[kKeyMinus].x, 380, 12, -1, true);
        text(cr, fPage == kMenu2 ? "PART" : "MODULE", kLcdX, 408, 12, -1, true);
        for (int k = 0; k < kKeyCount; ++k)
        {
            if (!keyShown(k))
                continue;
            const Rect& r = fKey[k];
            bool led = true, lit = false;
            if (k <= kKeyMulti) lit = mode == k - kKeyNormal;
            else if (k == kKeyPlay) lit = fPage == kPlay;
            else if (k == kKeyMenu1) lit = fPage == kMenu1;
            else if (k == kKeyMenu2) lit = fPage == kMenu2;
            else if (k == kKeyDisplay) lit = fGraphic;
            else if (k >= kKeyM1 && k < kKeyPitch && fPage != kMenu2)
                lit = ((lay >> (11 + (k - kKeyM1))) & 1) != 0;   // the module is on
            else led = false;
            keyFace(cr, r, lit, led);
            if (keySelected(k))
            {
                roundRect(cr, r.x - 3, r.y - 3, r.w + 6, r.h + 6, 8);
                cairo_set_source_rgb(cr, 1.0, 0.62, 0.15);
                cairo_set_line_width(cr, 3);
                cairo_stroke(cr);
            }
            char lbl[8];
            const char* name = NAME[k];
            if (fPage == kMenu2 && k >= kKeyM1 && k < kKeyPitch)
            {
                std::snprintf(lbl, sizeof lbl, "P%d", k - kKeyM1 + 1);
                name = lbl;
            }
            cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
            if (k >= kKeyM1)
            {
                const bool bar = k < kKeyPitch && fPage != kMenu2;
                text(cr, name, r.x + (bar ? (r.w - 10) / 2 : r.w / 2), r.y + r.h / 2 + 7, k == kKeyPitch ? 14 : 18, 0, true);
                if (bar)   // the level bar's track
                {
                    const Rect t = barTrack(static_cast<uint32_t>(k - kKeyM1));
                    cairo_set_source_rgb(cr, 0.12, 0.12, 0.13);
                    cairo_rectangle(cr, t.x, t.y, t.w, t.h);
                    cairo_fill(cr);
                }
            }
            else if (k >= kKeyFnPrev && k <= kKeyCurDown)   // an arrow: left, right, up, down
            {
                const double cx = r.x + r.w / 2, cy = r.y + r.h / 2, a = 9;
                static const double dir[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
                const double dx = dir[k - kKeyFnPrev][0], dy = dir[k - kKeyFnPrev][1];
                cairo_move_to(cr, cx + dx * a, cy + dy * a);
                cairo_line_to(cr, cx - dx * a + dy * a, cy - dy * a + dx * a);
                cairo_line_to(cr, cx - dx * a - dy * a, cy - dy * a - dx * a);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
            else
            {
                const bool arrow = k >= kKeyMinus;
                text(cr, name, r.x + r.w / 2, r.y + r.h / 2 + (led ? 10 : 7), arrow ? 22 : std::strlen(name) > 10 ? 13 : 14, 0, true);
            }
        }
    }

    void drawDial(cairo_t* cr)
    {
        cairo_new_path(cr);
        cairo_arc(cr, kDialX, kDialY, kDialR, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 0.09, 0.09, 0.1);
        cairo_fill(cr);
        cairo_new_path(cr);
        cairo_arc(cr, kDialX, kDialY, kDialR - 7, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 0.3, 0.31, 0.33);
        cairo_fill(cr);
        for (int k = 0; k < 12; ++k)   // the grip
        {
            const double a = k * M_PI / 6;
            cairo_new_path(cr);
            cairo_arc(cr, kDialX + std::cos(a) * (kDialR - 18), kDialY + std::sin(a) * (kDialR - 18), 4, 0, 2 * M_PI);
            cairo_set_source_rgb(cr, 0.2, 0.2, 0.22);
            cairo_fill(cr);
        }
        cairo_set_source_rgb(cr, 0.6, 0.62, 0.65);
        text(cr, "VALUE: drag or scroll", kDialX, kDialY - kDialR - 10, 12, 0, true);
    }

    // ---- helpers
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

    static void roundRect(cairo_t* cr, double x, double y, double w, double h, double r)
    {
        cairo_new_sub_path(cr);
        cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
        cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
        cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
        cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
        cairo_close_path(cr);
    }
};

END_NAMESPACE_DISTRHO
