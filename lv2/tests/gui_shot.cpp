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
    v.fValues[kParamM2Level] = 80; v.fValues[kParamM2Wave] = 3; v.fValues[kParamM3Coarse] = -12; v.fValues[kParamM3Fine] = 20;
    v.fValues[kParamVibDepth] = 30; v.fValues[kParamVibRate] = 60;
    v.fValues[kParamEditTarget] = 1; v.fValues[kParamEditStep] = 3;   // M2 ENVELOPE step 3, as the DSP shows it
    const float edit[4][3] = {{45, 0, 99}, {72, 0, 99}, {1, 0, 1}, {5, 1, 8}};
    for (uint32_t k = 0; k < 4; ++k)
        for (uint32_t j = 0; j < 3; ++j) v.fValues[kParamEdit1Val + 3 * k + j] = edit[k][j];
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t* cr = cairo_create(s);
    v.draw(cr, w, h);
    cairo_destroy(cr);
    const int ok = cairo_surface_write_to_png(s, argv[1]) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(s);
    return ok ? 0 : 1;
}
