// SPDX-License-Identifier: GPL-3.0-only
// VZ-riban LV2: the native GUI's view (VZView.hpp) drawn to PNGs, with a voice and some notes sounding:
// OUT.png MENU 1-09 DCA ENVELOPE on M2, and beside it OUT-play.png (NORMAL play), OUT-graph.png (OUT.png with
// DISPLAY), OUT-vel.png (MENU 1-12 with DISPLAY), OUT-lines.png (MENU 1-00 with DISPLAY), OUT-multi.png (MULTI play)
//   gui_shot OUT.png [WIDTH HEIGHT]
#include "VZView.hpp"

#include <cstdlib>
#include <string>

static bool shot(DISTRHO_NAMESPACE::VZView& v, const std::string& path, const int w, const int h)
{
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t* cr = cairo_create(s);
    v.draw(cr, w, h);
    cairo_destroy(cr);
    const bool ok = cairo_surface_write_to_png(s, path.c_str()) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(s);
    return ok;
}

static void paint(DISTRHO_NAMESPACE::VZView& v)   // drawn, not saved: where the graph's nodes are
{
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, static_cast<int>(DISTRHO_NAMESPACE::kW), static_cast<int>(DISTRHO_NAMESPACE::kH));
    cairo_t* cr = cairo_create(s);
    v.draw(cr, DISTRHO_NAMESPACE::kW, DISTRHO_NAMESPACE::kH);
    cairo_destroy(cr);
    cairo_surface_destroy(s);
}

int main(int argc, char** argv)
{
    using namespace DISTRHO_NAMESPACE;
    if (argc < 2) { std::fprintf(stderr, "usage: gui_shot OUT.png [WIDTH HEIGHT]\n"); return 2; }
    const int w = argc > 3 ? std::atoi(argv[2]) : 960, h = argc > 3 ? std::atoi(argv[3]) : static_cast<int>(kH);
    VZView v;
    const char* name = "CELLO SOLO  ";
    for (uint32_t k = 0; k < 4; ++k)
    {
        uint32_t x = 0;
        for (uint32_t c = 0; c < 3; ++c) x = x << 7 | static_cast<uint8_t>(name[3 * k + c]);
        v.fValues[kParamName1 + k] = static_cast<float>(x);
    }
    v.fValues[kParamNotes] = 3;
    v.fValues[kParamLayout] = static_cast<float>(1 | (2 << 4) | (1 << 8) | (0x7F << 11));
    const float env[8] = {1.0f, 0.5f, 0.1f, 0.02f, 0.003f, 0.0f, 0.3f, 0.0f};
    for (uint32_t m = 0; m < 8; ++m) v.fValues[kParamM1Env + m] = env[m];
    v.fValues[kParamLineA] = 1; v.fValues[kParamLineC] = 2; v.fValues[kParamExtAb] = 1;
    v.fValues[kParamVibDepth] = 30; v.fValues[kParamVibRate] = 60;
    // the module editor on M2, as the DSP shows it: a voice with M2 at level 80, SAW3, an envelope
    uint8_t voice[336] = {};
    voice[175 + 1] = 99 - 80; voice[1] = 3 << 3; voice[6 + 2] = 0x80 | 7; voice[5 + 2] = 20 << 2;
    for (uint32_t st = 0; st < 8; ++st)
    {
        voice[21 + 18 * st + 1] = static_cast<uint8_t>(127 - 12 * st);
        voice[30 + 18 * st + 1] = static_cast<uint8_t>(st < 4 ? 28 + 99 - 20 * st : 0);
    }
    voice[30 + 18 * 2 + 1] |= 0x80;
    voice[165 + 1] = 4 << 4;
    for (uint32_t pt = 0; pt < 6; ++pt) { voice[184 + 12 + 2 * pt] = static_cast<uint8_t>(24 + 18 * pt); voice[184 + 12 + 2 * pt + 1] = 0; }
    v.fValues[kParamModule] = 1;
    for (uint32_t k = 0; k < vze::kDynCount; ++k)
    {
        int32_t lo, hi;
        vze::range(voice, vze::kDyn[k], 1, lo, hi);
        v.fValues[vze::valOut(k)] = static_cast<float>(lo == hi ? 0 : vze::get(voice, vze::kDyn[k], 1));
        v.fValues[vze::valOut(k) + 1] = static_cast<float>(lo);
        v.fValues[vze::valOut(k) + 2] = static_cast<float>(hi);
    }
    VZView t = v;                      // (the keys' checks, below, from here)
    const std::string out = argv[1], base = out.size() > 4 ? out.substr(0, out.size() - 4) : out;
    bool ok = true;
    ok &= shot(v, base + "-play.png", w, h);
    v.press(VZView::kKeyM1 + 1);       // M2: MENU 1-09 DCA ENVELOPE
    v.fCur[1][9] = 5;                  // at LEVEL 3
    ok &= shot(v, out, w, h);
    v.press(VZView::kKeyDisplay);
    ok &= shot(v, base + "-graph.png", w, h);
    VZView g = v;                      // (the graph drags' checks, below, from here)
    // the playheads (env_target, env_pos_1..8): M2's notes in the attack, step 2, held at the sustain (two),
    // released in step 4, and fading after the end
    auto field = [](uint32_t phase, uint32_t step, uint32_t frac) { return phase << 10 | step << 7 | frac; };
    v.fValues[kParamEnvTarget] = 1;
    v.fValues[kParamEnvPos1] = static_cast<float>(field(0, 0, 76) | field(0, 1, 51) << 12);
    v.fValues[kParamEnvPos2] = static_cast<float>(field(1, 2, 127) << 12);
    v.fValues[kParamEnvPos3] = static_cast<float>(field(1, 2, 127));
    v.fValues[kParamEnvPos4] = static_cast<float>(field(0, 3, 64));
    v.fValues[kParamEnvPos5] = static_cast<float>(field(3, 4, 64) << 12);
    ok &= shot(v, base + "-graph-pos.png", w, h);
    for (uint32_t k = 0; k < 8; ++k) v.fValues[kParamEnvPos1 + k] = 0;
    v.fFn[1] = 12;                     // DCA VEL LEVEL
    v.fValues[vze::valOut(kParamVelCurve - kParamModLevel)] = 3;
    v.fValues[vze::valOut(kParamVelSens - kParamModLevel)] = 24;
    ok &= shot(v, base + "-vel.png", w, h);
    v.fFn[1] = 0;                      // LINE
    ok &= shot(v, base + "-lines.png", w, h);
    v.press(VZView::kKeyPlay);
    v.press(VZView::kKeyMulti);
    ok &= shot(v, base + "-multi.png", w, h);
    if (!ok)
        return 1;

    // the keys: what they set, as a host sees it
    struct Rec : VZView::Host
    {
        uint32_t i = 0xFFFFFFFF; float x = 0; int n = 0;
        void set(uint32_t index, float value) override { i = index; x = value; ++n; }
    } rec;
    t.fHost = &rec;
    int bad = 0;
    auto check = [&](const bool c, const char* what) { if (!c) { std::fprintf(stderr, "FAIL  GUI: %s\n", what); ++bad; } };
    t.press(VZView::kKeyPitch);
    check(t.fPage == VZView::kMenu1 && t.fFn[1] == 3 && rec.i == kParamModule && rec.x == 8, "PITCH: MENU 1-03 DCO ENVELOPE, Module PITCH");
    t.press(VZView::kKeyM1 + 2);
    check(t.fFn[1] == 9 && rec.i == kParamModule && rec.x == 2, "M3: MENU 1-09 DCA ENVELOPE, Module M3");
    t.fValues[kParamModule] = 1;       // (the outputs are M2's)
    t.fModule = 1;
    t.press(VZView::kKeyCurDown); t.press(VZView::kKeyCurDown); t.press(VZView::kKeyCurDown);
    const float was = t.fValues[vze::valOut(kParamEnvLevel2 - kParamModLevel)];
    t.press(VZView::kKeyPlus);
    check(rec.i == kParamModLevelSet + (kParamEnvLevel2 - kParamModLevel) && rec.x == was + 1, "+ on LEVEL 2: env_level_2_set");
    rec.n = 0;
    t.press(VZView::kKeyFnPrev);   // 08 OCTAVE
    t.press(VZView::kKeyMinus);
    check(t.fFn[1] == 8 && rec.i == kParamOctave && rec.x == -1 && rec.n == 1, "FUNCTION < then -: OCTAVE -1");
    t.fFn[1] = 17;                     // VEL RATE: a step's bit
    t.fCur[1][17] = 2 + 3;
    const int mask = static_cast<int>(t.fValues[vze::valOut(kParamEnvVelRate - kParamModLevel)]);
    t.press(VZView::kKeyPlus);
    check(rec.i == kParamModLevelSet + (kParamEnvVelRate - kParamModLevel) && static_cast<int>(rec.x) == (mask | 8), "VEL RATE STEP 4 ON");
    t.press(VZView::kKeyMenu2);
    t.press(VZView::kKeyM1 + 3);
    t.press(VZView::kKeyCurDown);
    t.press(VZView::kKeyPlus);
    check(t.fFn[2] == 3 && rec.i == kParamP4Ch, "MENU 2, P4, MIDI CH +");
    t.press(VZView::kKeyCombi);
    check(rec.i == kParamMode && rec.x == 1, "COMBINATION");

    // the graphs: dragging a node (in the 960 x 520 frame)
    g.fHost = &rec;
    paint(g);
    check(g.fNodeCount == static_cast<uint32_t>(g.out(kParamEnvEnd)) && g.fNodeCount >= 3, "DCA ENVELOPE graph: a node a step, to END");
    const VZView::Node n3 = g.fNodes[2];
    check(g.nodeAt(n3.x + 3, n3.y - 3) == 2 && g.nodeAt(n3.x + 60, n3.y + 60) != 2, "a press near step 3 takes it");
    g.grabNode(2);
    check(g.cursorC() == 5, "step 3 taken: the cursor on LEVEL 3");
    const float l3 = g.fValues[vze::valOut(kParamEnvLevel3 - kParamModLevel)];
    rec.n = 0;
    check(g.dragNode(n3.x, n3.y - 30) && rec.i == kParamModLevelSet + (kParamEnvLevel3 - kParamModLevel) && rec.x > l3,
          "step 3 dragged up: env_level_3_set higher");
    const float r3 = g.fValues[vze::valOut(kParamEnvRate3 - kParamModLevel)];
    check(g.dragNode(n3.x + 30, n3.y - 30) && rec.i == kParamModLevelSet + (kParamEnvRate3 - kParamModLevel) && rec.x < r3 &&
          g.cursorC() == 4, "step 3 dragged right: env_rate_3_set slower, the cursor on RATE 3");
    check(!g.dragNode(n3.x + 30, n3.y - 30), "no move: nothing set");
    g.releaseNode();
    g.fFn[1] = 11;                     // DCA KF LEVEL
    paint(g);
    check(g.fNodeCount == 6, "DCA KF LEVEL graph: 6 nodes");
    g.grabNode(0);
    g.dragNode(VZView::kGx1, g.fNodes[0].y);
    check(rec.i == kParamModLevelSet + (kParamKfKey1 - kParamModLevel) &&
          rec.x == g.fValues[vze::valOut(kParamKfKey2 - kParamModLevel)], "KF point 1 dragged past point 2: stops at its key");
    g.releaseNode();
    g.fFn[1] = 12;                     // DCA VEL LEVEL: no nodes
    paint(g);
    check(g.nodeAt(VZView::kGx0, VZView::kGy1) < 0, "DCA VEL LEVEL: nothing to drag");
    std::printf("%s    GUI keys and graph drags (%d failed)\n", bad ? "FAIL" : "ok", bad);
    return bad ? 1 : 0;
}
