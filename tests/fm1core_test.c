/* SPDX-License-Identifier: GPL-3.0-only */
/* build/VZ-riban.fm1core loaded as FM1VST / FM1Player load a core (core-api/fm1core.h): its descriptor, the device clock
 * (tick, frame / idle, audio in 128-frame blocks), MIDI in and out, the panel, a VZ memory dump by SysEx, the flash
 * image kept across a power cycle.
 *   cc -O2 -Wall -I<FM1VST>/core-api -o build/host/fm1core_test tests/fm1core_test.c -ldl
 *   build/host/fm1core_test build/VZ-riban.fm1core assets/banks/VZ-riban-2.syx build/host
 * -> OUT/fm1core.wav, OUT/fm1core-<ms>.ppm; exit 1 on a failed check */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dlfcn.h>
#include <time.h>
#include "fm1core.h"

static int fails;
#define CHECK(c, ...) do { if (c) printf("ok    " __VA_ARGS__); else { printf("FAIL  " __VA_ARGS__); fails++; } printf("\n"); } while (0)

static const fm1core_t *core;
static uint32_t ms, frames_out;
static int16_t *wav;
static uint32_t wav_n;
static const char *out;

static const fm1core_t *load(const char *path, const char *copy)
{
    char cmd[1024];
    void *h;
    fm1core_get_fn get;
    snprintf(cmd, sizeof cmd, "cp '%s' '%s'", path, copy);   /* (a fresh copy: its own globals, as engine/cores.h) */
    if (system(cmd)) exit(1);
    if (!(h = dlopen(copy, RTLD_NOW | RTLD_LOCAL))) { printf("dlopen: %s\n", dlerror()); exit(1); }
    if (!(get = (fm1core_get_fn)dlsym(h, FM1CORE_SYMBOL))) { printf("no %s\n", FM1CORE_SYMBOL); exit(1); }
    return get(FM1CORE_ABI);
}

static void ppm(const char *tag)
{
    char name[512];
    FILE *f;
    uint32_t i;
    snprintf(name, sizeof name, "%s/fm1core-%s.ppm", out, tag);
    if (!(f = fopen(name, "wb"))) return;
    fprintf(f, "P6 240 240 255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = core->panel->lcd[i];
        c = (uint16_t)(c >> 8 | c << 8);        /* (big-endian as sent) */
        fputc((c >> 11) * 255 / 31, f); fputc((c >> 5 & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f);
    }
    fclose(f);
}

/* one device millisecond, as engine/device.cpp; the peak of the audio it brings */
static uint32_t run1(void)
{
    static int16_t blk[2 * FM1P_BLOCK];
    uint32_t peak = 0, i, pkt;
    core->tick(ms);
    if (ms % 15u == 0) core->frame(); else core->idle();
    ms++;
    while ((uint64_t)(frames_out + FM1P_BLOCK) * 1000u <= (uint64_t)ms * FM1P_FS) {
        core->audio(blk, FM1P_BLOCK);
        frames_out += FM1P_BLOCK;
        wav = realloc(wav, (wav_n + FM1P_BLOCK) * 4u);
        memcpy(wav + 2u * wav_n, blk, sizeof blk);
        wav_n += FM1P_BLOCK;
        for (i = 0; i < 2u * FM1P_BLOCK; i++) { uint32_t a = (uint32_t)abs(blk[i]); if (a > peak) peak = a; }
    }
    while (core->midi_out_take(&pkt)) {
        static uint32_t notes_out;
        if ((pkt & 0xF0FFu) == 0x9009u) notes_out++;
        if (notes_out == 1u && (pkt & 0xF0FFu) == 0x9009u) printf("      MIDI out from a key: %08X\n", pkt);
    }
    return peak;
}
static uint32_t run(uint32_t n) { uint32_t p = 0, k; while (n--) { k = run1(); if (k > p) p = k; } return p; }

static void midi3(uint32_t st, uint32_t d1, uint32_t d2)
{
    while (!core->midi_in((st >> 4) | st << 8 | d1 << 16 | d2 << 24)) run1();
}
static void sysex_file(const char *path)       /* a .syx as USB-MIDI SysEx packets, as the plugin forwards them */
{
    FILE *f = fopen(path, "rb");
    uint8_t b[3];
    uint32_t n = 0, pk = 0;
    int c;
    if (!f) { perror(path); fails++; return; }
    while ((c = fgetc(f)) != EOF) {
        b[n++] = (uint8_t)c;
        if (c == 0xF7 || n == 3u) {
            uint32_t pkt = (c == 0xF7 ? 4u + n : 4u) | (uint32_t)b[0] << 8 | (n > 1u ? (uint32_t)b[1] << 16 : 0) |
                           (n > 2u ? (uint32_t)b[2] << 24 : 0);
            while (!core->midi_in(pkt)) run1();
            n = 0; pk++;
        }
    }
    fclose(f);
    printf("      %u SysEx packets in by %u ms\n", pk, ms);
}
static void tap(uint32_t btn) { core->panel->buttons_tap |= 1u << btn; run(60); }
static void info(char *b) { core->ui_info(b, 160); }

int main(int argc, char **argv)
{
    char b[160], copy[512];
    uint32_t pq, pn;
    static uint8_t img[0x100000], want[336];
    const char *path = argc > 1 ? argv[1] : "build/VZ-riban.fm1core", *syx = argc > 2 ? argv[2] : "assets/banks/VZ-riban-2.syx";
    out = argc > 3 ? argv[3] : "build/host";

    snprintf(copy, sizeof copy, "%s/fm1core-a.so", out);
    core = load(path, copy);
    CHECK(core != NULL, "fm1core_get(%u) gives a descriptor", FM1CORE_ABI);
    if (!core) return 1;
    CHECK(core->abi_version >= FM1CORE_ABI_MIN && core->abi_version <= FM1CORE_ABI, "ABI %u", core->abi_version);
    printf("      id %s, name %s, version %s, family %s, licence %s\n      source %s\n", core->id, core->name,
           core->version, core->family, core->license, core->source_url);
    CHECK(!strcmp(core->id, "VZ-riban") && !strcmp(core->button_names[FM1P_B_SAVE], "WRITE"), "id VZ-riban, SAVE labelled WRITE");
    CHECK(fm1core_credits(core) != NULL, "credits (ABI 6)");

    core->flash_stage(NULL, 0);                 /* a new unit: an erased flash */
    core->options(FM1CORE_FLASH_STAGED, 0, 0, 1);
    core->panel->ready = 2;
    core->init(0);
    pq = run(300);
    info(b);
    printf("      boot: %s\n", b);
    CHECK(strstr(b, "NORMAL") != NULL, "boots in NORMAL");
    ppm("play");

    midi3(0x90, 60, 100);
    pn = run(800);
    midi3(0x80, 60, 0);
    run(1500);
    CHECK(pq < 50u && pn > 2000u, "MIDI note: silence %u before, peak %u", pq, pn);

    core->panel->keys |= 1u << 7;               /* a key of the FM-1 (C4) held: sounds and goes out on MIDI */
    pn = run(400);
    core->panel->keys = 0;
    run(1000);
    CHECK(pn > 2000u, "a panel key sounds (peak %u)", pn);

    tap(6);                                     /* EDIT: MENU 1 */
    core->panel->enc[1] += 9;                   /* ALGORITHM: the function */
    run(60);
    ppm("menu1");
    tap(8);                                     /* HOME: PLAY */

    tap(3);                                     /* SEL: MODE -> COMBINATION */
    info(b);
    CHECK(strstr(b, "COMBINATION") != NULL, "MODE: %s", b);
    CHECK(strstr(b, "1+2, 8 notes") != NULL, "KEY ASSIGN 1+2 (layered): 8 notes of the 16 voices");
    ppm("combination");

    sysex_file(syx);                            /* a whole VZ memory into INTERNAL           */
    run(3000);
    ppm("loaded");
    CHECK(core->flash_sync() == 1, "flash_sync");
    {                                           /* INTERNAL voice 1 in the flash (slot 0, after its 12-byte header) =
                                                 * the dump's first voice (after F0 44 03 00 7n 74: nibbles) */
        FILE *f = fopen(syx, "rb");
        static uint8_t s[70000];
        size_t n = f ? fread(s, 1, sizeof s, f) : 0, i, at = 0;
        if (f) fclose(f);
        for (i = 0; i + 6 < n; i++) if (s[i] == 0xF0 && s[i + 5] == 0x74) { at = i + 6; break; }
        for (i = 0; i < 336u && at; i++) want[i] = (uint8_t)(s[at + 2 * i] << 4 | s[at + 2 * i + 1]);
        CHECK(at && !memcmp(core->flash() + 0x97000 + 12, want, 336), "the SysEx memory is in the flash (INT A-1 '%.12s')",
              (const char *)want + 322);
    }
    tap(3); tap(3);                             /* -> MULTI CHANNEL */
    info(b);
    CHECK(strstr(b, "MULTI") != NULL, "MODE: %s", b);
    if (core->knob_target && core->params) {    /* MULTI play: KNOB 1 is the area's voice, named, with its value text */
        const int32_t t = core->knob_target(FM1P_E_K1);
        char v[64] = "";
        CHECK(t >= 0 && (uint32_t)t < core->nparams && !strcmp(core->params[t].name, "Voice"),
              "MULTI play: KNOB 1 targets \"%s\"", t >= 0 ? core->params[t].name : "(none)");
        if (t >= 0) {
            const fm1param_t *p = &core->params[t];
            p->text(p->get(), v, sizeof v);
            CHECK(p->min == 0 && p->max == 127 && p->get() == 0 && !strcmp(v, "INT A-1 FINGER BASS"),
                  "  its range %d..%d, area 1's voice %d: \"%s\"", p->min, p->max, p->get(), v);
            p->set(65);
            run(50);
            p->text(p->get(), v, sizeof v);
            CHECK(p->get() == 65 && !strncmp(v, "CRD A-2", 7), "  set to 65: \"%s\"", v);
            p->set(0);
            run(50);
        }
    }
    run(2500);                                  /* (the save 2 s after the change) */
    core->flash_sync();
    memcpy(img, core->flash(), sizeof img);
    core->shutdown();

    {   /* the WAV of all that */
        char name[512];
        FILE *f;
        uint32_t bytes = wav_n * 4u, v[] = {16, 0x00020001u, FM1P_FS, FM1P_FS * 4u, 0x00100004u};
        snprintf(name, sizeof name, "%s/fm1core.wav", out);
        if ((f = fopen(name, "wb"))) {
            uint32_t r = 36u + bytes;
            fwrite("RIFF", 1, 4, f); fwrite(&r, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(v, 4, 5, f);
            fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f); fwrite(wav, 4, wav_n, f); fclose(f);
        }
    }

    /* power on again from the saved image (a second copy of the module: fresh globals) */
    snprintf(copy, sizeof copy, "%s/fm1core-b.so", out);
    core = load(path, copy);
    ms = 0; frames_out = 0;
    core->flash_stage(img, sizeof img);
    core->options(FM1CORE_FLASH_STAGED, 0, 0, 1);
    core->panel->ready = 2;
    core->init(0);
    run(500);
    info(b);
    CHECK(strstr(b, "MULTI") != NULL, "after a power cycle from the flash image: %s", b);
    CHECK(!memcmp(core->flash() + 0x97000 + 12, want, 336), "the loaded memory survived the power cycle");
    ppm("reboot");
    {   /* the cost: 16 voices (the VZ-1's polyphony) for 5 s of device time, in NORMAL */
        struct timespec t0, t1;
        double s;
        uint32_t k;
        tap(3);                                 /* MULTI -> NORMAL */
        for (k = 0; k < 16u; k++) midi3(0x90, 48 + 2 * k, 100);
        clock_gettime(CLOCK_MONOTONIC, &t0);
        run(5000);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        s = (double)(t1.tv_sec - t0.tv_sec) + 1e-9 * (double)(t1.tv_nsec - t0.tv_nsec);
        printf("      16 voices: 5 s of sound in %.2f s of this CPU (%.0f%% of one core)\n", s, 100.0 * s / 5.0);
        if (getenv("FM1CORE_TEST_NO_CPU") && *getenv("FM1CORE_TEST_NO_CPU"))
            printf("      (the CPU check skipped: FM1CORE_TEST_NO_CPU, an emulated CPU)\n");
        else
            CHECK(s < 5.0, "16 voices run faster than real time");
    }
    core->shutdown();
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
