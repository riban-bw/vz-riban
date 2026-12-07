/* SPDX-License-Identifier: GPL-3.0-only */
/* One engine slot: included by vz_slots.hpp inside a namespace, right after firmware/src/vz_engine.h, so each slot
 * has its own copy of the engine's state (vz_voice, vz_part, ...). It plays the parts of the mode, as the firmware's
 * vz1.c does (note_on, in_zone, voice_alloc): NORMAL one part, 16 notes (the firmware's voice stealing and soft
 * knee, as vz-editor's engine/vz_wasm.c); COMBINATION / OPERATION MEMORY 4 patches placed by the key assign's zones
 * and velocity split; MULTI CHANNEL 8 areas, each on its MIDI channel with its own polyphony. The 16 voices are
 * shared. Audio thread only. */

#define SLOT_ANY_CH 16u                         /* a part that plays every MIDI channel */
enum { SZ_ALL, SZ_LO, SZ_HI, SZ_S1, SZ_S2, SZ_S3, SZ_S4, SZ_OFF };   /* as vz1.c's Z_* */

typedef struct { uint8_t on, ch, poly, zone, vmin, vmax, sustain, loaded; } slot_part_t;
static vz_patch_t slot_patch[VZ_NPART];
static slot_part_t slot_pt[VZ_NPART];
static uint8_t slot_split[4];                   /* an operation's bytes 16..19: the split, the 3 of 1/2/3/4 */
static uint32_t slot_nparts;

static void slot_reset(void)
{
    uint32_t k;
    memset(vz_voice, 0, sizeof vz_voice);
    memset(vz_part, 0, sizeof vz_part);
    memset(slot_pt, 0, sizeof slot_pt);
    vz_age = 0;
    vz_master_q12 = 0;
    for (k = 0; k < VZ_NPART; k++) vz_part[k].patch = &slot_patch[k];
    slot_nparts = 1;                            /* NORMAL */
    slot_pt[0].on = 1; slot_pt[0].ch = SLOT_ANY_CH; slot_pt[0].poly = 16; slot_pt[0].zone = SZ_ALL;
    slot_pt[0].vmin = 1; slot_pt[0].vmax = 127;
    vz_part[0].level_q15 = 32767;
    slot_split[0] = 60; slot_split[1] = 52; slot_split[2] = 68; slot_split[3] = 84;
}

static void slot_load_part(uint32_t k, const uint8_t *voice)   /* sounding notes take the new voice at once */
{
    if (k >= VZ_NPART) return;
    vz_decode(&slot_patch[k], voice);
    vz_part[k].patch = &slot_patch[k];
    vz_patch_changed(k);                        /* (their envelopes follow it: vz_engine.h env_retarget) */
    slot_pt[k].loaded = 1;
}

static void slot_load(const uint8_t *voice) { slot_load_part(0, voice); }   /* part 1: the plugin's voice */

/* the mode's layout: how many parts, the split points (an operation's bytes 16..19) */
static void slot_layout(uint32_t nparts, const uint8_t *split)
{
    uint32_t i;
    slot_nparts = nparts < 1u ? 1u : nparts > VZ_NPART ? VZ_NPART : nparts;
    for (i = 0; i < 4u; i++) slot_split[i] = split[i];
}

/* a part: on, MIDI channel (0..15, SLOT_ANY_CH), polyphony (16: the voices' own stealing), zone, level (Q15),
 * pitch (Q12 semitones: COMBINATION PITCH), velocity split */
static void slot_part(uint32_t k, uint32_t on, uint32_t ch, uint32_t poly, uint32_t zone, int32_t level_q15,
                      int32_t pitch_q12, uint32_t vmin, uint32_t vmax)
{
    slot_part_t *p;
    if (k >= VZ_NPART) return;
    p = &slot_pt[k];
    p->on = on != 0;
    p->ch = (uint8_t)(ch > SLOT_ANY_CH ? SLOT_ANY_CH : ch);
    p->poly = (uint8_t)(poly > 16u ? 16u : poly);
    p->zone = (uint8_t)(zone > (uint32_t)SZ_OFF ? (uint32_t)SZ_OFF : zone);
    p->vmin = (uint8_t)vmin;
    p->vmax = (uint8_t)vmax;
    vz_part[k].level_q15 = level_q15;
    vz_part[k].pitch_q12 = pitch_q12;
}

static int slot_in_zone(uint32_t zone, uint32_t note)   /* as vz1.c in_zone */
{
    switch (zone) {
    case SZ_ALL: return 1;
    case SZ_LO: return note < slot_split[0];
    case SZ_HI: return note >= slot_split[0];
    case SZ_S1: return note < slot_split[1];
    case SZ_S2: return note >= slot_split[1] && note < slot_split[2];
    case SZ_S3: return note >= slot_split[2] && note < slot_split[3];
    case SZ_S4: return note >= slot_split[3];
    default: return 0;
    }
}

static int slot_hears(uint32_t k, uint32_t ch)
{
    return k < slot_nparts && slot_pt[k].on && (slot_pt[k].ch == SLOT_ANY_CH || slot_pt[k].ch == ch);
}

static vz_voice_t *slot_alloc(uint32_t k)       /* the part's POLY; free, else the oldest released, else the oldest */
{
    uint32_t v, best = 0xFFFFFFFFu, n = 0;
    vz_voice_t *pick = &vz_voice[0], *oldest_part = 0;
    if (slot_pt[k].poly < 16u) {                /* (as vz1.c voice_alloc: a part at its POLY gives up its oldest) */
        for (v = 0; v < VZ_NVOICE; v++)
            if (vz_voice[v].active && vz_voice[v].part == k) {
                n++;
                if (!oldest_part || vz_voice[v].age < oldest_part->age) oldest_part = &vz_voice[v];
            }
        if (n >= slot_pt[k].poly && oldest_part) { vz_voice_kill(oldest_part); return oldest_part; }
    }
    for (v = 0; v < VZ_NVOICE; v++) {
        vz_voice_t *x = &vz_voice[v];
        uint32_t score = !x->active ? 0u : !x->gate ? 0x40000000u + x->age : 0x80000000u + x->age;
        if (score < best) { best = score; pick = x; }
    }
    if (pick->active) vz_voice_kill(pick);
    return pick;
}

static void slot_note_off(uint32_t ch, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < VZ_NVOICE; i++) {
        vz_voice_t *v = &vz_voice[i];
        if (!v->active || !v->gate || v->key != note || !slot_hears(v->part, ch)) continue;
        if (slot_pt[v->part].sustain) v->held = 0;   /* (it ends when the pedal goes up) */
        else vz_note_off(v);
    }
}

static void slot_note_on(uint32_t ch, uint32_t note, uint32_t vel)
{
    uint32_t i, k;
    if (note > 127u) return;
    if (!vel) { slot_note_off(ch, note); return; }
    if (vel > 127u) vel = 127u;
    for (k = 0; k < slot_nparts; k++) {
        vz_voice_t *v;
        if (!slot_hears(k, ch) || !slot_pt[k].loaded || !slot_pt[k].poly || !slot_in_zone(slot_pt[k].zone, note)) continue;
        if (vel < slot_pt[k].vmin || vel > slot_pt[k].vmax) continue;   /* VEL SPLIT */
        for (i = 0; i < VZ_NVOICE; i++)         /* the same key again: that part's note goes */
            if (vz_voice[i].active && vz_voice[i].part == k && vz_voice[i].key == note) vz_voice_kill(&vz_voice[i]);
        v = slot_alloc(k);
        vz_note_on(v, k, note, vel, (int32_t)0x80000000);
        v->key = (uint8_t)note;
    }
}

static void slot_sustain_set(uint32_t ch, int on)
{
    uint32_t i, k;
    for (k = 0; k < slot_nparts; k++) {
        if (!slot_hears(k, ch)) continue;
        slot_pt[k].sustain = on != 0;
        if (!on)
            for (i = 0; i < VZ_NVOICE; i++)
                if (vz_voice[i].active && vz_voice[i].part == k && vz_voice[i].gate && !vz_voice[i].held)
                    vz_note_off(&vz_voice[i]);
    }
}

static void slot_bend(uint32_t ch, int32_t q12) /* semitones, Q12 */
{
    uint32_t k;
    for (k = 0; k < slot_nparts; k++) if (slot_hears(k, ch)) vz_part[k].bend_q12 = q12;
}

static void slot_mod(int32_t pitch, int32_t vd, int32_t vr, int32_t td, int32_t tr, int32_t bias)
{
    uint32_t k;                                 /* every part (the pressure is the keyboard's) */
    for (k = 0; k < VZ_NPART; k++) {
        vz_part_t *pt = &vz_part[k];
        pt->mod_pitch_q12 = pitch;
        pt->vib_depth_add = vd; pt->vib_rate_add = vr; pt->trem_depth_add = td; pt->trem_rate_add = tr;
        pt->bias_q8 = bias;
    }
}

static void slot_all_off(void)
{
    uint32_t i;
    for (i = 0; i < VZ_NVOICE; i++) vz_voice_kill(&vz_voice[i]);
    for (i = 0; i < VZ_NPART; i++) { vz_part[i].notes = 0; slot_pt[i].sustain = 0; }
}

static uint32_t slot_active(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < VZ_NVOICE; i++) n += vz_voice[i].active;
    return n;
}

static void slot_levels(float *lvl)             /* part 1's modules' envelopes now, the loudest note's, 0..1 */
{
    uint32_t i, m;
    int32_t top[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    for (i = 0; i < VZ_NVOICE; i++) {
        if (!vz_voice[i].active || vz_voice[i].part != 0u) continue;
        for (m = 0; m < 8u; m++) if (vz_voice[i].amp[m] > top[m]) top[m] = vz_voice[i].amp[m];
    }
    for (m = 0; m < 8u; m++) lvl[m] = top[m] >= 32767 ? 1.0f : (float)top[m] * (1.0f / 32767.0f);
}

/* where each of part 1's notes is in an envelope, for the graphs' playheads: target 0..7 a module's, 8 the pitch's.
 * pos[k] holds voices 2k (bits 0-11) and 2k+1 (bits 12-23), so a float carries it exactly; a voice keeps its field
 * while its note lasts. A field: 0 no note (or the module off); else the phase (bits 10-11: 0 a step, 1 sustained,
 * 2 held at the end, 3 the release's fade after the end, from the end step's level), the step (7-9) and how far
 * through it (0-6: 0..127; a note at the very start of step 1 says 1, so that it is not 0). How far is by level,
 * not time: the point on the step's drawn line that has the level now (a release that starts mid-step shows where
 * its level meets the line). */
static uint32_t slot_env_field(const vz_env_t *e, const vz_envdata_t *d, int dca)
{
    uint32_t phase = 0, step = e->step;
    int64_t from, to, frac = 127;
#define SLOT_LV(s) (dca ? (int64_t)d->lvl[s] << 16 : ((int64_t)d->lvl[s] - 64) << 16)
    switch (e->state) {
    case ENV_OFF: return 0;
    case ENV_SUS: phase = 1; break;
    case ENV_HOLD: phase = 2; break;
    default:
        if (e->state == ENV_FADE) {             /* env_release's fade: from the end step down to 0 */
            phase = 3;
            step = (uint32_t)d->end;
            from = SLOT_LV(step); to = 0;
        } else {
            from = step ? SLOT_LV(step - 1u) : 0; to = e->tgt;
        }
        if (to != from) {
            frac = ((int64_t)e->lvl - from) * 127 / (to - from);
            frac = frac < 0 ? 0 : frac > 127 ? 127 : frac;
        }
        break;
    }
#undef SLOT_LV
    if (!phase && !step && !frac) frac = 1;
    return phase << 10 | (step & 7u) << 7 | (uint32_t)frac;
}

static void slot_env_pos(uint32_t target, uint32_t *pos)
{
    uint32_t i;
    int dca = target < 8u;
    const vz_envdata_t *d;
    for (i = 0; i < VZ_NVOICE / 2u; i++) pos[i] = 0;
    if (target > 8u || !slot_pt[0].loaded || (dca && !vz_part[0].patch->m[target].on)) return;
    d = dca ? &vz_part[0].patch->m[target].env : &vz_part[0].patch->penv;
    for (i = 0; i < VZ_NVOICE; i++) {
        const vz_voice_t *v = &vz_voice[i];
        if (!v->active || v->part != 0u) continue;
        pos[i / 2u] |= slot_env_field(dca ? &v->env[target] : &v->penv, d, dca) << (i & 1u ? 12 : 0);
    }
}

static void slot_render(float *out)            /* VZ_BLOCK frames, mono, with the firmware's soft knee */
{
    int32_t mix[2u * VZ_BLOCK];
    uint32_t i;
    memset(mix, 0, sizeof mix);
    if (slot_pt[0].loaded) vz_render(mix, VZ_BLOCK);
    for (i = 0; i < VZ_BLOCK; i++) {
        int32_t x = mix[2u * i], a = x < 0 ? -x : x;
        if (a > 16384) { a = 16384 + ((a - 16384) >> 1); if (a > 32767) a = 32767; x = x < 0 ? -a : a; }
        out[i] = (float)x * (1.0f / 32768.0f);
    }
}

static const VZSlotApi api = {slot_reset, slot_load, slot_load_part, slot_layout, slot_part, slot_note_on,
                              slot_note_off, slot_sustain_set, slot_bend, slot_mod, slot_all_off, slot_active,
                              slot_levels, slot_env_pos, slot_render};
