/* SPDX-License-Identifier: GPL-3.0-only */
/* Unit checks of the VZ engine on the host: pitch (A4 = 442 Hz), detune, fixed pitch, envelope sustain/release,
 * line routing (a muted line stays silent, EXT PHASE does not sound), the data decode of the INIT voice.
 *   cc -O2 -Wall -Ifirmware/src -Ifirmware/gen -o build/host/vz_unit_test tests/vz_unit_test.c && build/host/vz_unit_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vz_engine.h"
#include "vz_bank_init.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static vz_patch_t P;
static uint8_t raw[336];
static int32_t buf[2 * 44544];

static void reset(void) { memset(vz_voice, 0, sizeof vz_voice); memset(vz_part, 0, sizeof vz_part); vz_part[0].patch = &P; vz_part[0].level_q15 = 32767; }
static void run(uint32_t frames) { memset(buf, 0, sizeof buf); for (uint32_t f = 0; f < frames; f += 256) vz_render(buf + 2 * f, 256); }
static double freq(uint32_t from, uint32_t frames)      /* rising zero crossings, interpolated */
{
    double first = -1, last = -1; int n = 0;
    for (uint32_t i = from + 1; i < from + frames; i++) {
        int32_t a = buf[2 * (i - 1)], b = buf[2 * i];
        if (a < 0 && b >= 0) { double t = i - 1 + (double)-a / (b - a); if (first < 0) first = t; last = t; n++; }
    }
    return n > 1 ? (n - 1) * 44100.0 / (last - first) : 0;
}
static int32_t peak(uint32_t from, uint32_t frames) { int32_t p = 0; for (uint32_t i = from; i < from + frames; i++) { int32_t v = abs(buf[2 * i]); if (v > p) p = v; } return p; }

int main(void)
{
    double f;
    memcpy(raw, VZ_BANK_INIT_VOICE[0], 336);
    vz_decode(&P, raw);
    CHECK(!strcmp(P.name, "INIT VOICE  "), "name '%s'", P.name);
    CHECK(P.m[0].on && !P.m[1].on, "INIT: M1 only");

    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(44100);
    f = freq(4410, 30000); CHECK(f > 441.5 && f < 442.5, "A4 = %.2f Hz, 442 wanted", f);
    reset(); vz_note_on(&vz_voice[0], 0, 60, 127, (int32_t)0x80000000); run(44100);
    f = freq(4410, 30000); CHECK(f > 262.5 && f < 263.2, "C4 = %.2f Hz, 262.8 wanted", f);
    reset(); vz_note_on(&vz_voice[0], 0, 33, 127, (int32_t)0x80000000); run(44100);
    f = freq(4410, 30000); CHECK(f > 55.1 && f < 55.4, "A1 = %.2f Hz, 55.25 wanted", f);

    /* detune +12 notes: an octave up */
    raw[6] = 0x80 | 12; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(44100);
    f = freq(4410, 30000); CHECK(f > 883 && f < 885, "A4 +12 = %.2f Hz, 884 wanted", f);
    /* fixed pitch: the same on every key */
    raw[5] = 0x02; raw[6] = 64; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 40, 127, (int32_t)0x80000000); run(44100); double f1 = freq(4410, 30000);
    reset(); vz_note_on(&vz_voice[0], 0, 90, 127, (int32_t)0x80000000); run(44100); double f2 = freq(4410, 30000);
    CHECK(f1 > 0 && f1 == f2, "fixed pitch %.2f vs %.2f", f1, f2);
    memcpy(raw, VZ_BANK_INIT_VOICE[0], 336); vz_decode(&P, raw);

    /* sustain: still sounding after 1 s held; silent 1 s after the release (step 2: rate 64 -> 0) */
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(44100);
    CHECK(peak(40000, 4000) > 3500, "sustain level %d", peak(40000, 4000));
    vz_note_off(&vz_voice[0]); run(44100);
    CHECK(peak(40000, 4000) < 100, "after release %d", peak(40000, 4000));
    CHECK(!vz_voice[0].active, "voice freed after its release");

    /* EXT PHASE: line A (M1) as the phase of M4, M4 off: nothing heard */
    raw[0] = 1; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(22050);
    CHECK(peak(2000, 10000) == 0, "ext phase line heard: %d", peak(2000, 10000));
    /* ... with M4 on: M4 sounds, phase-modulated (louder harmonics: not a pure sine of the same peak) */
    raw[175 + 3] = 0; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(22050);
    CHECK(peak(2000, 10000) > 1000, "M4(A) silent");
    /* PHASE line: M1 modulates M2, M1 itself not heard; M2 off -> silent */
    memcpy(raw, VZ_BANK_INIT_VOICE[0], 336); raw[1] = 0x40; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(22050);
    CHECK(peak(2000, 10000) == 0, "PHASE: M1 heard alone %d", peak(2000, 10000));
    /* level curve: env depth 99 -> 49: about -37 dB (50 units of 0.75 dB) */
    memcpy(raw, VZ_BANK_INIT_VOICE[0], 336); vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(22050); int32_t p0 = peak(10000, 4000);
    raw[175] = 50; vz_decode(&P, raw);
    reset(); vz_note_on(&vz_voice[0], 0, 69, 127, (int32_t)0x80000000); run(22050); int32_t p1 = peak(10000, 4000);
    CHECK(p1 * 50 < p0 && p1 * 100 > p0, "depth 49: %d vs %d", p1, p0);

    printf(fails ? "%d FAILED\n" : "vz_unit_test: all passed\n", fails);
    return fails != 0;
}
