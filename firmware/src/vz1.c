/* SPDX-License-Identifier: GPL-3.0-only */
/* VZ-riban for the M-VAVE FM-1: a synthesizer compatible with Casio's VZ-1 / VZ-10M: the iPD sound source, its memories and data format,
 * its modes and menus, its MIDI. Built on Dinghy's platform (Felucca, SLOOP): see LICENSING.md.
 *
 *   vz_engine.h   the iPD sound source (8 modules, 4 lines, envelopes, key follow, velocity, LFOs)
 *   vz_store.h    PRESET / INTERNAL / CARD memories in the VZ's own 336 / 100 byte formats, MENU 3 settings, flash
 *   vz_sysex.h    the VZ-1's System Exclusive messages (voice, operation, SAVE/LOAD bank)
 *   vz_ui.h       the panel: modes, MENU 1 / 2 / 3 and their functions, the LCD, graphic editing
 *   this file     the four modes (NORMAL, COMBINATION, OPERATION MEMORY, MULTI CHANNEL), key assign, voices,
 *                 MIDI channel messages, saving
 *
 * The FM-1's panel stands in for the VZ-1's (docs/PANEL.md has the whole map):
 *   SEL = the MODE keys (NORMAL > COMBINATION > OPERATION MEMORY > MULTI CHANNEL), HOME = PLAY,
 *   EDIT / FX / GLO = MENU 1 / 2 / 3, ENV = DISPLAY (graphic editing), LFO = MODULE ON/OFF, SAVE = WRITE,
 *   ARP = INTERNAL (SUSTAIN in an envelope), SEQ = CARD (END in an envelope), PLAY = YES, REC = NO,
 *   OCT- + OCT+ together = COMPARE/RECALL; ALGORITHM = the function number, SELECT = the cursor,
 *   KNOB 1 = VALUE, KNOB 2 = MODULE / patch / area, KNOB 3 = step, KNOB 4 = VALUE x 10, PRESETS = bank and number.
 *
 * ai_comment: PLAY / REC in play start the step sequencer and arm it; HOME in play opens its page (vz_seq.h).
 *
 * Integers only, no 64-bit division (the chip has no FPU and no libgcc): docs/RULES.md. */
#include <stdint.h>
#define APP_NAME "VZ-riban"
#define CV_MAX (240u * 168u)                    /* the LCD area in one canvas */
static void app_idle(void);
static void sx_hook(uint32_t b, uint32_t src);
static uint32_t sx_room(void);
#define LCD_IDLE app_idle
#define SYSEX_HOOK(b, src) sx_hook((b), (src))
#define SYSEX_ROOM() sx_room()
#define LCD_MIRROR 1
/* ai_comment: the step sequencer (vz_seq.h): the FM-1 firmware only, not the SMK-37 or the FM1VST core */
#if !defined(DINGHY_CORE) && !(defined(BOARD_SMK37) && BOARD_SMK37)
#define VZ_SEQ 1
#else
#define VZ_SEQ 0
#endif
#if VZ_SEQ
#include <stdint.h>
static void clock_rt(uint32_t st);
#define MIDI_RT_HOOK(st) clock_rt(st)           /* ai_comment: MIDI clock and transport as they arrive: kit_clock.h */
#endif
#include "platform.c"
#ifdef DINGHY_HOST
#include <string.h>
#else
void *memcpy(void *d, const void *s, unsigned n);
void *memset(void *d, int c, unsigned n);
#endif
#include "vz_tables.h"
#include "vz_engine.h"
#include "vz_bank_preset.h"
#include "vz_bank_card.h"
#include "vz_store.h"
#include "vz_sysex.h"
#include "kit_mirror.h"
#if VZ_SEQ
static void seq_tick_isr(uint32_t tick);
#define CLOCK_TICK(tick, ofs) ((void)(ofs), seq_tick_isr(tick))
#include "kit_clock.h"
static void seq_input(uint32_t on, uint32_t note, uint32_t vel);
#endif

enum { MODE_NORMAL, MODE_COMBI, MODE_OPMEM, MODE_MULTI };
static const char *const MODE_NAME[4] = {"NORMAL", "COMBINATION", "OPERATION MEMORY", "MULTI CHANNEL"};

/* ---- what is played: up to 8 working voices (the COMPARE/RECALL areas) and their decoded patches */
static uint8_t work[8][VZ_VOICE_LEN];           /* edited */
static uint8_t keep[8][VZ_VOICE_LEN];           /* as selected (COMPARE plays this) */
static uint8_t work_bank[8], work_num[8];       /* where they came from */
static uint8_t edited[8];
static vz_patch_t patch[8];
static uint8_t opw[VZ_OP_LEN];                  /* OPERATION MEMORY: the one playing (COMBINATION: sys.combi) */
static uint8_t compare;                         /* COMPARE/RECALL on: the patches play keep[] */
static uint8_t dirty_int, dirty_card, dirty_sys;
static uint32_t t_dirty;

/* key assign (COMBINATION, OPERATION MEMORY): which patch plays where. Patches 1 and 2 sit below the split, 3 and
 * 4 above, as the VZ-1 numbers them ("1/3", "1/3+4", "1/2/3/4"). CAL: the order of the 9 configurations in the
 * data (operation byte 0) is inferred from real operation memories, not documented: docs/VZ1-CALIBRATION.md. */
enum { Z_ALL, Z_LO, Z_HI, Z_S1, Z_S2, Z_S3, Z_S4, Z_OFF };
typedef struct { const char *name; uint8_t zone[4]; uint8_t layered, xfade4; } vz_ka_t;
static const vz_ka_t KA[9] = {
    {"1+2", {Z_ALL, Z_ALL, Z_OFF, Z_OFF}, 1, 0},
    {"1/2", {Z_LO, Z_HI, Z_OFF, Z_OFF}, 0, 0},
    {"1+2+3+4", {Z_ALL, Z_ALL, Z_ALL, Z_ALL}, 1, 1},
    {"1+2/3+4", {Z_LO, Z_LO, Z_HI, Z_HI}, 1, 0},
    {"1/3", {Z_LO, Z_OFF, Z_HI, Z_OFF}, 0, 0},
    {"1/3+4", {Z_LO, Z_OFF, Z_HI, Z_HI}, 1, 0},
    {"1+2/3", {Z_LO, Z_LO, Z_HI, Z_OFF}, 1, 0},
    {"1+2+3/4", {Z_LO, Z_LO, Z_LO, Z_HI}, 1, 0},
    {"1/2/3/4", {Z_S1, Z_S2, Z_S3, Z_S4}, 0, 0},
};

/* a part: what one patch of the mode plays through */
typedef struct {
    uint8_t on, ch, poly, zone;
    uint8_t *fx;                                /* its sound data (MENU 2) */
    uint8_t lastnote;                           /* for portamento and SOLO */
    uint8_t stack[8], nstack;                   /* SOLO: the keys held, the last on top */
} vz_pc_t;
static vz_pc_t pc[8];
static uint32_t nparts;

static uint8_t *cur_op(void) { return sys.mode == MODE_OPMEM ? opw : sys.combi; }

/* ---- the controllers, per MIDI channel */
typedef struct { uint16_t bend; uint8_t at, w1, w2, foot, vol, sus, porta_on, porta_t; } vz_ctl_t;
static vz_ctl_t ctl[16];
static uint8_t local_on = 1;                    /* LOCAL CONTROL (CC 122) */

static void ctl_reset(void)
{
    uint32_t c;
    for (c = 0; c < 16u; c++) {
        ctl[c].bend = 8192; ctl[c].at = 0; ctl[c].w1 = 0; ctl[c].w2 = 0; ctl[c].foot = 0;
        ctl[c].vol = 127; ctl[c].sus = 0; ctl[c].porta_on = 1; ctl[c].porta_t = 255;
    }
}

/* ---- the patches of the mode: load, decode, wire to the engine */
static void all_sound_off(void)
{
    uint32_t v, k;
    for (v = 0; v < VZ_NVOICE; v++) vz_voice_kill(&vz_voice[v]);
    for (k = 0; k < VZ_NPART; k++) { vz_part[k].notes = 0; pc[k].nstack = 0; }
}

static void work_take(uint32_t k, uint32_t bank, uint32_t num)
{
    memcpy(work[k], bank_voice(bank, num), VZ_VOICE_LEN);
    memcpy(keep[k], work[k], VZ_VOICE_LEN);
    work_bank[k] = (uint8_t)bank;
    work_num[k] = (uint8_t)(num & 63u);
    edited[k] = 0;
}

static void patch_decode(uint32_t k)            /* after an edit, a COMPARE, a load */
{
    vz_decode(&patch[k], compare ? keep[k] : work[k]);
    vz_patch_changed(k);                        /* sounding notes' envelopes follow it */
}

static int in_zone(uint32_t zone, uint32_t note)
{
    const uint8_t *o = cur_op();
    switch (zone) {
    case Z_ALL: return 1;
    case Z_LO: return note < o[16];
    case Z_HI: return note >= o[16];
    case Z_S1: return note < o[17];
    case Z_S2: return note >= o[17] && note < o[18];
    case Z_S3: return note >= o[18] && note < o[19];
    case Z_S4: return note >= o[19];
    default: return 0;
    }
}

/* the notes the mode plays at once: the 16 voices shared by the patches one key sounds. COMBINATION and OPERATION
 * MEMORY layer patches: KEY ASSIGN "1+2" takes 2 voices a note, so 8 notes ("1+2+3+4": 4). MULTI CHANNEL: the areas'
 * POLY. (A velocity split may sound fewer patches at a key than its zones: not counted, the most is shown.) */
static uint32_t mode_notes(void)
{
    uint32_t n, k, most = 1;
    if (sys.mode == MODE_NORMAL || sys.mode == MODE_MULTI) return VZ_NVOICE;
    for (n = 0; n < 128u; n++) {
        uint32_t c = 0;
        for (k = 0; k < 4u; k++) c += pc[k].on && in_zone(pc[k].zone, n);
        if (c > most) most = c;
    }
    return VZ_NVOICE / most;
}

static void perf_setup(void)                    /* the mode's parts; voices from their memories */
{
    uint32_t k;
    all_sound_off();
    for (k = 0; k < 8u; k++) { pc[k].on = 0; vz_part[k].patch = &patch[k]; }
    if (sys.mode == MODE_NORMAL) {
        nparts = 1;
        pc[0].on = 1; pc[0].ch = sys.rx_ch; pc[0].poly = 16; pc[0].zone = Z_ALL; pc[0].fx = sys.normal_fx;
    } else if (sys.mode == MODE_MULTI) {
        nparts = 8;
        for (k = 0; k < 8u; k++) {
            vz_area_t *a = &sys.area[k];
            pc[k].on = a->poly > 0u; pc[k].ch = a->ch; pc[k].poly = a->poly; pc[k].zone = Z_ALL; pc[k].fx = a->fx;
            work_take(k, a->voice & 0x40u ? BANK_CARD : BANK_INT, a->voice & 63u);
        }
    } else {
        uint8_t *o = cur_op();
        const vz_ka_t *ka = &KA[o[0] <= 8u ? o[0] : 0];
        nparts = 4;
        for (k = 0; k < 4u; k++) {
            uint8_t *sd = o + 28u + VZ_SD_LEN * k;
            pc[k].on = ka->zone[k] != Z_OFF; pc[k].ch = sys.rx_ch; pc[k].poly = 16; pc[k].zone = ka->zone[k];
            pc[k].fx = sd;
            work_take(k, sd[0] & 0x40u ? BANK_CARD : BANK_INT, sd[0] & 63u);
        }
    }
    for (k = 0; k < 8u; k++) { patch_decode(k); pc[k].nstack = 0; pc[k].lastnote = 60; }
}

static void normal_select(uint32_t bank, uint32_t num)
{
    all_sound_off();
    sys.sel_bank = (uint8_t)bank;
    sys.sel_voice = (uint8_t)(num & 63u);
    work_take(0, bank, num);
    compare = 0;
    patch_decode(0);
    dirty_sys = 1; t_dirty = fm1_ms;
}

/* ---- the parts' controllers -> the engine (main loop, every pass) */
static void part_update(uint32_t k)
{
    vz_part_t *pt = &vz_part[k];
    const uint8_t *fx = pc[k].fx;
    const vz_ctl_t *c = &ctl[pc[k].ch];
    uint32_t range = sys.total_bend ? sys.bend_range : fx[3] & 0x3Fu, s;
    int32_t pitch = 0, vd = 0, vr = 0, td = 0, tr = 0, bias = 0, lvl;
    const uint8_t val[4] = {c->at, c->w1, c->w2, c->foot};
    if (range > 48u) range = 48u;
    pt->bend_q12 = ((int32_t)c->bend - 8192) * (int32_t)range / 2;     /* 8192 x 48 / 2 x ... fits: Q12 semitones */
    pt->bend_release = sys.total_bend ? sys.bend_rel : fx[3] >> 7;
    for (s = 0; s < 4u; s++) {                  /* AFTER TOUCH, DEF WHEEL 1, DEF WHEEL 2, FOOT VR (MENU 2-03..06) */
        uint8_t sens = fx[4u + 2u * s], en = fx[5u + 2u * s];
        int32_t amt = (int32_t)val[s] * (int32_t)(sens & 0x7Fu);      /* 0..12573 */
        if (!amt || !en) continue;
        if (!(sens & 0x80u)) amt = -amt;
        if (en & 0x80u) bias += amt;                                   /* DCA ENV BIAS: up to ~49 units  CAL */
        if (en & 0x40u) tr += amt / 99;
        if (en & 0x20u) td += amt / 99;
        if (en & 0x08u) pitch -= (amt < 0 ? -amt : amt) * 4;           /* PITCH-: up to ~12 semitones  CAL */
        if (en & 0x04u) pitch += (amt < 0 ? -amt : amt) * 4;           /* PITCH+ */
        if (en & 0x02u) vr += amt / 99;
        if (en & 0x01u) vd += amt / 99;
    }
    pt->mod_pitch_q12 = pitch;
    pt->vib_depth_add = vd; pt->vib_rate_add = vr; pt->trem_depth_add = td; pt->trem_rate_add = tr;
    pt->bias_q8 = bias;
    pt->vib_inv = (fx[1] >> 6) & 1u;
    pt->trem_inv = fx[1] >> 7;
    lvl = sys.mode == MODE_MULTI ? sys.area[k].level : fx[12];
    if (lvl > 99) lvl = 99;
    pt->level_q15 = lvl * 331 * (sys.vol_in ? c->vol : 127) / 127;
    pitch = 0;
    if (sys.mode != MODE_NORMAL) {              /* COMBINATION PITCH (MENU 2-08), MULTI PITCH (2-18) */
        int32_t note = fx[14] & 0x7Fu, fine = fx[13] >> 2;
        pitch = note * 4096 + fine * 64;
        if (!(fx[14] & 0x80u)) pitch = -pitch;
    }
    pt->pitch_q12 = pitch;
}

static uint32_t porta_time(uint32_t k)          /* 0..99; 0 = none */
{
    const uint8_t *fx = pc[k].fx;
    uint32_t t = fx[2] & 0x7Fu;
    if (!ctl[pc[k].ch].porta_on) return 0;
    if (ctl[pc[k].ch].porta_t != 255u) t = ctl[pc[k].ch].porta_t * 99u / 127u;
    return t > 99u ? 99u : t;
}

/* ---- notes */

static vz_voice_t *voice_alloc(uint32_t k)
{
    uint32_t v, n = 0, best = 0xFFFFFFFFu;
    vz_voice_t *pick = 0, *oldest_part = 0;
    for (v = 0; v < VZ_NVOICE; v++)
        if (vz_voice[v].active && vz_voice[v].part == k) {
            n++;
            if (!oldest_part || vz_voice[v].age < oldest_part->age) oldest_part = &vz_voice[v];
        }
    if (n >= pc[k].poly && oldest_part) { vz_voice_kill(oldest_part); return oldest_part; }
    for (v = 0; v < VZ_NVOICE; v++) {           /* free, else the oldest released, else the oldest */
        vz_voice_t *x = &vz_voice[v];
        uint32_t score = !x->active ? 0u : !x->gate ? 0x40000000u + x->age : 0x80000000u + x->age;
        if (score < best) { best = score; pick = x; }
    }
    if (pick->active) vz_voice_kill(pick);
    return pick;
}

static int32_t xfade_q15(uint32_t k, uint32_t note)   /* MENU 2-13 POS CROSSFADE: this patch's level at the key */
{
    const uint8_t *o = cur_op();
    const vz_ka_t *ka = &KA[o[0] <= 8u ? o[0] : 0];
    uint32_t lo, hi, seg;
    int32_t up;
    if (sys.mode == MODE_NORMAL || sys.mode == MODE_MULTI || !(o[15] & 2u) || !ka->layered) return 32767;
    if (!ka->xfade4) {                          /* 2 patches: 1 fades out, 2 fades in between the two points */
        if (k > 1u) return 32767;
        lo = o[20]; hi = o[21];
        up = note <= lo ? 0 : note >= hi || hi <= lo ? 32767 : (int32_t)((note - lo) * 32767u / (hi - lo));
        return k == 0u ? 32767 - up : up;
    }
    /* 4 patches: LOWER 1->2, MIDDLE 2->3, UPPER 3->4 */
    for (seg = 0; seg < 3u; seg++) {
        lo = o[22u + 2u * seg]; hi = o[23u + 2u * seg];
        if (note < hi || seg == 2u) break;
    }
    lo = o[22u + 2u * seg]; hi = o[23u + 2u * seg];
    up = note <= lo ? 0 : note >= hi || hi <= lo ? 32767 : (int32_t)((note - lo) * 32767u / (hi - lo));
    if (k == seg) return 32767 - up;
    if (k == seg + 1u) return up;
    return 0;
}

static int32_t fx_porta_rate(uint32_t k, int32_t dist, uint32_t t);
static void start_voice(uint32_t k, uint32_t key, uint32_t note, uint32_t vel)
{
    vz_voice_t *v;
    int32_t from = (int32_t)0x80000000, lvl = xfade_q15(k, note);
    uint32_t pt = porta_time(k), solo = pc[k].fx[1] & 0x08u;
    if (!lvl) return;
    if (solo) {                                 /* SOLO: one note, legato glides */
        uint32_t i;
        for (i = 0; i < VZ_NVOICE; i++) {
            vz_voice_t *x = &vz_voice[i];
            if (x->active && x->part == k && x->gate) {
                x->pitch_to = ((int32_t)note - 69) * 4096;
                if (!pt) x->pitch = x->pitch_to;
                else {
                    int32_t d = x->pitch_to - x->pitch;
                    x->porta_step = (fx_porta_rate(k, d < 0 ? -d : d, pt));
                }
                x->note = (uint8_t)note; x->key = (uint8_t)key; x->held = 1;
                return;
            }
        }
    }
    if (pt) from = ((int32_t)pc[k].lastnote - 69) * 4096;
    v = voice_alloc(k);
    vz_note_on(v, k, note, vel, from);
    v->key = (uint8_t)key;
    v->lvl_q15 = lvl;
    if (pt) {
        int32_t d = v->pitch_to - from;
        v->porta_step = fx_porta_rate(k, d < 0 ? -d : d, pt);
    }
    pc[k].lastnote = (uint8_t)note;
}

/* DELAY TRIG (MENU 2-14): a patch's notes start late */
#define NDELAY 32u
static struct { uint32_t due; uint8_t part, key, note, vel, used; } dly[NDELAY];

static void note_on(uint32_t ch, uint32_t key, uint32_t vel, int panel)
{
    uint32_t k;
    int32_t n = (int32_t)(key & 127u) + sys.transpose;    /* ai_comment: (bit 7: the sequencer's) */
    if (n < 0 || n > 127) return;
    for (k = 0; k < nparts; k++) {
        const uint8_t *fx = pc[k].fx;
        uint32_t v = vel, d;
        if (!pc[k].on) continue;
        if (!panel && pc[k].ch != ch) continue;
        if (!in_zone(pc[k].zone, (uint32_t)n)) continue;
        if (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM) {
            if (KA[cur_op()[0] <= 8u ? cur_op()[0] : 0].layered && (vel < fx[15] || vel > fx[16])) continue;   /* VEL SPLIT */
            if (fx[1] & 0x20u) v = 128u - vel;  /* VEL INVERSE */
        }
        if (pc[k].nstack < 8u) pc[k].stack[pc[k].nstack++] = (uint8_t)key;
        d = sys.mode == MODE_NORMAL || sys.mode == MODE_MULTI ? 0u : fx[17] & 0x7Fu;
        if (d) {                                /* CAL: 0..99 -> 0..~2 s */
            uint32_t i;
            for (i = 0; i < NDELAY; i++)
                if (!dly[i].used) {
                    dly[i].used = 1; dly[i].due = fm1_ms + d * d / 5u; dly[i].part = (uint8_t)k;
                    dly[i].key = (uint8_t)key; dly[i].note = (uint8_t)n; dly[i].vel = (uint8_t)v;
                    break;
                }
        } else
            start_voice(k, key, (uint32_t)n, v);
    }
}

static void voice_off(vz_voice_t *v)
{
    const vz_ctl_t *c = &ctl[pc[v->part].ch];
    v->held = 0;
    if (c->sus && (pc[v->part].fx[1] & 0x10u)) return;   /* the pedal holds it (SUSTAIN PEDAL ENA, MENU 2-10) */
    vz_note_off(v);
}

static void note_off(uint32_t ch, uint32_t key, int panel)
{
    uint32_t k, i;
    for (i = 0; i < NDELAY; i++)                /* a delayed note let go before it started */
        if (dly[i].used && dly[i].key == key && (panel || pc[dly[i].part].ch == ch)) dly[i].used = 0;
    for (k = 0; k < nparts; k++) {
        uint32_t j, w = 0;
        if (!pc[k].on || (!panel && pc[k].ch != ch)) continue;
        for (j = 0; j < pc[k].nstack; j++) if (pc[k].stack[j] != key) pc[k].stack[w++] = pc[k].stack[j];
        pc[k].nstack = (uint8_t)w;
        for (i = 0; i < VZ_NVOICE; i++) {
            vz_voice_t *v = &vz_voice[i];
            if (!v->active || v->part != k || !v->held || v->key != key) continue;
            if ((pc[k].fx[1] & 0x08u) && w) {   /* SOLO: back to the key still held last */
                uint32_t back = pc[k].stack[w - 1u];
                int32_t n = (int32_t)(back & 127u) + sys.transpose;
                uint32_t pt = porta_time(k);
                v->key = (uint8_t)back;
                v->note = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
                v->pitch_to = ((int32_t)v->note - 69) * 4096;
                if (!pt) v->pitch = v->pitch_to;
                else { int32_t d = v->pitch_to - v->pitch; v->porta_step = fx_porta_rate(k, d < 0 ? -d : d, pt); }
                continue;
            }
            voice_off(v);
        }
    }
}

static void sustain(uint32_t ch, uint32_t on)
{
    uint32_t i;
    ctl[ch].sus = (uint8_t)on;
    if (on) return;
    for (i = 0; i < VZ_NVOICE; i++) {
        vz_voice_t *v = &vz_voice[i];
        if (v->active && v->gate && !v->held && pc[v->part].ch == ch) vz_note_off(v);
    }
}

static void delay_poll(void)
{
    uint32_t i;
    for (i = 0; i < NDELAY; i++)
        if (dly[i].used && (int32_t)(fm1_ms - dly[i].due) >= 0) {
            dly[i].used = 0;
            start_voice(dly[i].part, dly[i].key, dly[i].note, dly[i].vel);
        }
}

/* portamento: TIME mode = the same time whatever the interval, RATE mode = the same speed (MENU 2-01 MODE).
 * CAL: time 0..99 -> 0..~4 s for an octave (RATE) or for any glide (TIME). Returns Q12 semitones per block. */
static int32_t fx_porta_rate(uint32_t k, int32_t dist, uint32_t t)
{
    uint32_t blocks = 1u + (t * t * 11u) / 40u;          /* 99 -> ~2696 blocks = ~1 s; 50 -> 688 (0.25 s)  CAL */
    if (pc[k].fx[2] & 0x80u) {                  /* RATE: an octave takes that long */
        int32_t s = 49152 / (int32_t)blocks;
        return s ? s : 1;
    }
    return dist / (int32_t)blocks ? dist / (int32_t)blocks : 1;
}

#if VZ_SEQ
#include "vz_seq.h"
#endif

/* ---- MIDI in */
static void prog_change(uint32_t ch, uint32_t n)
{
    uint32_t bank, num;
    if (sys.prog == 2u) return;                 /* DIS */
    if (sys.prog == 1u) { if (n > 63u) return; bank = sys.mode == MODE_OPMEM ? sys.sel_op_bank : sys.sel_bank; num = n; }
    else { bank = n >= 64u ? BANK_CARD : BANK_INT; num = n & 63u; }
    if (bank == BANK_PRESET) bank = BANK_INT;
    if (sys.mode == MODE_NORMAL && ch == sys.rx_ch) normal_select(bank, num);
    else if (sys.mode == MODE_OPMEM && ch == sys.rx_ch) {
        sys.sel_op_bank = (uint8_t)bank; sys.sel_op = (uint8_t)num;
        memcpy(opw, bank_op(bank, num), VZ_OP_LEN);
        perf_setup();
    } else if (sys.mode == MODE_MULTI) {
        uint32_t k;
        for (k = 0; k < 8u; k++)
            if (sys.area[k].ch == ch) {
                sys.area[k].voice = (uint8_t)((bank == BANK_CARD ? 0x40u : 0u) | num);
                work_take(k, bank, num);
                patch_decode(k);
            }
    }
}

static void midi_msg(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t ch = st & 15u;
#if VZ_SEQ
    if (ch == sys.rx_ch && ((st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u))     /* ai_comment: record MIDI too */
        seq_input((st & 0xF0u) == 0x90u && d2, d1, d2);
#endif
    switch (st & 0xF0u) {
    case 0x90: if (d2) { note_on(ch, d1, d2, 0); break; } /* fall through */
    case 0x80: note_off(ch, d1, 0); break;
    case 0xD0: ctl[ch].at = (uint8_t)d1; break;
    case 0xE0: ctl[ch].bend = (uint16_t)(d1 | d2 << 7); break;
    case 0xC0: prog_change(ch, d1); break;
    case 0xB0:
        if (d1 == 1u) ctl[ch].w1 = (uint8_t)d2;
        else if (sys.cont_no && d1 == sys.cont_no) ctl[ch].w2 = (uint8_t)d2;
        else if (d1 == 4u) ctl[ch].foot = (uint8_t)d2;
        else if (d1 == 5u) ctl[ch].porta_t = (uint8_t)d2;
        else if (d1 == 7u) ctl[ch].vol = (uint8_t)d2;
        else if (d1 == 64u) sustain(ch, d2 >= 64u);
        else if (d1 == 65u) ctl[ch].porta_on = d2 >= 64u;
        else if (d1 == 122u) local_on = d2 >= 64u;
        else if (d1 >= 120u) {                  /* all sound / notes off, reset controllers, the mode messages */
            uint32_t i;
            if (d1 == 121u) { ctl[ch].bend = 8192; ctl[ch].at = ctl[ch].w1 = ctl[ch].w2 = ctl[ch].foot = 0; sustain(ch, 0); }
            else for (i = 0; i < VZ_NVOICE; i++)
                if (vz_voice[i].active && pc[vz_voice[i].part].ch == ch) { if (d1 == 120u) vz_voice_kill(&vz_voice[i]); else vz_note_off(&vz_voice[i]); }
        }
        break;
    default: break;
    }
}

static void midi_in(void)
{
    uint8_t st, d1, d2;
    while (midi_get(&st, &d1, &d2))
        if (st < 0xF0u) midi_msg(st, d1, d2);
}

/* ---- SysEx: what the parser hands over (vz_sysex.h) */
static uint32_t ui_flash_until;
static char ui_flash[24];
static void ui_message(const char *s, uint32_t ms);

static void sx_got_voice(uint32_t area, const uint8_t *v)
{
    uint32_t k = area >= 0x41u && area <= 0x44u && sys.mode != MODE_NORMAL ? area - 0x41u : 0u;
    memcpy(work[k], v, VZ_VOICE_LEN);
    edited[k] = 1;
    patch_decode(k);
    ui_message("VOICE RECEIVED", 1500);
}
static void sx_got_op(const uint8_t *o)
{
    memcpy(cur_op(), o, VZ_OP_LEN);
    if (sys.mode == MODE_COMBI) dirty_sys = 1, t_dirty = fm1_ms;
    if (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM) perf_setup();
    ui_message("OPERATION RECEIVED", 1500);
}
static void sx_send_voice(uint32_t area)
{
    uint32_t k = area >= 0x41u && area <= 0x44u ? area - 0x41u : 0u;
    sx_dump_voice(work[k], area);
}
static void sx_send_op(void) { sx_dump_op(cur_op()); }
static void sx_bank_begin(void) { all_sound_off(); ui_message("LOADING...", 30000); }
static void sx_bank_end(uint32_t voices, uint32_t ops, uint32_t bad)
{
    if (bad && !voices && !ops) { ui_message(sys.prot_int ? "PROTECT ON" : "LOAD ERROR", 2000); return; }
    dirty_int = 1; t_dirty = fm1_ms;
    ui_message(bad ? "LOAD: CHECKSUM ERR" : "LOAD OK!", 2000);
    perf_setup();
    if (sys.mode == MODE_NORMAL) normal_select(sys.sel_bank, sys.sel_voice);
}
static void sx_wire(const uint8_t *p, uint32_t n)
{
#if defined(HOST_SYSEX_OUT)
    HOST_SYSEX_OUT(p, n);                       /* (an FM1VST core: fm1core/core_vz1.c) */
#elif defined(DINGHY_HOST)
    FILE *f = fopen("build/host/vz1-out.syx", "ab");
    if (f) { fwrite(p, 1, n, f); fclose(f); }
    printf("%6u ms  SysEx out %u bytes (%02X %02X %02X %02X %02X %02X)\n", fm1_ms, n, p[0], p[1], p[2], p[3], p[4], p[5]);
#else
    ota_wire_send(p, n);
#endif
}

/* ---- the panel and the LCD */
#include "vz_ui.h"

/* ---- the audio interrupt */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t i;
#if VZ_SEQ
    clock_audio(n);                             /* ai_comment: the sequencer's ticks */
#endif
    vz_render(out, n);
    for (i = 0; i < 2u * n; i++) {              /* a soft knee above -6 dBFS: 16 notes of 8 modules stay musical */
        int32_t x = out[i], a = x < 0 ? -x : x;
        if (a > 16384) { a = 16384 + ((a - 16384) >> 1); if (a > 32767) a = 32767; out[i] = x < 0 ? -a : a; }
    }
}

static uint32_t idle_ok;
static void app_idle(void)
{
    if (!idle_ok) return;
    idle_ok = 0;                                /* (never inside itself) */
    midi_in();
    sx_poll();
#if VZ_SEQ
    seq_poll();                                 /* ai_comment: steps keep time through a redraw */
#endif
    idle_ok = 1;
}
#ifdef DINGHY_HOST
static void app_idle_host(void) { sx_poll(); }
#endif

static int quiet(void)
{
    uint32_t v;
    for (v = 0; v < VZ_NVOICE; v++) if (vz_voice[v].active) return 0;
    return 1;
}

static void save_poll(void)                     /* 2 s after the last change, while nothing sounds: an erase stalls
                                                   the sound for ~50 ms a sector */
{
#if VZ_SEQ
    if (seq_busy()) return;                     /* ai_comment: an erase would stall the beat */
    if (!(dirty_int | dirty_card | dirty_sys | (dirty_seq && !clk_run && !sq.rec)) || !quiet() || fm1_ms - t_dirty < 2000u) return;
    if (dirty_seq && !clk_run && !sq.rec) seq_save();   /* ai_comment: 4 sectors: not while keys are being entered */
#else
    if (!(dirty_int | dirty_card | dirty_sys) || !quiet() || fm1_ms - t_dirty < 2000u) return;
#endif
    if (dirty_sys) { sys_check(); settings_save(&sys, sizeof sys); dirty_sys = 0; }
    if (dirty_int) { bank_save(BANK_INT); dirty_int = 0; }
    if (dirty_card) { bank_save(BANK_CARD); dirty_card = 0; }
}

static void app_main(void)
{
    int init_all = (fm1_in.buttons >> BTN_SAVE) & 1u;   /* WRITE held at power on: SYSTEM ALL INITIALIZE */
    uint32_t k;
    ctl_reset();
    if (settings_load(&sys, sizeof sys) || sys.ver != SYS_VER) sys_defaults();
    sys_check();
    if (bank_load(BANK_INT)) { bank_factory(BANK_INT); dirty_int = 1; }
    if (bank_load(BANK_CARD)) { bank_factory(BANK_CARD); dirty_card = 1; }
    vz_master_q12 = sys.tune * 65;              /* 1.6 cents a step */
    memcpy(opw, bank_op(sys.sel_op_bank, sys.sel_op), VZ_OP_LEN);
    for (k = 0; k < 8u; k++) work_take(k, BANK_INT, k);
    perf_setup();
    if (sys.mode == MODE_NORMAL) normal_select(sys.sel_bank, sys.sel_voice);
#if VZ_SEQ
    seq_load();
#endif
    ui_init(init_all);
    for (;;) {
        if (mirror_poll()) ui_redraw_all();
        platform_poll();
        sx_poll();
        midi_in();
#if VZ_SEQ
        seq_poll();
#endif
        delay_poll();
        for (k = 0; k < nparts; k++) if (pc[k].on) part_update(k);
        ui_poll();
        idle_ok = 1;
        ui_draw();
        idle_ok = 0;
        save_poll();
    }
}
