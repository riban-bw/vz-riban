/* SPDX-License-Identifier: GPL-3.0-only */
/* Play a voice through the firmware's engine (vz_engine.h) as NORMAL mode does (the firmware's voice stealing and
 * soft knee) and write the sound: mono float32, 44.1 kHz, to stdout. For measure.py.
 *   cc -O2 -Ifirmware/src -Ifirmware/gen -o build/host/vz_voice_render tools/voices/render.c
 *   vz_voice_render VOICE.bin SECONDS [T,NOTE,VEL ...]     (VEL 0: that key up; T in seconds) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vz_engine.h"

typedef struct { double t; int note, vel; } ev_t;

static void key(int note, int vel)
{
    uint32_t i, best = 0xFFFFFFFFu;
    vz_voice_t *pick = &vz_voice[0];
    if (!vel) {
        for (i = 0; i < VZ_NVOICE; i++)
            if (vz_voice[i].active && vz_voice[i].gate && vz_voice[i].key == note) vz_note_off(&vz_voice[i]);
        return;
    }
    for (i = 0; i < VZ_NVOICE; i++) {
        vz_voice_t *x = &vz_voice[i];
        uint32_t score = !x->active ? 0u : !x->gate ? 0x40000000u + x->age : 0x80000000u + x->age;
        if (score < best) { best = score; pick = x; }
    }
    if (pick->active) vz_voice_kill(pick);
    vz_note_on(pick, 0, (uint32_t)note, (uint32_t)vel, (int32_t)0x80000000);
    pick->key = (uint8_t)note;
}

int main(int argc, char **argv)
{
    static vz_patch_t patch;
    static uint8_t d[336];
    static int32_t buf[2 * 256];
    static float out[256];
    ev_t ev[256];
    int nev = 0, k, e = 0;
    uint32_t f, total, i;
    FILE *fp;
    if (argc < 3 || !(fp = fopen(argv[1], "rb")) || fread(d, 1, 336, fp) != 336) {
        fprintf(stderr, "usage: %s VOICE.bin SECONDS [T,NOTE,VEL ...]\n", argv[0]);
        return 1;
    }
    for (k = 3; k < argc && nev < 256; k++)
        if (sscanf(argv[k], "%lf,%d,%d", &ev[nev].t, &ev[nev].note, &ev[nev].vel) == 3) nev++;
    vz_decode(&patch, d);
    vz_part[0].patch = &patch;
    vz_part[0].level_q15 = 32767;
    total = (uint32_t)(atof(argv[2]) * 44100.0) / 256u * 256u;
    for (f = 0; f < total; f += 256u) {
        while (e < nev && ev[e].t * 44100.0 <= (double)f) { key(ev[e].note, ev[e].vel); e++; }
        memset(buf, 0, sizeof buf);
        vz_render(buf, 256);
        for (i = 0; i < 256u; i++) {                /* the firmware's soft knee (vz1.c app_audio) */
            int32_t x = buf[2u * i], a = x < 0 ? -x : x;
            if (a > 16384) { a = 16384 + ((a - 16384) >> 1); if (a > 32767) a = 32767; x = x < 0 ? -a : a; }
            out[i] = (float)x / 32768.0f;
        }
        fwrite(out, sizeof(float), 256, stdout);
    }
    return 0;
}
