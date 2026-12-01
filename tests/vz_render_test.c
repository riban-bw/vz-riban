/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ engine alone, on the host: plays voices of a built-in bank and writes WAVs, checks a few invariants.
 *   cc -O2 -Wall -Ifirmware/src -Ifirmware/gen -o build/host/vz_render_test tests/vz_render_test.c
 *   build/host/vz_render_test [first] [count] [outdir]   -> outdir/NN-NAME.wav (C4 E4 G4 1.5 s, then the release) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "vz_engine.h"
#include "vz_bank_preset.h"

static void wav(const char *name, const int16_t *s, uint32_t n)
{
    FILE *f = fopen(name, "wb");
    uint32_t bytes = n * 4u, hdr[] = {16, 0x00020001u, 44100u, 44100u * 4u, 0x00100004u};
    if (!f) { perror(name); exit(1); }
    fwrite("RIFF", 1, 4, f); { uint32_t x = 36u + bytes; fwrite(&x, 4, 1, f); }
    fwrite("WAVEfmt ", 1, 8, f); fwrite(hdr, 4, 5, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f); fwrite(s, 4, n, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    static vz_patch_t patch;
    static int32_t blk[512];
    static int16_t pcm[44100 * 2 * 4];
    uint32_t first = argc > 1 ? (uint32_t)atoi(argv[1]) : 0, count = argc > 2 ? (uint32_t)atoi(argv[2]) : 64, i;
    const char *dir = argc > 3 ? argv[3] : "build/host";
    clock_t cpu = 0;
    uint32_t frames_total = 0;
    for (i = first; i < first + count && i < 64u; i++) {
        uint32_t n = 0, f, peak = 0, k;
        char name[256], clean[13];
        memset(vz_voice, 0, sizeof vz_voice);
        memset(vz_part, 0, sizeof vz_part);
        vz_decode(&patch, VZ_BANK_PRESET_VOICE[i]);
        vz_part[0].patch = &patch;
        vz_part[0].level_q15 = 32767;
        vz_note_on(&vz_voice[0], 0, 60, 100, (int32_t)0x80000000);
        vz_note_on(&vz_voice[1], 0, 64, 100, (int32_t)0x80000000);
        vz_note_on(&vz_voice[2], 0, 67, 100, (int32_t)0x80000000);
        for (f = 0; f < 44100u * 4u; f += 256u) {
            clock_t t0;
            if (f >= 44100u * 3u / 2u && vz_voice[0].gate) { vz_note_off(&vz_voice[0]); vz_note_off(&vz_voice[1]); vz_note_off(&vz_voice[2]); }
            memset(blk, 0, sizeof blk);
            t0 = clock();
            vz_render(blk, 256);
            cpu += clock() - t0;
            frames_total += 256;
            for (k = 0; k < 512u; k++) {
                int32_t v = blk[k];
                uint32_t a = (uint32_t)(v < 0 ? -v : v);
                if (a > peak) peak = a;
                pcm[n++] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
            }
        }
        for (k = 0; k < 12u; k++) clean[k] = patch.name[k] == ' ' || patch.name[k] == '/' ? '_' : patch.name[k];
        clean[12] = 0;
        snprintf(name, sizeof name, "%s/%02u-%s.wav", dir, i, clean);
        wav(name, pcm, n / 2u);
        printf("%02u %-12s lines %u%u%u%u ext %u%u%u on %02x peak %6u%s -> %s\n", i, patch.name, patch.line[0], patch.line[1],
               patch.line[2], patch.line[3], patch.ext[0], patch.ext[1], patch.ext[2], patch.used, peak,
               peak > 32767u ? " CLIP" : peak < 300u ? " QUIET" : "", name);
    }
    printf("cpu: %.2f us per frame for 3 notes\n", 1e6 * (double)cpu / CLOCKS_PER_SEC / frames_total);
    return 0;
}
