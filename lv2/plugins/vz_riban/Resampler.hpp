/*
 * VZ-riban - sample rate conversion from the engine's 44.1 kHz to the host's rate.
 *
 * Windowed sinc (Blackman-Harris, 2 x kTaps taps), its coefficients tabled for kPhases fractional positions and
 * interpolated linearly between them. The cutoff is a little under the lower of the two Nyquist frequencies.
 * At 44.1 kHz it is a plain copy (no latency); otherwise the latency is kTaps input samples (~0.36 ms).
 * setRates() allocates (call it from sampleRateChanged / the constructor); next() is RT-safe.
 *
 * Copyright (C) 2026 riban
 * License: GPL-3.0-only
 */

#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

class Resampler
{
public:
    static constexpr int kTaps = 16;      // each side
    static constexpr int kPhases = 256;
    static constexpr uint32_t kWindow = 2 * kTaps;   // the inputs an output depends on

    void setRates(const double inRate, const double outRate)
    {
        fBypass = std::fabs(inRate - outRate) < 0.5;
        fStep = inRate / outRate;
        const double cutoff = 0.92 * std::fmin(1.0, outRate / inRate);   // of the input's Nyquist
        fTable.assign(static_cast<size_t>(kPhases + 1) * 2 * kTaps, 0.0f);
        for (int p = 0; p <= kPhases; ++p)
        {
            const double frac = static_cast<double>(p) / kPhases;
            for (int j = 0; j < 2 * kTaps; ++j)
            {
                const double d = frac - static_cast<double>(j - (kTaps - 1));   // from input sample j to the output
                const double x = M_PI * cutoff * d;
                const double sinc = std::fabs(x) < 1e-9 ? 1.0 : std::sin(x) / x;
                const double w = (d + kTaps) / (2.0 * kTaps);                    // 0..1 over the window
                const double win = w <= 0.0 || w >= 1.0 ? 0.0
                    : 0.35875 - 0.48829 * std::cos(2 * M_PI * w) + 0.14128 * std::cos(4 * M_PI * w)
                      - 0.01168 * std::cos(6 * M_PI * w);
                fTable[static_cast<size_t>(p) * 2 * kTaps + j] = static_cast<float>(cutoff * sinc * win);
            }
        }
        reset();
    }

    void reset()
    {
        std::memset(fHist, 0, sizeof fHist);
        fPos = 0;
        fPhase = 1.0;   // the first output takes one input
    }

    // The next output sample; `input` gives the next input sample each time it is called (an engine sample)
    template <class Source> float next(Source& input)
    {
        if (fBypass)
            return input();
        while (fPhase >= 1.0)
        {
            const float x = input();
            fHist[fPos] = fHist[fPos + 2 * kTaps] = x;   // twice: the window is always contiguous
            fPos = (fPos + 1) % (2 * kTaps);
            fPhase -= 1.0;
        }
        // the window: the 2 x kTaps newest inputs, oldest first; the output lies between its kTaps-1 and kTaps
        const float* const h = fHist + fPos;
        const double fp = fPhase * kPhases;
        const int p = static_cast<int>(fp);
        const float t = static_cast<float>(fp - p);
        const float* const c0 = &fTable[static_cast<size_t>(p) * 2 * kTaps];
        const float* const c1 = c0 + 2 * kTaps;
        float y = 0.0f;
        for (int j = 0; j < 2 * kTaps; ++j)
            y += h[j] * (c0[j] + t * (c1[j] - c0[j]));
        fPhase += fStep;
        return y;
    }

    // `frames` outputs skipped: the inputs they would take are taken (and kept in the window) but not filtered.
    // For silence: the caller writes the zeros
    template <class Source> void skip(const uint32_t frames, Source& input)
    {
        if (fBypass)
        {
            for (uint32_t i = 0; i < frames; ++i)
                input();
            return;
        }
        for (uint32_t i = 0; i < frames; ++i)
        {
            while (fPhase >= 1.0)
            {
                const float x = input();
                fHist[fPos] = fHist[fPos + 2 * kTaps] = x;
                fPos = (fPos + 1) % (2 * kTaps);
                fPhase -= 1.0;
            }
            fPhase += fStep;
        }
    }

private:
    bool fBypass = true;
    double fStep = 1.0, fPhase = 1.0;
    std::vector<float> fTable;
    float fHist[4 * kTaps] = {};
    int fPos = 0;
};
