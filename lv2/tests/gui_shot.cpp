// SPDX-License-Identifier: GPL-3.0-only
// VZ-riban LV2: the native GUI's view (VZView.hpp) drawn to a PNG, with a voice and some notes sounding.
//   gui_shot OUT.png [WIDTH HEIGHT]
#include "VZView.hpp"

#include <cstdlib>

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
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t* cr = cairo_create(s);
    v.draw(cr, w, h);
    cairo_destroy(cr);
    const int ok = cairo_surface_write_to_png(s, argv[1]) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(s);
    return ok ? 0 : 1;
}
