/* SPDX-License-Identifier: GPL-3.0-only */
/* One engine slot: included by vz_slots.hpp inside a namespace, right after firmware/src/vz_engine.h, so each slot
 * has its own copy of the engine's state (vz_voice, vz_part, ...). It plays one part as NORMAL mode does on the
 * FM-1: 16 notes, the firmware's voice stealing and soft knee (as vz-editor's engine/vz_wasm.c). Audio thread only. */

static vz_patch_t slot_patch;
static uint8_t slot_sustain, slot_loaded;

static void slot_reset(void)
{
    memset(vz_voice, 0, sizeof vz_voice);
    memset(vz_part, 0, sizeof vz_part);
    vz_age = 0;
    vz_master_q12 = 0;
    slot_sustain = slot_loaded = 0;
}

static void slot_load(const uint8_t *voice)     /* sounding notes take the new voice at once */
{
    vz_decode(&slot_patch, voice);
    vz_part[0].patch = &slot_patch;
    vz_part[0].level_q15 = 32767;
    slot_loaded = 1;
}

static vz_voice_t *slot_alloc(void)             /* free, else the oldest released, else the oldest */
{
    uint32_t v, best = 0xFFFFFFFFu;
    vz_voice_t *pick = &vz_voice[0];
    for (v = 0; v < VZ_NVOICE; v++) {
        vz_voice_t *x = &vz_voice[v];
        uint32_t score = !x->active ? 0u : !x->gate ? 0x40000000u + x->age : 0x80000000u + x->age;
        if (score < best) { best = score; pick = x; }
    }
    if (pick->active) vz_voice_kill(pick);
    return pick;
}

static void slot_note_off(uint32_t note)
{
    uint32_t i;
    for (i = 0; i < VZ_NVOICE; i++) {
        vz_voice_t *v = &vz_voice[i];
        if (!v->active || !v->gate || v->key != note) continue;
        if (slot_sustain) v->held = 0;          /* (it ends when the pedal goes up) */
        else vz_note_off(v);
    }
}

static void slot_note_on(uint32_t note, uint32_t vel)
{
    vz_voice_t *v;
    uint32_t i;
    if (!slot_loaded || note > 127u) return;
    if (!vel) { slot_note_off(note); return; }
    for (i = 0; i < VZ_NVOICE; i++)             /* the same key again: that note goes */
        if (vz_voice[i].active && vz_voice[i].key == note) vz_voice_kill(&vz_voice[i]);
    v = slot_alloc();
    vz_note_on(v, 0, note, vel > 127u ? 127u : vel, (int32_t)0x80000000);
    v->key = (uint8_t)note;
}

static void slot_sustain_set(int on)
{
    uint32_t i;
    slot_sustain = on != 0;
    if (!slot_sustain)
        for (i = 0; i < VZ_NVOICE; i++)
            if (vz_voice[i].active && vz_voice[i].gate && !vz_voice[i].held) vz_note_off(&vz_voice[i]);
}

static void slot_bend(int32_t q12) { vz_part[0].bend_q12 = q12; }   /* semitones, Q12 */

static void slot_mod(int32_t pitch, int32_t vd, int32_t vr, int32_t td, int32_t tr, int32_t bias)
{
    vz_part_t *pt = &vz_part[0];
    pt->mod_pitch_q12 = pitch;
    pt->vib_depth_add = vd; pt->vib_rate_add = vr; pt->trem_depth_add = td; pt->trem_rate_add = tr;
    pt->bias_q8 = bias;
}

static void slot_all_off(void)
{
    uint32_t i;
    for (i = 0; i < VZ_NVOICE; i++) vz_voice_kill(&vz_voice[i]);
    vz_part[0].notes = 0;
    slot_sustain = 0;
}

static uint32_t slot_active(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < VZ_NVOICE; i++) n += vz_voice[i].active;
    return n;
}

static void slot_levels(float *lvl)             /* each module's envelope now, the loudest note's, 0..1 */
{
    uint32_t i, m;
    int32_t top[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    for (i = 0; i < VZ_NVOICE; i++) {
        if (!vz_voice[i].active) continue;
        for (m = 0; m < 8u; m++) if (vz_voice[i].amp[m] > top[m]) top[m] = vz_voice[i].amp[m];
    }
    for (m = 0; m < 8u; m++) lvl[m] = top[m] >= 32767 ? 1.0f : (float)top[m] * (1.0f / 32767.0f);
}

static void slot_render(float *out)             /* VZ_BLOCK frames, mono, with the firmware's soft knee */
{
    int32_t mix[2u * VZ_BLOCK];
    uint32_t i;
    memset(mix, 0, sizeof mix);
    if (slot_loaded) vz_render(mix, VZ_BLOCK);
    for (i = 0; i < VZ_BLOCK; i++) {
        int32_t x = mix[2u * i], a = x < 0 ? -x : x;
        if (a > 16384) { a = 16384 + ((a - 16384) >> 1); if (a > 32767) a = 32767; x = x < 0 ? -a : a; }
        out[i] = (float)x * (1.0f / 32768.0f);
    }
}

static const VZSlotApi api = {slot_reset, slot_load, slot_note_on, slot_note_off, slot_sustain_set, slot_bend,
                              slot_mod, slot_all_off, slot_active, slot_levels, slot_render};
