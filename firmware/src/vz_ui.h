/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ-1's panel on the FM-1: its modes, its three menus and their functions (owner's manual pp. 33-78), the
 * LCD, graphic editing (DISPLAY), WRITE / COPY / INITIALIZE, COMPARE/RECALL. Included by vz1.c.
 *
 * A function is a list of parameters; each is one kind of value (the K_* below) at one place in the voice, the
 * operation, or the system settings, shown in the VZ-1's own words and ranges. SELECT moves the cursor, KNOBS 1-4
 * turn the four parameters from the cursor on (KNOB 1 the one at the cursor), PRESETS picks the module (MENU 1) or
 * the patch / area (MENU 2), ALGORITHM picks the function, as MENU + VALUE do on the VZ-1. */
#include "vz_bank_init.h"

#define C_LCD RGB(172, 186, 92)                 /* the VZ-1's backlit LCD: yellow-green, dark dots */
#define C_DOT RGB(28, 36, 20)
#define C_LDIM RGB(110, 124, 60)
#define C_HEAD RGB(255, 170, 40)
#define C_GREY RGB(120, 120, 120)
#define C_TXT RGB(210, 210, 210)
#define LCD_Y 30u
#define LCD_H 168u

enum { PG_PLAY, PG_MENU, PG_WRITE, PG_COPY, PG_INITALL, PG_SEQ };

enum {                                          /* the kinds of parameter */
    K_NONE,
    /* MENU 1: the voice */
    K_LINE, K_EXT, K_WAVE, K_POL, K_OCT, K_NOTE, K_FINE, K_HARM, K_FIX, K_RANGE, K_RATE, K_LEVEL, K_PDEPTH, K_PRANGE,
    K_KFKEY, K_KFLVL, K_VCURVE, K_VSENS, K_LFOWAVE, K_LFODEPTH, K_LFORATE, K_LFODELAY, K_LFOMULTI, K_OCTAVE, K_DDEPTH,
    K_AMPSENS, K_TOTAL, K_VREN, K_NAME,
    /* MENU 2: sound data, the operation */
    K_PMODE, K_PTIME, K_SOLO, K_BRANGE, K_BREL, K_SENS, K_EN, K_LEV2, K_CNOTE, K_CFINE, K_SPLIT, K_SUSEN, K_VMIN,
    K_VMAX, K_VELINV, K_XFON, K_XF, K_DELAY, K_VIBINV, K_TREMINV, K_OPNAME, K_CCOPY,
    /* MENU 3: the system */
    K_TUNE, K_TRANSP, K_PROT, K_SLDIR, K_SLMED, K_SLDATA, K_EXEC, K_RXCH, K_TXCH, K_PROG, K_EXCL, K_CONT, K_VOLIN,
    K_TBEND, K_TRANGE, K_TREL, K_FORMAT, K_PRESET, K_KVEL, K_KOCT,
};
typedef struct { uint8_t kind, a; } prm_t;

static struct {
    uint8_t page, menu, fn[4], cur, mod, part, graphic, dirty, all;
    uint8_t w_bank, w_num, w_what;              /* WRITE: where to, what (0 the voice / combination, 1 the patch) */
    uint8_t c_dest;                             /* COPY: the module (8 = INITIALIZE) */
    uint8_t sl_dir, sl_med, sl_data;            /* MENU 3-02 */
    uint8_t preset, combicopy;
    uint8_t seq_clear;                          /* ai_comment: CLEAR PATTERN asks YES / NO */
    uint8_t oct_both, prev_keys_valid;
    uint32_t prev_keys;
    uint8_t held_note[27];
    uint32_t lit_drawn, msg_drawn;
} ui;

static void ui_message(const char *s, uint32_t ms)
{
    uint32_t i;
    for (i = 0; s[i] && i < sizeof ui_flash - 1u; i++) ui_flash[i] = s[i];
    ui_flash[i] = 0;
    ui_flash_until = fm1_ms + ms;
    ui.dirty = 1;
}

/* ---- the functions */
static const char *const M1_NAME[19] = {
    "LINE", "WAVE FORM", "DETUNE", "DCO ENVELOPE", "DCO ENV DEPTH", "DCO KF LEVEL", "DCO VEL LEVEL", "VIBRATO",
    "OCTAVE", "DCA ENVELOPE", "DCA ENV DEPTH", "DCA KF LEVEL", "DCA VEL LEVEL", "TREMOLO", "AMP SENS", "TOTAL LEVEL",
    "KF RATE", "VEL RATE", "VOICE NAME"};
static const char *const M2_NAME[19] = {
    "OPERATION NAME", "PORTAMENTO/SOLO", "PITCH BEND", "AFTER TOUCH", "DEF WHEEL 1", "DEF WHEEL 2", "FOOT VR",
    "LEVEL", "PITCH", "SPLIT POINT", "SUSTAIN PEDAL", "VEL SPLIT", "VEL INVERSE", "POS CROSSFADE", "DELAY TRIG",
    "VIBRATO INV", "TREMOLO INV", "COMBI COPY", "PITCH"};
static const char *const M3_NAME[9] = {
    "TUNE/TRANSPOSE", "MEMORY PROTECT", "SAVE/LOAD", "MIDI CH", "MIDI DATA", "PITCH BEND", "CARD FORMAT",
    "PRESET CALL", "FM-1 KEYS"};
static const uint8_t NFN[4] = {0, 19, 19, 9};
#define M1_PER_MODULE 0x5607u                   /* bits: 00 01 02 09 10 11 12 14 (17: page 3) */

static int fn_ok(uint32_t menu, uint32_t fn)    /* the modes each function works in (manual p. 18) */
{
    uint32_t m = sys.mode;
    if (menu == 1u) return m == MODE_NORMAL || m == MODE_COMBI;
    if (menu == 2u) {
        if (fn == 0u) return m == MODE_OPMEM;
        if (fn <= 6u) return m != MODE_OPMEM;
        if (fn == 18u) return m == MODE_MULTI;
        return m == MODE_COMBI;
    }
    return menu == 3u && (fn != 7u || m == MODE_NORMAL);
}

static uint8_t *V(void) { return work[ui.part]; }
static uint8_t *FX(void)
{
    if (sys.mode == MODE_NORMAL) return sys.normal_fx;
    if (sys.mode == MODE_MULTI) return sys.area[ui.part & 7u].fx;
    return cur_op() + 28u + VZ_SD_LEN * (ui.part & 3u);
}

static uint32_t fn_params(prm_t *p)             /* the current function's parameters -> p[], their count */
{
    uint32_t n = 0, s, f = ui.fn[ui.menu];
    const uint8_t *v = V();
#define P(k, x) (p[n].kind = (uint8_t)(k), p[n].a = (uint8_t)(x), n++)
    if (ui.menu == 1u) switch (f) {
    case 0: P(K_LINE, 0); if (ui.mod < 6u) P(K_EXT, 0); break;
    case 1: P(K_WAVE, 0); break;
    case 2: P(K_FIX, 0);
        if (v[5u + 2u * ui.mod] & 2u) { P(K_RANGE, 0); P(K_OCT, 0); P(K_NOTE, 0); P(K_FINE, 0); }
        else { P(K_HARM, 0); P(K_POL, 0); P(K_OCT, 0); P(K_NOTE, 0); P(K_FINE, 0); }
        break;
    case 3: for (s = 0; s < 8u; s++) { P(K_RATE, s | 0x80u); P(K_LEVEL, s | 0x80u); } break;
    case 4: P(K_PDEPTH, 0); P(K_PRANGE, 0); break;
    case 5: for (s = 0; s < 6u; s++) { P(K_KFKEY, s | 0x10u); P(K_KFLVL, s | 0x10u); } break;
    case 6: P(K_VCURVE, 1); P(K_VSENS, 1); break;
    case 7: P(K_LFOWAVE, 0); P(K_LFODEPTH, 0); P(K_LFORATE, 0); P(K_LFODELAY, 0); P(K_LFOMULTI, 0); break;
    case 8: P(K_OCTAVE, 0); break;
    case 9: for (s = 0; s < 8u; s++) { P(K_RATE, s); P(K_LEVEL, s); } break;
    case 10: P(K_DDEPTH, 0); break;
    case 11: for (s = 0; s < 6u; s++) { P(K_KFKEY, s); P(K_KFLVL, s); } break;
    case 12: P(K_VCURVE, 0); P(K_VSENS, 0); break;
    case 13: P(K_LFOWAVE, 1); P(K_LFODEPTH, 1); P(K_LFORATE, 1); P(K_LFODELAY, 1); P(K_LFOMULTI, 1); break;
    case 14: P(K_AMPSENS, 0); break;
    case 15: P(K_TOTAL, 0); break;
    case 16: for (s = 0; s < 6u; s++) { P(K_KFKEY, s | 0x20u); P(K_KFLVL, s | 0x20u); } break;
    case 17: P(K_VCURVE, 2); P(K_VSENS, 2);
        for (s = 0; s <= (uint32_t)(v[173] >> 4 & 7u); s++) P(K_VREN, s | 0x10u);          /* page 2: PITCH ENV */
        for (s = 0; s <= (uint32_t)(v[165u + ui.mod] >> 4 & 7u); s++) P(K_VREN, s);        /* page 3: AMP ENV */
        break;
    case 18: for (s = 0; s < 12u; s++) P(K_NAME, s); break;
    }
    else if (ui.menu == 2u) {
        const uint8_t *o = cur_op();
        const vz_ka_t *ka = &KA[o[0] <= 8u ? o[0] : 0];
        switch (f) {
        case 0: for (s = 0; s < 12u; s++) P(K_OPNAME, s); break;
        case 1: P(K_PMODE, 0); P(K_PTIME, 0); P(K_SOLO, 0); break;
        case 2: P(K_BRANGE, 0); P(K_BREL, 0); break;
        case 3: case 4: case 5: case 6:
            P(K_SENS, f - 3u);
            for (s = 0; s < 8u; s++) P(K_EN, (f - 3u) | s << 4);
            break;
        case 7: P(K_LEV2, 0); break;
        case 8: case 18: P(K_CNOTE, 0); P(K_CFINE, 0); break;
        case 9: if (ka->zone[0] == Z_S1) { P(K_SPLIT, 1); P(K_SPLIT, 2); P(K_SPLIT, 3); } else if (!ka->layered || ka->zone[0] == Z_LO) P(K_SPLIT, 0); break;
        case 10: P(K_SUSEN, 0); break;
        case 11: if (ka->layered) { P(K_VMIN, 0); P(K_VMAX, 0); } break;
        case 12: if (ka->layered) P(K_VELINV, 0); break;
        case 13: if (ka->layered && ka->zone[0] == Z_ALL) {
                P(K_XFON, 0);
                if (ka->xfade4) for (s = 2; s < 8u; s++) P(K_XF, s); else { P(K_XF, 0); P(K_XF, 1); }
            }
            break;
        case 14: if (ka->layered) P(K_DELAY, 0); break;
        case 15: if (ka->layered) P(K_VIBINV, 0); break;
        case 16: if (ka->layered) P(K_TREMINV, 0); break;
        case 17: P(K_CCOPY, 0); break;
        }
    } else switch (f) {
    case 0: P(K_TUNE, 0); P(K_TRANSP, 0); break;
    case 1: P(K_PROT, 0); P(K_PROT, 1); break;
    case 2: P(K_SLDIR, 0); P(K_SLMED, 0); P(K_SLDATA, 0); P(K_EXEC, 0); break;
    case 3: P(K_RXCH, 0); P(K_TXCH, 0); break;
    case 4: P(K_PROG, 0); P(K_EXCL, 0); P(K_CONT, 0); P(K_VOLIN, 0); break;
    case 5: P(K_TBEND, 0); P(K_TRANGE, 0); P(K_TREL, 0); break;
    case 6: P(K_FORMAT, 0); break;
    case 7: P(K_PRESET, 0); break;
    case 8: P(K_KVEL, 0); P(K_KOCT, 0); break;
    }
#undef P
    return n;
}

/* the byte of a key follow curve: which 0 DCA (the module), 1 DCO, 2 RATE */
static uint8_t *kf_byte(uint32_t a, uint32_t lvl)
{
    uint32_t which = a >> 4, pt = a & 15u;
    uint32_t base = which == 0u ? 184u + 12u * ui.mod : which == 1u ? 280u : 292u;
    return V() + base + 2u * pt + lvl;
}
static uint8_t *vc_byte(uint32_t which) { return V() + (which == 0u ? 304u + ui.mod : which == 1u ? 312u : 313u); }
static uint8_t *lfo_byte(uint32_t a, uint32_t i) { return V() + (a ? 318u : 314u) + i; }
static uint32_t env_m(uint32_t a) { return a & 0x80u ? 8u : ui.mod; }

/* ---- a parameter's value as the VZ-1 shows it */
static int32_t prm_get(prm_t p)
{
    uint8_t *v = V(), *fx = FX(), *o = cur_op();
    uint32_t m = ui.mod, b;
    switch (p.kind) {
    case K_LINE: b = v[1u + m / 2u] >> 6; return b == 0u ? 0 : b == 2u ? 1 : 2;   /* MIX RING PHASE */
    case K_EXT: return (v[0] >> (m / 2u)) & 1u;
    case K_WAVE: return m & 1u ? (v[1u + m / 2u] >> 3) & 7u : v[1u + m / 2u] & 7u;
    case K_POL: return v[6u + 2u * m] >> 7;
    case K_OCT: return (v[6u + 2u * m] & 0x7Fu) / 12u;
    case K_NOTE: return (v[6u + 2u * m] & 0x7Fu) % 12u;
    case K_FINE: return v[5u + 2u * m] >> 2;
    case K_HARM: {                              /* the nearest harmonic (1..64) of the detune; 0: below the note */
        int32_t d = (int32_t)(v[6u + 2u * m] & 0x7Fu) * 64 + (v[5u + 2u * m] >> 2), best = 0, bd = 1 << 30, h;
        if (!(v[6u + 2u * m] & 0x80u) && d) return 0;
        for (h = 0; h < 64; h++) { int32_t e = d - VZ_HARM[h]; if (e < 0) e = -e; if (e < bd) { bd = e; best = h + 1; } }
        return best;
    }
    case K_FIX: return (v[5u + 2u * m] >> 1) & 1u;
    case K_RANGE: return v[5u + 2u * m] & 1u;
    case K_RATE: return (int32_t)rate_out(v[21u + 18u * (p.a & 7u) + env_m(p.a)] & 0x7Fu);
    case K_LEVEL: b = v[30u + 18u * (p.a & 7u) + env_m(p.a)] & 0x7Fu;
        if (p.a & 0x80u) return (int32_t)b - 64;
        return b > 28u ? (int32_t)b - 28 : 0;
    case K_PDEPTH: return 63 - (v[183] & 0x3F);
    case K_PRANGE: return v[183] >> 7;
    case K_KFKEY: return *kf_byte(p.a, 0) & 0x7Fu;
    case K_KFLVL: b = *kf_byte(p.a, 1) & 0x7Fu;
        if ((p.a >> 4) == 0u) return b >= 99u ? 0 : 99 - (int32_t)b;
        if ((p.a >> 4) == 1u) return 63 - (int32_t)(b & 0x3Fu);
        return (int32_t)rate_out(b);
    case K_VCURVE: return (*vc_byte(p.a) >> 5) + 1;
    case K_VSENS: return *vc_byte(p.a) & 0x1F;
    case K_LFOWAVE: return *lfo_byte(p.a, 0) & 3u;
    case K_LFODEPTH: return (int32_t)rate_out(*lfo_byte(p.a, 1) & 0x7Fu);
    case K_LFORATE: return (int32_t)rate_out(*lfo_byte(p.a, 2) & 0x7Fu);
    case K_LFODELAY: return (int32_t)rate_out(*lfo_byte(p.a, 3) & 0x7Fu);
    case K_LFOMULTI: return (*lfo_byte(p.a, 0) >> 3) & 1u;
    case K_OCTAVE: b = (v[314] >> 5) & 3u; return v[314] & 0x80u ? (int32_t)b : -(int32_t)b;
    case K_DDEPTH: b = v[175u + m] & 0x7Fu; return b >= 99u ? 0 : 99 - (int32_t)b;
    case K_AMPSENS: return v[165u + m] & 7u;
    case K_TOTAL: return 99 - (int32_t)(v[174] > 99u ? 99u : v[174]);
    case K_VREN: return v[21u + 18u * (p.a & 7u) + (p.a & 0x10u ? 8u : m)] >> 7;
    case K_NAME: return v[322u + p.a];
    case K_PMODE: return fx[2] >> 7;
    case K_PTIME: return fx[2] & 0x7F;
    case K_SOLO: return (fx[1] >> 3) & 1u;
    case K_BRANGE: return fx[3] & 0x3F;
    case K_BREL: return fx[3] >> 7;
    case K_SENS: b = fx[4u + 2u * p.a]; return fx[4u + 2u * p.a] & 0x80u ? (int32_t)(b & 0x7Fu) : -(int32_t)(b & 0x7Fu);
    case K_EN: return (fx[5u + 2u * (p.a & 3u)] >> (7u - (p.a >> 4))) & 1u;
    case K_LEV2: return fx[12];
    case K_CNOTE: b = fx[14] & 0x7Fu; return fx[14] & 0x80u ? (int32_t)b : -(int32_t)b;
    case K_CFINE: return fx[13] >> 2;
    case K_SPLIT: return o[16u + p.a];
    case K_SUSEN: return (fx[1] >> 4) & 1u;
    case K_VMIN: return fx[15];
    case K_VMAX: return fx[16];
    case K_VELINV: return (fx[1] >> 5) & 1u;
    case K_XFON: return (o[15] >> 1) & 1u;
    case K_XF: return o[20u + p.a];
    case K_DELAY: return fx[17];
    case K_VIBINV: return (fx[1] >> 6) & 1u;
    case K_TREMINV: return fx[1] >> 7;
    case K_OPNAME: return o[1u + p.a];
    case K_CCOPY: return ui.combicopy;
    case K_TUNE: return sys.tune;
    case K_TRANSP: return sys.transpose;
    case K_PROT: return p.a ? sys.prot_card : sys.prot_int;
    case K_SLDIR: return ui.sl_dir;
    case K_SLMED: return ui.sl_med;
    case K_SLDATA: return ui.sl_data;
    case K_RXCH: return sys.rx_ch + 1;
    case K_TXCH: return sys.tx_ch + 1;
    case K_PROG: return sys.prog;
    case K_EXCL: return sys.excl;
    case K_CONT: return sys.cont_no;
    case K_VOLIN: return sys.vol_in;
    case K_TBEND: return sys.total_bend;
    case K_TRANGE: return sys.bend_range;
    case K_TREL: return sys.bend_rel;
    case K_PRESET: return ui.preset;
    case K_KVEL: return sys.vel;
    case K_KOCT: return sys.oct;
    default: return 0;
    }
}

static void prm_range(prm_t p, int32_t *lo, int32_t *hi)
{
    static const struct { uint8_t kind; int8_t lo; uint8_t hi; } R[] = {
        {K_LINE, 0, 2}, {K_EXT, 0, 1}, {K_WAVE, 0, 7}, {K_POL, 0, 1}, {K_OCT, 0, 10}, {K_NOTE, 0, 11}, {K_FINE, 0, 63},
        {K_HARM, 1, 64}, {K_FIX, 0, 1}, {K_RANGE, 0, 1}, {K_RATE, 0, 99}, {K_PDEPTH, 0, 63}, {K_PRANGE, 0, 1},
        {K_KFKEY, 12, 120}, {K_VCURVE, 1, 8}, {K_VSENS, 0, 31}, {K_LFOWAVE, 0, 3}, {K_LFODEPTH, 0, 99},
        {K_LFORATE, 0, 99}, {K_LFODELAY, 0, 99}, {K_LFOMULTI, 0, 1}, {K_OCTAVE, -2, 2}, {K_DDEPTH, 0, 99},
        {K_AMPSENS, 0, 7}, {K_TOTAL, 0, 99}, {K_VREN, 0, 1}, {K_NAME, 32, 126}, {K_PMODE, 0, 1}, {K_PTIME, 0, 99},
        {K_SOLO, 0, 1}, {K_BRANGE, 0, 48}, {K_BREL, 0, 1}, {K_SENS, -99, 99}, {K_EN, 0, 1}, {K_LEV2, 0, 99},
        {K_CNOTE, -71, 71}, {K_CFINE, 0, 63}, {K_SPLIT, 12, 120}, {K_SUSEN, 0, 1}, {K_VMIN, 1, 127},
        {K_VMAX, 1, 127}, {K_VELINV, 0, 1}, {K_XFON, 0, 1}, {K_XF, 12, 120}, {K_DELAY, 0, 99}, {K_VIBINV, 0, 1},
        {K_TREMINV, 0, 1}, {K_OPNAME, 32, 126}, {K_CCOPY, 0, 3}, {K_TUNE, -64, 63}, {K_TRANSP, -12, 12},
        {K_PROT, 0, 1}, {K_SLDIR, 0, 1}, {K_SLMED, 0, 1}, {K_SLDATA, 0, 2}, {K_EXEC, 0, 0}, {K_RXCH, 1, 16},
        {K_TXCH, 1, 16}, {K_PROG, 0, 2}, {K_EXCL, 0, 1}, {K_CONT, 11, 31}, {K_VOLIN, 0, 1}, {K_TBEND, 0, 1},
        {K_TRANGE, 0, 48}, {K_TREL, 0, 1}, {K_FORMAT, 0, 0}, {K_PRESET, 0, 63}, {K_KVEL, 1, 127}, {K_KOCT, -2, 3},
    };
    uint32_t i;
    *lo = 0; *hi = 0;
    if (p.kind == K_LEVEL) { *lo = p.a & 0x80u ? -63 : 0; *hi = p.a & 0x80u ? 63 : 99; return; }
    if (p.kind == K_KFLVL) { *lo = 0; *hi = (p.a >> 4) == 1u ? 63 : 99; return; }
    if (p.kind == K_OCT) { *hi = 10; return; }
    for (i = 0; i < sizeof R / sizeof R[0]; i++)
        if (R[i].kind == p.kind) { *lo = R[i].lo; *hi = R[i].hi; return; }
}

static void set_bits(uint8_t *b, uint32_t mask, uint32_t v) { *b = (uint8_t)((*b & ~mask) | (v & mask)); }

static void prm_set(prm_t p, int32_t x)
{
    uint8_t *v = V(), *fx = FX(), *o = cur_op();
    uint32_t m = ui.mod, u = (uint32_t)x;
    switch (p.kind) {
    case K_LINE: set_bits(&v[1u + m / 2u], 0xC0u, (u == 0u ? 0u : u == 1u ? 2u : 1u) << 6); break;
    case K_EXT: set_bits(&v[0], 1u << (m / 2u), u << (m / 2u)); break;
    case K_WAVE: if (m & 1u) set_bits(&v[1u + m / 2u], 0x38u, u << 3); else set_bits(&v[1u + m / 2u], 7u, u); break;
    case K_POL: set_bits(&v[6u + 2u * m], 0x80u, u << 7); break;
    case K_OCT: case K_NOTE: {
        uint32_t d = v[6u + 2u * m] & 0x7Fu, o2 = d / 12u, n = d % 12u;
        if (p.kind == K_OCT) o2 = u; else n = u;
        d = o2 * 12u + n;
        set_bits(&v[6u + 2u * m], 0x7Fu, d > 127u ? 127u : d);
        break;
    }
    case K_FINE: set_bits(&v[5u + 2u * m], 0xFCu, u << 2); break;
    case K_HARM: {
        uint32_t d = VZ_HARM[(u ? u : 1u) - 1u];
        v[6u + 2u * m] = (uint8_t)(0x80u | (d / 64u));
        set_bits(&v[5u + 2u * m], 0xFCu, (d % 64u) << 2);
        break;
    }
    case K_FIX: set_bits(&v[5u + 2u * m], 2u, u << 1); break;
    case K_RANGE: set_bits(&v[5u + 2u * m], 1u, u); break;
    case K_RATE: set_bits(&v[21u + 18u * (p.a & 7u) + env_m(p.a)], 0x7Fu, rate_in(u)); break;
    case K_LEVEL:
        if (p.a & 0x80u) set_bits(&v[30u + 18u * (p.a & 7u) + 8u], 0x7Fu, (uint32_t)(x + 64));
        else set_bits(&v[30u + 18u * (p.a & 7u) + m], 0x7Fu, u ? u + 28u : 0u);
        break;
    case K_PDEPTH: set_bits(&v[183], 0x3Fu, 63u - u); break;
    case K_PRANGE: set_bits(&v[183], 0x80u, u << 7); break;
    case K_KFKEY: {                             /* (the points stay in order) */
        uint32_t pt = p.a & 15u;
        uint8_t *b = kf_byte(p.a, 0);
        if (pt > 0u && u < (uint32_t)(b[-2] & 0x7Fu)) u = b[-2] & 0x7Fu;
        if (pt < 5u && u > (uint32_t)(b[2] & 0x7Fu)) u = b[2] & 0x7Fu;
        *b = (uint8_t)u;
        break;
    }
    case K_KFLVL:
        if ((p.a >> 4) == 0u) *kf_byte(p.a, 1) = (uint8_t)(u ? 99u - u : 0x7Fu);
        else if ((p.a >> 4) == 1u) *kf_byte(p.a, 1) = (uint8_t)(63u - u);
        else *kf_byte(p.a, 1) = (uint8_t)rate_in(u);
        break;
    case K_VCURVE: set_bits(vc_byte(p.a), 0xE0u, (u - 1u) << 5); break;
    case K_VSENS: set_bits(vc_byte(p.a), 0x1Fu, u); break;
    case K_LFOWAVE: set_bits(lfo_byte(p.a, 0), 3u, u); break;
    case K_LFODEPTH: *lfo_byte(p.a, 1) = (uint8_t)rate_in(u); break;
    case K_LFORATE: *lfo_byte(p.a, 2) = (uint8_t)rate_in(u); break;
    case K_LFODELAY: *lfo_byte(p.a, 3) = (uint8_t)rate_in(u); break;
    case K_LFOMULTI: set_bits(lfo_byte(p.a, 0), 8u, u << 3); break;
    case K_OCTAVE: set_bits(&v[314], 0xE0u, (x >= 0 ? 0x80u : 0u) | (uint32_t)(x < 0 ? -x : x) << 5); break;
    case K_DDEPTH: set_bits(&v[175u + m], 0x7Fu, u ? 99u - u : 0x7Fu); break;
    case K_AMPSENS: set_bits(&v[165u + m], 7u, u); break;
    case K_TOTAL: v[174] = (uint8_t)(99u - u); break;
    case K_VREN: set_bits(&v[21u + 18u * (p.a & 7u) + (p.a & 0x10u ? 8u : m)], 0x80u, u << 7); break;
    case K_NAME: v[322u + p.a] = (uint8_t)u; break;
    case K_PMODE: set_bits(&fx[2], 0x80u, u << 7); break;
    case K_PTIME: set_bits(&fx[2], 0x7Fu, u); break;
    case K_SOLO: set_bits(&fx[1], 8u, u << 3); break;
    case K_BRANGE: set_bits(&fx[3], 0x3Fu, u); break;
    case K_BREL: set_bits(&fx[3], 0x80u, u << 7); break;
    case K_SENS: fx[4u + 2u * p.a] = (uint8_t)((x >= 0 ? 0x80u : 0u) | (uint32_t)(x < 0 ? -x : x)); break;
    case K_EN: set_bits(&fx[5u + 2u * (p.a & 3u)], 1u << (7u - (p.a >> 4)), u << (7u - (p.a >> 4))); break;
    case K_LEV2: fx[12] = (uint8_t)u; break;
    case K_CNOTE: fx[14] = (uint8_t)((x >= 0 ? 0x80u : 0u) | (uint32_t)(x < 0 ? -x : x)); break;
    case K_CFINE: set_bits(&fx[13], 0xFCu, u << 2); break;
    case K_SPLIT: {
        uint32_t i = p.a;
        if (i >= 1u) {                          /* LOWER < MIDDLE < UPPER */
            if (i > 1u && u <= o[15u + i]) u = o[15u + i] + 1u;
            if (i < 3u && u >= o[17u + i]) u = o[17u + i] - 1u;
        }
        o[16u + i] = (uint8_t)u;
        break;
    }
    case K_SUSEN: set_bits(&fx[1], 0x10u, u << 4); break;
    case K_VMIN: fx[15] = (uint8_t)(u > fx[16] ? fx[16] : u); break;
    case K_VMAX: fx[16] = (uint8_t)(u < fx[15] ? fx[15] : u); break;
    case K_VELINV: set_bits(&fx[1], 0x20u, u << 5); break;
    case K_XFON: set_bits(&o[15], 2u, u << 1); break;
    case K_XF: o[20u + p.a] = (uint8_t)u; break;
    case K_DELAY: fx[17] = (uint8_t)u; break;
    case K_VIBINV: set_bits(&fx[1], 0x40u, u << 6); break;
    case K_TREMINV: set_bits(&fx[1], 0x80u, u << 7); break;
    case K_OPNAME: o[1u + p.a] = (uint8_t)u; break;
    case K_CCOPY: ui.combicopy = (uint8_t)u; break;
    case K_TUNE: sys.tune = (int8_t)x; vz_master_q12 = x * 65; break;
    case K_TRANSP: sys.transpose = (int8_t)x; all_sound_off(); break;
    case K_PROT: if (p.a) sys.prot_card = (uint8_t)u; else sys.prot_int = (uint8_t)u; break;
    case K_SLDIR: ui.sl_dir = (uint8_t)u; break;
    case K_SLMED: ui.sl_med = (uint8_t)u; break;
    case K_SLDATA: ui.sl_data = (uint8_t)u; break;
    case K_RXCH: sys.rx_ch = (uint8_t)(u - 1u); perf_setup(); break;
    case K_TXCH: sys.tx_ch = (uint8_t)(u - 1u); break;
    case K_PROG: sys.prog = (uint8_t)u; break;
    case K_EXCL: sys.excl = (uint8_t)u; break;
    case K_CONT: sys.cont_no = (uint8_t)(u < 12u ? 0u : u); break;
    case K_VOLIN: sys.vol_in = (uint8_t)u; break;
    case K_TBEND: sys.total_bend = (uint8_t)u; break;
    case K_TRANGE: sys.bend_range = (uint8_t)u; break;
    case K_TREL: sys.bend_rel = (uint8_t)u; break;
    case K_PRESET: ui.preset = (uint8_t)u; break;
    case K_KVEL: sys.vel = (uint8_t)u; break;
    case K_KOCT: sys.oct = (int8_t)x; break;
    default: return;
    }
    if (ui.menu == 1u) { edited[ui.part] = 1; if (!compare) patch_decode(ui.part); }
    else if (ui.menu == 2u && (p.kind == K_SPLIT || p.kind == K_XF || p.kind == K_XFON)) all_sound_off();
    if (ui.menu != 1u) { dirty_sys = 1; t_dirty = fm1_ms; }
}

static const char *const ONOFF[2] = {"OFF", "ON"};
static const char *const ENADIS[2] = {"DIS", "ENA"};
static const char *const WAVE_NAME[8] = {"SINE", "SAW1", "SAW2", "SAW3", "SAW4", "SAW5", "NOISE1", "NOISE2"};
static const char *const LFO_NAME[4] = {"TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE"};
static const char *const EN_NAME[8] = {"ENV BIAS", "TREM RATE", "TREM DEPTH", "PORTA TIME", "PITCH -", "PITCH +",
                                      "VIB RATE", "VIB DEPTH"};

static void prm_label(prm_t p, char *s)
{
    static const char *const KFW[3] = {"", "", ""};
    char *q = s;
    (void)KFW;
    *s = 0;
    switch (p.kind) {
    case K_LINE: q = put(s, "INT LINE "); *q++ = (char)('A' + ui.mod / 2u); *q = 0; break;
    case K_EXT: put(s, "EXT PHASE"); break;
    case K_WAVE: put(s, "FORM"); break;
    case K_POL: put(s, "POLARITY"); break;
    case K_OCT: put(s, "OCTAVE"); break;
    case K_NOTE: put(s, "NOTE"); break;
    case K_FINE: put(s, "FINE"); break;
    case K_HARM: put(s, "HARMONIC"); break;
    case K_FIX: put(s, "PITCH FIX"); break;
    case K_RANGE: put(s, "RANGE"); break;
    case K_RATE: case K_LEVEL: {
        const uint8_t *v = V();
        uint32_t st = p.a & 7u, m = env_m(p.a), end = (v[m == 8u ? 173u : 165u + m] >> 4) & 7u, ss = 0;
        uint32_t k2;
        for (k2 = 0; k2 < 8u; k2++) if (v[30u + 18u * k2 + m] & 0x80u) { ss = k2 + 1u; break; }
        q = put(s, "STEP "); *q++ = (char)('1' + st); *q = 0;
        q = put(q, p.kind == K_RATE ? " RATE" : " LEVEL");
        if (p.kind == K_LEVEL && ss == st + 1u) q = put(q, " SS");
        if (p.kind == K_LEVEL && end == st) q = put(q, " ED");
        if (st > end) put(q, " -");
        break;
    }
    case K_PDEPTH: put(s, "DEPTH"); break;
    case K_PRANGE: put(s, "RANGE"); break;
    case K_KFKEY: q = put(s, "POINT "); *q++ = (char)('1' + (p.a & 15u)); put(q, " KEY"); break;
    case K_KFLVL: q = put(s, "POINT "); *q++ = (char)('1' + (p.a & 15u)); put(q, (p.a >> 4) == 2u ? " RATE" : " LEVEL"); break;
    case K_VCURVE: put(s, "CURVE"); break;
    case K_VSENS: put(s, "SENSITIVITY"); break;
    case K_LFOWAVE: put(s, "WAVE"); break;
    case K_LFODEPTH: put(s, "DEPTH"); break;
    case K_LFORATE: put(s, "RATE"); break;
    case K_LFODELAY: put(s, "DELAY"); break;
    case K_LFOMULTI: put(s, "MULTI"); break;
    case K_OCTAVE: put(s, "OCTAVE"); break;
    case K_DDEPTH: put(s, "DEPTH"); break;
    case K_AMPSENS: put(s, "SENSITIVITY"); break;
    case K_TOTAL: put(s, "TOTAL LEV"); break;
    case K_VREN: q = put(s, p.a & 0x10u ? "PITCH ENV S" : "AMP ENV S"); *q++ = (char)('1' + (p.a & 7u)); *q = 0; break;
    case K_NAME: case K_OPNAME: q = put(s, "CHAR "); put_u(q, p.a + 1u, 2); break;
    case K_PMODE: put(s, "MODE"); break;
    case K_PTIME: put(s, "TIME"); break;
    case K_SOLO: put(s, "SOLO"); break;
    case K_BRANGE: put(s, "RANGE"); break;
    case K_BREL: put(s, "RELEASE"); break;
    case K_SENS: put(s, "SENSITIVITY"); break;
    case K_EN: put(s, EN_NAME[p.a >> 4]); break;
    case K_LEV2: put(s, "LEVEL"); break;
    case K_CNOTE: put(s, "NOTE"); break;
    case K_CFINE: put(s, "FINE"); break;
    case K_SPLIT: put(s, p.a == 0u ? "SP POINT" : p.a == 1u ? "LOWER SP" : p.a == 2u ? "MIDDLE SP" : "UPPER SP"); break;
    case K_SUSEN: put(s, "SUSTAIN"); break;
    case K_VMIN: put(s, "MIN"); break;
    case K_VMAX: put(s, "MAX"); break;
    case K_VELINV: case K_VIBINV: case K_TREMINV: put(s, "INVERSE"); break;
    case K_XFON: put(s, "CROSSFADE"); break;
    case K_XF: {
        static const char *const XF[8] = {"POS MIN", "POS MAX", "LOWER MIN", "LOWER MAX", "MIDDLE MIN", "MIDDLE MAX",
                                          "UPPER MIN", "UPPER MAX"};
        put(s, XF[p.a & 7u]);
        break;
    }
    case K_DELAY: put(s, "DELAY TIME"); break;
    case K_CCOPY: put(s, "COPY TO"); break;
    case K_TUNE: put(s, "MASTER TUNE"); break;
    case K_TRANSP: put(s, "KEY TRANSPOSE"); break;
    case K_PROT: put(s, p.a ? "CARD" : "INTERNAL"); break;
    case K_SLDIR: put(s, "SAVE/LOAD"); break;
    case K_SLMED: put(s, "CARD/MIDI"); break;
    case K_SLDATA: put(s, "DATA"); break;
    case K_EXEC: case K_FORMAT: put(s, "EXECUTE"); break;
    case K_RXCH: put(s, "RECEIVE CH"); break;
    case K_TXCH: put(s, "SEND CH"); break;
    case K_PROG: put(s, "PROG NO."); break;
    case K_EXCL: put(s, "EXCLUSIVE"); break;
    case K_CONT: put(s, "CONT NO."); break;
    case K_VOLIN: put(s, "VOLUME"); break;
    case K_TBEND: put(s, "TOTAL BEND"); break;
    case K_TRANGE: put(s, "BEND RANGE"); break;
    case K_TREL: put(s, "RELEASE"); break;
    case K_PRESET: put(s, "PRESET"); break;
    case K_KVEL: put(s, "KEY VELOCITY"); break;
    case K_KOCT: put(s, "KEY OCTAVE"); break;
    default: break;
    }
}

static void prm_text(prm_t p, int32_t x, char *s)   /* the value x of p as the LCD shows it (prm_value: its own) */
{
    char *q = s;
    *s = 0;
    switch (p.kind) {
    case K_LINE: { static const char *const L[3] = {"MIX", "RING", "PHASE"}; put(s, L[x % 3]); break; }
    case K_EXT: case K_FIX: case K_LFOMULTI: case K_SOLO: case K_XFON: case K_TBEND: case K_PROT:
    case K_VELINV: case K_VIBINV: case K_TREMINV: put(s, ONOFF[x & 1]); break;
    case K_BREL: case K_SUSEN: case K_EXCL: case K_VOLIN: case K_TREL: put(s, ENADIS[x & 1]); break;
    case K_EN: put(s, x ? "ON" : "--"); break;
    case K_VREN: put(s, x ? "E" : "-"); break;
    case K_WAVE: put(s, WAVE_NAME[x & 7]); break;
    case K_POL: put(s, x ? "+" : "-"); break;
    case K_RANGE: put(s, x ? "X1/16" : "X1"); break;
    case K_PRANGE: put(s, x ? "WIDE" : "NARROW"); break;
    case K_HARM: if (!x) put(s, "--"); else { put_u(s, (uint32_t)x, 2); } break;
    case K_LEVEL: if (p.a & 0x80u) put_s(s, x, 2); else put_u(s, (uint32_t)x, 2); break;
    case K_OCTAVE: case K_SENS: case K_CNOTE: case K_TUNE: case K_TRANSP: case K_KOCT: put_s(s, x, 2); break;
    case K_KFKEY: case K_SPLIT: case K_XF: put_note(s, (uint32_t)x); break;
    case K_LFOWAVE: put(s, LFO_NAME[x & 3]); break;
    case K_NAME: case K_OPNAME: q[0] = '\''; q[1] = (char)x; q[2] = '\''; q[3] = 0; break;
    case K_PMODE: put(s, x ? "RATE" : "TIME"); break;
    case K_CCOPY: q = put(s, "PATCH "); *q++ = (char)('1' + x); *q = 0; break;
    case K_SLDIR: put(s, x ? "LOAD" : "SAVE"); break;
    case K_SLMED: put(s, x ? "MIDI" : "CARD"); break;
    case K_SLDATA: { static const char *const D[3] = {"VOICE", "OP MEM", "VC+OP"}; put(s, D[x % 3]); break; }
    case K_EXEC: case K_FORMAT: put(s, "YES?"); break;
    case K_PROG: { static const char *const D[3] = {"0-127", "0-63", "DIS"}; put(s, D[x % 3]); break; }
    case K_CONT: if (!x) put(s, "OFF"); else put_u(s, (uint32_t)x, 2); break;
    case K_RXCH: case K_TXCH: put_u(s, (uint32_t)x, 2); break;
    case K_PRESET: q = put(s, "A-1 "); q[-4] = (char)('A' + (x >> 3)); q[-2] = (char)('1' + (x & 7)); name12(q, VZ_BANK_PRESET_VOICE[x & 63] + 322); break;
    case K_VCURVE: put_u(s, (uint32_t)x, 1); break;
    default: put_u(s, (uint32_t)(x < 0 ? 0 : x), 2); break;
    }
}

static void prm_value(prm_t p, char *s) { prm_text(p, prm_get(p), s); }

static void ui_draw_now(void);

/* ---- actions (YES on a parameter) */
static void exec_saveload(void)
{
    if (ui.sl_med) {                            /* MIDI */
        if (!sys.excl) { ui_message("MIDI DISABLE", 1500); return; }
        if (!ui.sl_dir) { ui_message("SAVING...", 500); ui_draw_now(); sx_dump_bank(&bank_int, ui.sl_data); ui_message("SAVE OK!", 1500); }
        else ui_message(sys.prot_int ? "PROTECT ON" : "WAITING (MIDI)", 3000);   /* (a bank that comes is taken) */
        return;
    }
    if (!ui.sl_dir) {                           /* SAVE: INTERNAL -> CARD */
        if (sys.prot_card) { ui_message("PROTECT ON", 1500); return; }
        if (ui.sl_data != 1u) memcpy(bank_card.v, bank_int.v, sizeof bank_int.v);
        if (ui.sl_data != 0u) memcpy(bank_card.op, bank_int.op, sizeof bank_int.op);
        dirty_card = 1;
    } else {                                    /* LOAD: CARD -> INTERNAL */
        if (sys.prot_int) { ui_message("PROTECT ON", 1500); return; }
        if (ui.sl_data != 1u) memcpy(bank_int.v, bank_card.v, sizeof bank_int.v);
        if (ui.sl_data != 0u) memcpy(bank_int.op, bank_card.op, sizeof bank_int.op);
        dirty_int = 1;
    }
    t_dirty = fm1_ms;
    ui_message(ui.sl_dir ? "LOAD OK!" : "SAVE OK!", 1500);
}

static void prm_yes(prm_t p)
{
    switch (p.kind) {
    case K_EXEC: exec_saveload(); break;
    case K_FORMAT:
        if (sys.prot_card) { ui_message("PROTECT ON", 1500); break; }
        memcpy(bank_card.v, VZ_BANK_PRESET_VOICE, sizeof bank_card.v);   /* a formatted card holds the presets */
        memcpy(bank_card.op, VZ_BANK_PRESET_OP, sizeof bank_card.op);
        dirty_card = 1; t_dirty = fm1_ms;
        ui_message("FORMAT OK!", 1500);
        break;
    case K_PRESET:                              /* PRESET CALL: the preset into the COMPARE/RECALL area */
        all_sound_off();
        work_take(0, BANK_PRESET, ui.preset);
        compare = 0;
        patch_decode(0);
        ui_message("PRESET CALLED", 1000);
        break;
    case K_CCOPY:
        if (ui.combicopy != ui.part) {
            memcpy(cur_op() + 28u + VZ_SD_LEN * ui.combicopy + 1u, FX() + 1, VZ_SD_LEN - 1u);   /* (not the voice) */
            dirty_sys = 1; t_dirty = fm1_ms;
            ui_message("COPY OK!", 1000);
        }
        break;
    default:
        break;
    }
}

/* ---- MENU 1 COPY / INITIALIZE: which bytes a function owns (module m; 9 = the voice-wide ones) */
static void fn_bytes(uint32_t fn, uint32_t m, void (*each)(uint32_t at, uint32_t mask, uint32_t arg), uint32_t arg)
{
    uint32_t s, i;
    switch (fn) {
    case 0: for (i = 1; i < 5u; i++) each(i, 0xC0u, arg); each(0, 7u, arg); break;
    case 1: each(1u + m / 2u, m & 1u ? 0x38u : 7u, arg); break;
    case 2: each(5u + 2u * m, 0xFFu, arg); each(6u + 2u * m, 0xFFu, arg); break;
    case 3: for (s = 0; s < 8u; s++) { each(21u + 18u * s + 8u, 0xFFu, arg); each(30u + 18u * s + 8u, 0xFFu, arg); } each(173, 0xF0u, arg); break;
    case 4: each(183, 0xFFu, arg); break;
    case 5: for (i = 280; i < 292u; i++) each(i, 0xFFu, arg); break;
    case 6: each(312, 0xFFu, arg); break;
    case 7: each(314, 0x0Fu, arg); for (i = 315; i < 318u; i++) each(i, 0xFFu, arg); break;
    case 8: each(314, 0xE0u, arg); break;
    case 9: for (s = 0; s < 8u; s++) { each(21u + 18u * s + m, 0xFFu, arg); each(30u + 18u * s + m, 0xFFu, arg); }
        each(165u + m, 0xF0u, arg); break;
    case 10: each(175u + m, 0x7Fu, arg); break;
    case 11: for (i = 0; i < 12u; i++) each(184u + 12u * m + i, 0xFFu, arg); break;
    case 12: each(304u + m, 0xFFu, arg); break;
    case 13: for (i = 318; i < 322u; i++) each(i, 0xFFu, arg); break;
    case 14: each(165u + m, 0x07u, arg); break;
    case 15: each(174, 0xFFu, arg); break;
    case 16: for (i = 292; i < 304u; i++) each(i, 0xFFu, arg); break;
    case 17: each(313, 0xFFu, arg); for (s = 0; s < 8u; s++) each(21u + 18u * s + 8u, 0x80u, arg); break;
    case 18: for (i = 322; i < 334u; i++) each(i, 0xFFu, arg); break;
    }
}
static void each_init(uint32_t at, uint32_t mask, uint32_t arg)
{
    (void)arg;
    set_bits(&work[ui.part][at], mask, VZ_BANK_INIT_VOICE[0][at]);
}
/* COPY: module 'from' -> 'to' for a per-module function. Every per-module field sits a fixed stride apart
 * (1 byte, 2 for the detune pair, 12 for a DCA key follow curve), so a byte list for 'from' moves to 'to'. */
static uint32_t cp_at[40], cp_mask[40], cp_n;
static void each_list(uint32_t at, uint32_t mask, uint32_t arg) { (void)arg; if (cp_n < 40u) { cp_at[cp_n] = at; cp_mask[cp_n++] = mask; } }

static void m1_copy(uint32_t fn, uint32_t from, uint32_t to)
{
    uint8_t *v = work[ui.part];
    uint32_t i;
    if (fn == 0u || (fn >= 3u && fn <= 8u) || fn == 13u || fn >= 15u) return;   /* not per module */
    if (fn == 1u) {                             /* the wave: another nibble field */
        uint32_t w = from & 1u ? (v[1u + from / 2u] >> 3) & 7u : v[1u + from / 2u] & 7u;
        if (to & 1u) set_bits(&v[1u + to / 2u], 0x38u, w << 3); else set_bits(&v[1u + to / 2u], 7u, w);
        return;
    }
    cp_n = 0;
    fn_bytes(fn, from, each_list, 0);
    for (i = 0; i < cp_n; i++) {
        uint32_t at = cp_at[i], d = at >= 5u && at <= 20u ? 2u : at >= 184u && at <= 279u ? 12u : 1u;
        set_bits(&v[at + to * d - from * d], cp_mask[i], v[at]);
    }
}

/* ---- drawing */
static void lcd_row(int32_t y, const char *l, const char *v, int inv)
{
    uint16_t fg = inv ? C_LCD : C_DOT, bg = inv ? C_DOT : C_LCD;
    if (inv) cv_rect(4, y - 1, 232, 18, bg);
    cv_text(10, y, &FONT_S, l, fg);
    cv_text(230 - text_w(&FONT_S, v), y, &FONT_S, v, fg);
}

static void draw_lcd_frame(void) { cv_begin(240, LCD_H, C_LCD); }

static void draw_env_graph(int dco)             /* MENU 1-03 / 1-09 with DISPLAY: the 8 steps as a curve */
{
    const uint8_t *v = V();
    uint32_t m = dco ? 8u : ui.mod, end = (v[dco ? 173u : 165u + m] >> 4) & 7u, s, ss = 99u;
    int32_t x = 12, y0 = 150, h = 118, lvl = dco ? 0 : 0, px, py;
    for (s = 0; s < 8u; s++) if (v[30u + 18u * s + m] & 0x80u) { ss = s; break; }
    cv_line(8, y0, 232, y0, C_LDIM);
    if (dco) cv_line(8, y0 - h / 2, 232, y0 - h / 2, C_LDIM);
    px = x; py = dco ? y0 - h / 2 : y0;
    for (s = 0; s <= end; s++) {
        int32_t r = v[21u + 18u * s + m] & 0x7F, l = v[30u + 18u * s + m] & 0x7F, w = 4 + (127 - r) * 22 / 127, ny;
        ny = dco ? y0 - h / 2 - (l - 64) * h / 128 : y0 - (l > 28 ? (l - 28) * h / 99 : 0);
        cv_line(px, py, px + w, ny, C_DOT);
        cv_line(px, py + 1, px + w, ny + 1, C_DOT);
        px += w; py = ny;
        if (s == ss) { cv_rect(px, py - 6, 2, 12, C_DOT); px += 24; cv_line(px - 24, py, px, py, C_DOT); }
        if (s == (ui.cur >> 1)) cv_rect(px - 2, py - 2, 5, 5, C_DOT);
    }
    (void)lvl;
}

static void draw_kf_graph(uint32_t which)       /* key follow curves: keys C-1..G9 across, the level up */
{
    int32_t i, y0 = 150, h = 118, max = which == 1u ? 63 : 99, px = 0, py = 0;
    cv_line(8, y0, 232, y0, C_LDIM);
    for (i = 0; i < 6; i++) {
        int32_t key = prm_get((prm_t){K_KFKEY, (uint8_t)(which << 4 | (uint32_t)i)});
        int32_t l = prm_get((prm_t){K_KFLVL, (uint8_t)(which << 4 | (uint32_t)i)});
        int32_t x = 8 + key * 224 / 127, y = y0 - l * h / max;
        if (i) { cv_line(px, py, x, y, C_DOT); cv_line(px, py + 1, x, y + 1, C_DOT); }
        else cv_line(8, y, x, y, C_DOT);
        cv_rect(x - 2, y - 2, 5, 5, (uint32_t)i == ui.cur / 2u ? C_DOT : C_LDIM);
        px = x; py = y;
    }
    cv_line(px, py, 232, py, C_DOT);
}

static void draw_vel_graph(uint32_t which)      /* the selected velocity curve */
{
    uint32_t c = (uint32_t)prm_get((prm_t){K_VCURVE, (uint8_t)which}) - 1u, v;
    int32_t y0 = 150, h = 118, px = 8, py = y0;
    cv_line(8, y0, 232, y0, C_LDIM);
    for (v = 0; v < 128u; v += 4u) {
        int32_t x = 8 + (int32_t)v * 224 / 127, y = y0 - (int32_t)VZ_VELCURVE[c * 128u + v] * h / 255;
        cv_line(px, py, x, y, C_DOT);
        px = x; py = y;
    }
}

static void draw_lines_graph(void)              /* MENU 1-00 with DISPLAY (or LINE): the 4 lines and their links */
{
    const uint8_t *v = V();
    uint32_t l;
    for (l = 0; l < 4u; l++) {
        int32_t y = 24 + (int32_t)l * 34;
        uint32_t mode = v[1u + l] >> 6, a = 2u * l, b = a + 1u;
        char s[16], *q;
        static const char *const MN[3] = {"MIX", "PHASE", "RING"};
        const vz_patch_t *p = &patch[ui.part];
        q = s; *q++ = 'M'; *q++ = (char)('1' + a); *q = 0;
        cv_rect(10, y, 40, 20, p->m[a].on ? C_DOT : C_LDIM);
        cv_text(16, y + 2, &FONT_S, s, C_LCD);
        q = s; *q++ = 'M'; *q++ = (char)('1' + b); *q = 0;
        cv_rect(90, y, 40, 20, p->m[b].on ? C_DOT : C_LDIM);
        cv_text(96, y + 2, &FONT_S, s, C_LCD);
        cv_line(50, y + 10, 90, y + 10, mode == 1u ? C_DOT : C_LDIM);
        cv_text(52, y - 12, &FONT_S, MN[mode > 2u ? 0 : mode], C_DOT);
        q = s; *q++ = (char)('A' + l); *q = 0;
        cv_line(130, y + 10, 160, y + 10, C_DOT);
        if (l < 3u && (v[0] >> l & 1u)) {       /* EXT PHASE: to the next line's second module */
            cv_line(160, y + 10, 160, y + 44, C_DOT);
            cv_line(160, y + 44, 130, y + 44, C_DOT);
            cv_text(168, y + 2, &FONT_S, "(EXT)", C_DOT);
        } else {
            cv_line(160, y + 10, 200, y + 10, C_DOT);
            cv_text(206, y + 2, &FONT_S, s, C_DOT);
        }
    }
}

static void draw_header(void)
{
    char s[40], *q;
    lcd_fill(0, 0, 240, LCD_Y - 2u, C_BLACK);
    if (ui.page == PG_MENU) {
        q = put(s, "MENU "); *q++ = (char)('0' + ui.menu); *q++ = '-'; q = put_u(q, ui.fn[ui.menu], 2);
        if (ui.menu == 1u && (M1_PER_MODULE >> ui.fn[1] & 1u || ui.fn[1] == 17u)) { q = put(q, "  M"); *q++ = (char)('1' + ui.mod); *q = 0; }
        if (ui.menu == 1u && sys.mode == MODE_COMBI) { q = put(q, "  P"); *q++ = (char)('1' + ui.part); *q = 0; }
        if (ui.menu == 2u && sys.mode != MODE_NORMAL && ui.fn[2] && ui.fn[2] != 9u && ui.fn[2] != 13u) {
            q = put(q, sys.mode == MODE_MULTI ? "  AREA " : "  P"); put_u(q, ui.part + 1u, 1);
        }
    } else
        put(s, ui.page == PG_SEQ ? "SEQUENCER" : MODE_NAME[sys.mode]);
    draw_text_box(4, 6, 232, &FONT_S, s, C_HEAD, 0);
    if (compare) draw_text_box(170, 6, 66, &FONT_S, "C/R", C_HEAD, 2);
    else if (edited[ui.part]) draw_text_box(170, 6, 66, &FONT_S, "EDIT", C_GREY, 2);
}

static void draw_footer(void)
{
    uint32_t m;
    const vz_patch_t *p = &patch[ui.part];
    cv_begin(240, 40, C_BLACK);
    for (m = 0; m < 8u; m++) {                  /* the module row: on / off, the one selected */
        int32_t x = 6 + (int32_t)m * 29;
        char s[3] = {'M', (char)('1' + m), 0};
        uint16_t c = p->m[m].on ? C_HEAD : C_GREY;
        if (ui.page == PG_MENU && ui.menu == 1u && m == ui.mod) cv_rect(x - 2, 0, 27, 18, c), c = C_BLACK;
        cv_text(x + 2, 1, &FONT_S, s, c);
    }
    if (ui.page == PG_SEQ) cv_text(4, 22, &FONT_S, "K1 BPM K2 LEN K3 STEP K4 GATE", C_GREY);
    else if (ui.page == PG_MENU) cv_text(4, 22, &FONT_S, ui.menu == 1u ? "SEL CUR K1-K4 VAL PRESET MOD" : "SEL CUR K1-K4 VAL PRESET PT", C_GREY);
    else if (sys.mode == MODE_COMBI) cv_text(4, 22, &FONT_S, "ALG ASSIGN SEL PATCH PRESET VC", C_GREY);
    else if (sys.mode == MODE_MULTI) cv_text(4, 22, &FONT_S, "SEL AREA K1VC K2CH K3PLY K4LV", C_GREY);
    else cv_text(4, 22, &FONT_S, "PRESET VC  ARP INT  SEQ CARD", C_GREY);
    cv_blit(0, LCD_Y + LCD_H + 2u);
}

static void draw_voice_line(int32_t y, uint32_t k, int sel, const char *tag)
{
    char s[40], *q = s, nm[13];
    q = put(q, tag);
    q = put_voice(q, work_bank[k], work_num[k]);
    *q++ = ' ';
    name12(nm, work[k] + 322);
    put(q, nm);
    lcd_row(y, s, "", sel);
}

static void draw_play(void)
{
    char s[40], nm[13], *q;
    uint32_t k;
    draw_lcd_frame();
    if (sys.mode == MODE_NORMAL) {
        put_voice(s, work_bank[0], work_num[0]);
        cv_text(10, 8, &FONT_S, s, C_DOT);
        name12(nm, work[0] + 322);
        cv_text(10, 40, &FONT_L, nm, C_DOT);
        q = put(s, "OCT "); put_s(q, sys.oct, 1);
        cv_text(10, 92, &FONT_S, s, C_DOT);
        q = put(s, "CH "); put_u(q, sys.rx_ch + 1u, 2);
        cv_text(120, 92, &FONT_S, s, C_DOT);
        {
            const vz_patch_t *p = &patch[0];
            static const char *const MN[3] = {"MIX", "PHS", "RNG"};
            for (k = 0; k < 4u; k++) {          /* the lines, small */
                q = s; *q++ = (char)('A' + k); *q++ = ':'; q = put(q, MN[p->line[k] > 2u ? 0 : p->line[k]]);
                if (k < 3u && p->ext[k]) *q++ = '>';
                *q = 0;
                cv_text(10 + (int32_t)k * 56, 124, &FONT_S, s, C_DOT);
            }
        }
    } else if (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM) {
        const uint8_t *o = cur_op();
        char nn[12];                            /* the notes it plays at once: a layered KEY ASSIGN shares the 16 */
        put(put_u(nn, mode_notes(), 1), " NOTES");
        q = put(s, "KEY ASSIGN ");
        put(q, KA[o[0] <= 8u ? o[0] : 0].name);
        if (sys.mode == MODE_OPMEM) { q = put_voice(s, sys.sel_op_bank, sys.sel_op); *q++ = ' '; name12(q, o + 1); }
        lcd_row(6, s, sys.mode == MODE_OPMEM ? "" : nn, 0);
        if (sys.mode == MODE_OPMEM) { q = put(s, "KEY ASSIGN "); put(q, KA[o[0] <= 8u ? o[0] : 0].name); lcd_row(28, s, nn, 0); }
        for (k = 0; k < 4u; k++) {
            char tag[4] = {(char)('1' + k), ':', ' ', 0};
            if (!pc[k].on) { tag[2] = 0; lcd_row(56 + (int32_t)k * 24, tag, "--", 0); continue; }
            draw_voice_line(56 + (int32_t)k * 24, k, k == ui.part, tag);
        }
    } else {
        lcd_row(4, "AREA VOICE     CH POLY LV", "", 0);
        for (k = 0; k < 8u; k++) {
            const vz_area_t *a = &sys.area[k];
            q = s; *q++ = (char)('1' + k); *q++ = ' ';
            q = put_voice(q, a->voice & 0x40u ? BANK_CARD : BANK_INT, a->voice & 63u);
            q = put(q, "  "); q = put_u(q, a->ch + 1u, 2); q = put(q, "  "); q = put_u(q, a->poly, 2);
            q = put(q, "  "); put_u(q, a->level, 2);
            lcd_row(24 + (int32_t)k * 18, s, "", k == ui.part);
        }
    }
    if (fm1_ms < ui_flash_until) { cv_rect(10, LCD_H - 26, 220, 22, C_DOT); cv_text(16, LCD_H - 24, &FONT_S, ui_flash, C_LCD); }
    cv_blit(0, LCD_Y);
}

static void draw_menu(void)
{
    static prm_t p[32];
    uint32_t n = fn_params(p), i, top, f = ui.fn[ui.menu];
    char l[32], v[40];
    const char *title = ui.menu == 1u ? M1_NAME[f] : ui.menu == 2u ? M2_NAME[f] : M3_NAME[f];
    draw_lcd_frame();
    cv_text(10, 4, &FONT_S, title, C_DOT);
    cv_line(4, 22, 236, 22, C_DOT);
    if (!fn_ok(ui.menu, f)) {
        cv_text(10, 60, &FONT_S, "NOT AVAILABLE IN", C_DOT);
        cv_text(10, 80, &FONT_S, MODE_NAME[sys.mode], C_DOT);
    } else if (!n) {
        cv_text(10, 60, &FONT_S, "NOT AVAILABLE WITH", C_DOT);
        cv_text(10, 80, &FONT_S, "THIS KEY ASSIGN", C_DOT);
    } else if (ui.graphic && ui.menu == 1u && (f == 0u || f == 3u || f == 9u || f == 5u || f == 11u || f == 16u ||
                                                f == 6u || f == 12u || f == 17u)) {
        if (f == 0u) draw_lines_graph();
        else if (f == 3u || f == 9u) draw_env_graph(f == 3u);
        else if (f == 5u || f == 11u || f == 16u) draw_kf_graph(f == 5u ? 1u : f == 11u ? 0u : 2u);
        else draw_vel_graph(f == 6u ? 1u : f == 12u ? 0u : 2u);
        if (ui.cur < n) { prm_label(p[ui.cur], l); prm_value(p[ui.cur], v); lcd_row(LCD_H - 18, l, v, 1); }
    } else {
        if (ui.cur >= n) ui.cur = (uint8_t)(n - 1u);
        top = ui.cur < 1u ? 0u : ui.cur - 1u;  /* the cursor and the three on KNOBS 2-4 in view */
        if (n > 7u && top > n - 7u) top = n - 7u;
        for (i = top; i < n && i < top + 7u; i++) {
            prm_label(p[i], l);
            prm_value(p[i], v);
            lcd_row(28 + (int32_t)(i - top) * 20, l, v, i == ui.cur);
            if (i > ui.cur && i < ui.cur + 4u) cv_rect(4, 28 + (int32_t)(i - top) * 20 - 1, 3, 18, C_DOT);   /* on a knob */
        }
        if (ui.menu == 1u && f == 18u) { name12(l, V() + 322); cv_text(130, 4, &FONT_S, l, C_DOT); }
        if (ui.menu == 2u && f == 0u) { name12(l, cur_op() + 1); cv_text(130, 4, &FONT_S, l, C_DOT); }
    }
    if (fm1_ms < ui_flash_until) { cv_rect(10, LCD_H - 26, 220, 22, C_DOT); cv_text(16, LCD_H - 24, &FONT_S, ui_flash, C_LCD); }
    cv_blit(0, LCD_Y);
}

static void draw_dialog(const char *title, const char *a, const char *b, const char *c)
{
    draw_lcd_frame();
    cv_text(10, 8, &FONT_S, title, C_DOT);
    cv_line(4, 28, 236, 28, C_DOT);
    cv_text(10, 44, &FONT_S, a, C_DOT);
    cv_text(10, 72, &FONT_S, b, C_DOT);
    cv_text(10, 100, &FONT_S, c, C_DOT);
    if (fm1_ms < ui_flash_until) { cv_rect(10, LCD_H - 26, 220, 22, C_DOT); cv_text(16, LCD_H - 24, &FONT_S, ui_flash, C_LCD); }
    cv_blit(0, LCD_Y);
}

#if VZ_SEQ
/* ai_comment: the sequencer page. The grid and the notes under it redraw alone as the playhead moves */
#define SEQ_GRID_Y 80
static void draw_seq_grid_at(int32_t y)         /* ai_comment: into the open canvas, from row y */
{
    const seq_pat_t *p = seq_pat();
    uint32_t i, n, view = sq.run ? sq.step : sq.cur;
    char s[48], *q;
    for (i = 0; i < p->len; i++) {
        int32_t x = 8 + (int32_t)(i % 16u) * 14 + (int32_t)(i % 16u / 4u) * 2, cy = y + (int32_t)(i / 16u) * 14;
        uint32_t any = 0, tied = 0, k;
        for (n = 0; n < SEQ_POLY; n++) any |= p->s[i][n].vel;
        for (k = 0; k < i && !tied; k++)
            for (n = 0; n < SEQ_POLY; n++) tied |= p->s[k][n].vel && k + p->s[k][n].len > i;
        cv_rect(x, cy, 12, 12, C_LDIM);
        if (any) cv_rect(x + 1, cy + 1, 10, 10, C_DOT);
        else {
            cv_rect(x + 1, cy + 1, 10, 10, C_LCD);
            if (tied) cv_rect(x, cy + 5, 12, 2, C_DOT);
        }
        if (i == view) cv_rect(x + 3, cy + 3, 6, 6, any ? C_LCD : C_DOT);
    }
    q = put(s, "STEP "); q = put_u(q, view + 1u, 2); *q++ = ':';
    for (n = 0; n < SEQ_POLY; n++) {
        const seq_note_t *x = &p->s[view][n];
        if (!x->vel || q - s > 22) continue;
        *q++ = ' '; q = put_note(q, x->note);
    }
    *q = 0;
    cv_text(8, y + 58, &FONT_S, s, C_DOT);
}

static void draw_seq_grid(void)
{
    sq.redraw = 0;                              /* ai_comment: first: a step during the send asks again */
    cv_begin(240, LCD_H - SEQ_GRID_Y, C_LCD);
    draw_seq_grid_at(0);
    cv_blit(0, LCD_Y + SEQ_GRID_Y);
}

static void draw_seq(void)
{
    const seq_pat_t *p = seq_pat();
    char s[40], *q;
    sq.redraw = 0;
    draw_lcd_frame();
    q = put(s, "PATTERN "); q = put_u(q, seqs.pat + 1u, 1);
    if (sq.next != seqs.pat) { q = put(q, " > "); put_u(q, sq.next + 1u, 1); }
    cv_text(8, 4, &FONT_S, s, C_DOT);
    q = put(s, sq.run ? (sq.rec ? "REC" : "PLAY") : sq.rec ? "STEP REC" : "STOP");
    cv_text(232 - text_w(&FONT_S, s), 4, &FONT_S, s, C_DOT);
    cv_line(4, 22, 236, 22, C_DOT);
    if (clk_ext()) { q = put(s, "EXT "); put_u(q, (clock_bpm10() + 5u) / 10u, 1); }
    else { q = put(s, "BPM "); put_u(q, seqs.tempo, 1); }
    cv_text(8, 26, &FONT_S, s, C_DOT);
    q = put(s, "LENGTH "); put_u(q, p->len, 1);
    cv_text(128, 26, &FONT_S, s, C_DOT);
    q = put(s, "STEP "); put(q, SEQ_DIV_NAME[p->div]);
    cv_text(8, 44, &FONT_S, s, C_DOT);
    q = put(s, "GATE "); q = put_u(q, p->gate, 1); put(q, "%");
    cv_text(128, 44, &FONT_S, s, C_DOT);
    cv_text(8, 62, &FONT_S, seqs.sync_int ? "SYNC INTERNAL" : "SYNC AUTO", C_DOT);
    draw_seq_grid_at(SEQ_GRID_Y);
    if (ui.seq_clear) {
        cv_rect(10, 60, 220, 44, C_DOT);
        cv_text(16, 64, &FONT_S, "CLEAR PATTERN?", C_LCD);
        cv_text(16, 84, &FONT_S, "YES OR NO?", C_LCD);
    }
    if (fm1_ms < ui_flash_until) { cv_rect(10, LCD_H - 26, 220, 22, C_DOT); cv_text(16, LCD_H - 24, &FONT_S, ui_flash, C_LCD); }
    cv_blit(0, LCD_Y);
}

/* ai_comment: the SEQ page's controls; b: the buttons just pressed */
static void seq_ui(uint32_t b)
{
    seq_pat_t *p = seq_pat();
    int32_t e, x;
    if (ui.seq_clear) {
        if (b & (1u << BTN_PLAY)) { seq_release(); seq_unskip_all(); seq_pat_clear(p); seq_changed(); sq.cur = 0; ui_message("CLEARED", 1000); }
        if (b & (1u << BTN_PLAY | 1u << BTN_REC)) ui.seq_clear = 0;
    } else {
        if (b & (1u << BTN_SAVE)) ui.seq_clear = 1;
        if (!sq.run && sq.rec) {
            if (b & (1u << BTN_ARP)) seq_tie_or_rest(1);
            if (b & (1u << BTN_SEQ)) seq_tie_or_rest(0);
        }
    }
    sq.erase = sq.run && sq.rec && !ui.seq_clear && (fm1_in.buttons & (1u << BTN_SEQ)) != 0u;
    if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
        x = (int32_t)sq.next + e;
        seq_select_pattern((uint32_t)(x < 0 ? 0 : x >= (int32_t)SEQ_NPAT ? (int32_t)SEQ_NPAT - 1 : x));
        p = seq_pat(); ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_SELECT)) != 0) {
        x = (int32_t)sq.cur + e;
        sq.cur = (uint8_t)(x < 0 ? 0 : x >= p->len ? p->len - 1 : x);
        ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {
        seqs.sync_int = e < 0;
        clock_set_sync(seqs.sync_int); seq_changed(); ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_KNOB1)) != 0) {
        x = (int32_t)seqs.tempo + e;
        seqs.tempo = (uint8_t)(x < 40 ? 40 : x > 240 ? 240 : x);
        clk_tempo = seqs.tempo; seq_changed(); ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_KNOB2)) != 0) {
        x = (int32_t)p->len + e;
        p->len = (uint8_t)(x < 1 ? 1 : x > (int32_t)SEQ_STEPS ? (int32_t)SEQ_STEPS : x);
        if (sq.cur >= p->len) sq.cur = (uint8_t)(p->len - 1u);
        seq_unskip_all();
        seq_changed(); ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_KNOB3)) != 0) {
        x = (int32_t)p->div + e;
        p->div = (uint8_t)(x < 0 ? 0 : x >= (int32_t)SEQ_NDIV ? (int32_t)SEQ_NDIV - 1 : x);
        seq_changed(); ui.dirty = 1;
    }
    if ((e = fm1_enc_take(ENC_KNOB4)) != 0) {
        x = (int32_t)p->gate + 5 * e;
        p->gate = (uint8_t)(x < 10 ? 10 : x > 100 ? 100 : x);
        seq_changed(); ui.dirty = 1;
    }
}

/* ai_comment: PLAY and REC from the play and SEQ pages */
static void seq_transport(uint32_t b)
{
    if ((ui.page != PG_PLAY && ui.page != PG_SEQ) || ui.seq_clear) return;
    if (b & (1u << BTN_PLAY)) clock_toggle();
    if (b & (1u << BTN_REC)) {
        sq.rec ^= 1u;
        memset(sq.entry, 0, sizeof sq.entry);
        if (sq.rec && !sq.run) ui.page = PG_SEQ;    /* ai_comment: stopped: step entry, on its page */
        sq.redraw = 1;
    }
}
#endif

static void draw_page(void)
{
    char a[40], b[40], *q;
    draw_header();
    switch (ui.page) {
    case PG_PLAY: draw_play(); break;
#if VZ_SEQ
    case PG_SEQ: draw_seq(); break;
#endif
    case PG_MENU: draw_menu(); break;
    case PG_WRITE:
        if (ui.w_what == 0u && (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM)) {
            q = put(a, "TO OP MEM "); put_voice(q, ui.w_bank, ui.w_num);
            draw_dialog("WRITE OPERATION", a, "PRESETS NUMBER ARP/SEQ", "K2 PATCH  YES  NO");
        } else {
            uint32_t k = ui.w_what ? ui.part : 0u;
            q = put(b, "PATCH "); *q++ = (char)('1' + k); *q = 0;
            q = put(a, "TO "); put_voice(q, ui.w_bank, ui.w_num);
            draw_dialog(sys.mode == MODE_NORMAL ? "WRITE VOICE" : b, a, "PRESETS NUMBER ARP/SEQ", "YES OR NO?");
        }
        break;
    case PG_COPY:
        if (ui.c_dest >= 8u) put(a, "INITIALIZE");
        else { q = put(a, "COPY M"); *q++ = (char)('1' + ui.mod); q = put(q, " TO M"); *q++ = (char)('1' + ui.c_dest); *q = 0; }
        draw_dialog("COPY/INITIALIZE", a, "K2 MODULE / INITIALIZE", "YES OR NO?");
        break;
    case PG_INITALL:
        draw_dialog("SYSTEM", "ALL INITIALIZE", "PUSH YES KEY!", "(NO: KEEP ALL)");
        break;
    }
    draw_footer();
}

static void ui_draw_now(void) { draw_page(); ui.dirty = 0; }

static void ui_redraw_all(void) { lcd_fill(0, 0, 240, 240, C_BLACK); ui.dirty = 1; }

static void ui_init(int init_all)
{
    ui.page = init_all ? PG_INITALL : PG_PLAY;
    ui.menu = 1; ui.fn[1] = 9; ui.fn[2] = 1; ui.fn[3] = 3;
    ui.c_dest = 8; ui.sl_med = 1; ui.sl_data = 2;
    ui_redraw_all();
}

/* ---- the panel */
static void leds(void)
{
    uint32_t k, lit = 0;
    int32_t base = 53 + 12 * sys.oct;
    for (k = 0; k < VZ_NVOICE; k++) {
        const vz_voice_t *v = &vz_voice[k];
        int32_t key = v->key & 127;            /* ai_comment: the sequencer's notes light their keys too */
        if (v->active && v->gate && key >= base && key < base + 27) lit |= 1u << (key - base);
    }
    if (lit != ui.lit_drawn) { for (k = 0; k < 27u; k++) fm1_led_key(KEY_LED(k), lit >> k & 1u); ui.lit_drawn = lit; }
#if VZ_SEQ
    fm1_led_key(BTN_HOME, ui.page == PG_PLAY || (ui.page == PG_SEQ && (fm1_ms & 512u)));
#else
    fm1_led_key(BTN_HOME, ui.page == PG_PLAY);
#endif
    fm1_led_key(BTN_EDIT, ui.page == PG_MENU && ui.menu == 1u);
    fm1_led_key(BTN_FX, ui.page == PG_MENU && ui.menu == 2u);
    fm1_led_key(BTN_GLO, ui.page == PG_MENU && ui.menu == 3u);
    fm1_led_key(BTN_ENV, ui.graphic);
    fm1_led_key(BTN_SAVE, ui.page == PG_WRITE || ui.page == PG_COPY);
    fm1_led_key(BTN_ARP, ui.page != PG_MENU && ui.page != PG_SEQ && (sys.mode == MODE_OPMEM ? sys.sel_op_bank : work_bank[ui.part]) == BANK_INT);
    fm1_led_key(BTN_SEQ, ui.page != PG_MENU && ui.page != PG_SEQ && (sys.mode == MODE_OPMEM ? sys.sel_op_bank : work_bank[ui.part]) == BANK_CARD);
#if VZ_SEQ
    fm1_led_key(BTN_PLAY, ui.page == PG_WRITE || ui.page == PG_COPY || ui.page == PG_INITALL ? (fm1_ms & 256u) != 0u
                              : sq.run && (sq.done - 1u - sq.base) % 24u < 12u);      /* ai_comment: on the beat */
    fm1_led_key(BTN_REC, sq.rec);
#else
    fm1_led_key(BTN_PLAY, (ui.page == PG_WRITE || ui.page == PG_COPY || ui.page == PG_INITALL) && (fm1_ms & 256u));
#endif
    fm1_led_key(BTN_OCT_DOWN, sys.oct < 0 || compare);
    fm1_led_key(BTN_OCT_UP, sys.oct > 0 || compare);
}

static void play_select(uint32_t bank, int32_t delta)   /* PRESETS turned / INTERNAL / CARD in PLAY */
{
    ui.dirty = 1;                               /* (the voice / operation shown) */
    if (sys.mode == MODE_NORMAL) {
        int32_t n = (int32_t)work_num[0] + delta;
        normal_select(bank, (uint32_t)(n < 0 ? 63 : n > 63 ? 0 : n));
        if (sys.prog != 2u) midi_send(0xC0u | sys.tx_ch, (bank == BANK_CARD && sys.prog == 0u ? 64u : 0u) + work_num[0], 0);
    } else if (sys.mode == MODE_OPMEM) {
        int32_t n = (int32_t)sys.sel_op + delta;
        sys.sel_op = (uint8_t)(n < 0 ? 63 : n > 63 ? 0 : n);
        sys.sel_op_bank = (uint8_t)bank;
        memcpy(opw, bank_op(bank, sys.sel_op), VZ_OP_LEN);
        perf_setup();
        if (sys.prog != 2u) midi_send(0xC0u | sys.tx_ch, (bank == BANK_CARD && sys.prog == 0u ? 64u : 0u) + sys.sel_op, 0);
        dirty_sys = 1; t_dirty = fm1_ms;
    } else {                                    /* COMBINATION patch / MULTI area at the cursor */
        uint32_t k = ui.part;
        int32_t n = (int32_t)work_num[k] + delta;
        uint8_t vb = (uint8_t)((bank == BANK_CARD ? 0x40u : 0u) | (uint32_t)(n < 0 ? 63 : n > 63 ? 0 : n));
        if (sys.mode == MODE_COMBI) sys.combi[28u + VZ_SD_LEN * k] = vb; else sys.area[k].voice = vb;
        all_sound_off();
        work_take(k, bank, vb & 63u);
        compare = 0;
        patch_decode(k);
        dirty_sys = 1; t_dirty = fm1_ms;
    }
}

static void write_exec(void)
{
    if (ui.w_bank == BANK_INT ? sys.prot_int : sys.prot_card) { ui_message("PROTECT ON", 1500); return; }
    if (compare) { ui_message("C/R ON CHECK", 1500); return; }
    if (ui.w_what == 0u && (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM)) {
        uint8_t *dst = ui.w_bank == BANK_CARD ? bank_card.op[ui.w_num] : bank_int.op[ui.w_num];
        memcpy(dst, cur_op(), VZ_OP_LEN);
        if (sys.mode == MODE_COMBI) { sys.sel_op_bank = ui.w_bank; sys.sel_op = ui.w_num; dirty_sys = 1; }
    } else {
        uint32_t k = sys.mode == MODE_NORMAL ? 0u : ui.part;
        uint8_t *dst = ui.w_bank == BANK_CARD ? bank_card.v[ui.w_num] : bank_int.v[ui.w_num];
        memcpy(dst, work[k], VZ_VOICE_LEN);
        memcpy(keep[k], work[k], VZ_VOICE_LEN);
        work_bank[k] = ui.w_bank; work_num[k] = ui.w_num; edited[k] = 0;
        if (sys.mode == MODE_NORMAL) { sys.sel_bank = ui.w_bank; sys.sel_voice = ui.w_num; dirty_sys = 1; }
        else if (sys.mode == MODE_COMBI) { sys.combi[28u + VZ_SD_LEN * k] = (uint8_t)((ui.w_bank == BANK_CARD ? 0x40u : 0u) | ui.w_num); dirty_sys = 1; }
    }
    if (ui.w_bank == BANK_CARD) dirty_card = 1; else dirty_int = 1;
    t_dirty = fm1_ms;
    ui.page = PG_PLAY;
    ui_message("OK!", 1000);
}

static void enter_mode(uint32_t m)
{
    sys.mode = (uint8_t)m;
    if (m == MODE_OPMEM) memcpy(opw, bank_op(sys.sel_op_bank, sys.sel_op), VZ_OP_LEN);
    compare = 0;
    ui.part = 0;
    perf_setup();
    if (m == MODE_NORMAL) normal_select(sys.sel_bank, sys.sel_voice);
    if (ui.page == PG_MENU && !fn_ok(ui.menu, ui.fn[ui.menu])) ui.page = PG_PLAY;
    dirty_sys = 1; t_dirty = fm1_ms;
}

static void ui_poll(void)
{
    static prm_t p[32];
    uint32_t b, rel, keys, down, up, k, n;
    int32_t e;
    int32_t base = 53 + 12 * sys.oct;

    /* the keys: notes (the FM-1 has no velocity: KEY VELOCITY, MENU 3-08) */
    keys = fm1_in.notes;
    if (!ui.prev_keys_valid) { ui.prev_keys = keys; ui.prev_keys_valid = 1; }
    down = keys & ~ui.prev_keys; up = ui.prev_keys & ~keys; ui.prev_keys = keys;
    for (k = 0; k < 27u; k++) {
        if (up >> k & 1u) {
            if (local_on) note_off(sys.rx_ch, ui.held_note[k], 1);
            midi_send(0x80u | sys.tx_ch, ui.held_note[k], 64);
#if VZ_SEQ
            seq_input(0, ui.held_note[k], 0);
#endif
        }
        if (down >> k & 1u) {
            int32_t note = base + (int32_t)k;
            if (note < 0 || note > 127) continue;
            ui.held_note[k] = (uint8_t)note;
            if (ui.page == PG_INITALL) continue;
            if (local_on) note_on(sys.rx_ch, (uint32_t)note, sys.vel, 1);
            midi_send(0x90u | sys.tx_ch, (uint32_t)note, sys.vel);
#if VZ_SEQ
            seq_input(1, (uint32_t)note, sys.vel);
#endif
        }
    }

    b = fm1_input_edges(&rel);
    if (b | rel) ui.dirty = 1;

    if (ui.page == PG_INITALL) {
        if (b & (1u << BTN_PLAY)) {
            bank_factory(BANK_INT); bank_factory(BANK_CARD); sys_defaults();
            dirty_int = dirty_card = dirty_sys = 1; t_dirty = fm1_ms;
            enter_mode(MODE_NORMAL);
#if VZ_SEQ
            clock_stop(); seq_release(); seq_defaults(); sq.next = 0; sq.rec = 0; seq_apply(); seq_changed();
#endif
            ui.page = PG_PLAY;
            ui_message("INITIALIZE OK!", 1500);
        } else if (b & (1u << BTN_REC)) ui.page = PG_PLAY;
        leds();
        return;
    }

    /* OCT- / OCT+: the keyboard's octave; both together: COMPARE/RECALL */
    if ((b & (3u << BTN_OCT_DOWN)) && (fm1_in.buttons & (3u << BTN_OCT_DOWN)) == (3u << BTN_OCT_DOWN)) {
        uint32_t i;
        ui.oct_both = 1;
        compare ^= 1u;
        for (i = 0; i < 8u; i++) patch_decode(i);
        ui_message(compare ? "COMPARE" : "RECALL", 800);
    }
    if (rel & (3u << BTN_OCT_DOWN)) {
        if (!ui.oct_both) {
            if ((rel & (1u << BTN_OCT_DOWN)) && sys.oct > -2) sys.oct--;
            if ((rel & (1u << BTN_OCT_UP)) && sys.oct < 3) sys.oct++;
            dirty_sys = 1; t_dirty = fm1_ms;
        }
        if (!(fm1_in.buttons & (3u << BTN_OCT_DOWN))) ui.oct_both = 0;
    }

    /* the MODE key, PLAY, the menus */
    if (b & (1u << BTN_SEL)) { enter_mode((sys.mode + 1u) & 3u); ui.page = PG_PLAY; }
#if VZ_SEQ
    if (b & (1u << BTN_HOME)) ui.page = ui.page == PG_PLAY ? PG_SEQ : PG_PLAY;   /* ai_comment: again: the sequencer */
#else
    if (b & (1u << BTN_HOME)) ui.page = PG_PLAY;
#endif
    for (k = 1; k <= 3u; k++) {
        static const uint32_t MB[4] = {0, BTN_EDIT, BTN_FX, BTN_GLO};
        if (b & (1u << MB[k])) {
            if (k == 2u && sys.mode == MODE_NORMAL && (fm1_in.buttons & (1u << BTN_HOME))) {   /* NORMAL + MENU 2 */
                sd_init(sys.normal_fx, 0); ui_message("MENU 2 INITIALIZED", 1000);
            }
            ui.page = PG_MENU;
            if (ui.menu != k) ui.cur = 0;
            ui.menu = (uint8_t)k;
            if (!fn_ok(k, ui.fn[k])) {          /* the first function that works in this mode */
                uint32_t f;
                for (f = 0; f < NFN[k]; f++) if (fn_ok(k, f)) { ui.fn[k] = (uint8_t)f; break; }
            }
        }
    }
    if (b & (1u << BTN_ENV)) ui.graphic ^= 1u;
#if VZ_SEQ
    if (ui.page != PG_SEQ) ui.seq_clear = 0, sq.erase = 0;
#endif

    switch (ui.page) {
#if VZ_SEQ
    case PG_SEQ:
        if (ui.seq_clear) seq_ui(b);            /* ai_comment: YES / NO answer the question, not the transport */
        else { seq_transport(b); seq_ui(b); }
        break;
#endif
    case PG_PLAY:
#if VZ_SEQ
        seq_transport(b);
        if (ui.page == PG_SEQ) break;
#endif
        if (b & (1u << BTN_ARP)) play_select(BANK_INT, 0);
        if (b & (1u << BTN_SEQ)) play_select(BANK_CARD, 0);
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0)
            play_select(sys.mode == MODE_OPMEM ? sys.sel_op_bank : work_bank[ui.part] == BANK_PRESET ? BANK_INT : work_bank[ui.part], e);
        if (sys.mode == MODE_COMBI) {
            if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {
                int32_t a = (int32_t)sys.combi[0] + e;
                sys.combi[0] = (uint8_t)(a < 0 ? 0 : a > 8 ? 8 : a);
                perf_setup(); dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
            }
            if ((e = fm1_enc_take(ENC_SELECT)) != 0) { int32_t c = (int32_t)ui.part + e; ui.part = (uint8_t)(c < 0 ? 0 : c > 3 ? 3 : c); ui.dirty = 1; }
        } else if (sys.mode == MODE_MULTI) {
            vz_area_t *a;
            if ((e = fm1_enc_take(ENC_SELECT)) != 0) { int32_t c = (int32_t)ui.part + e; ui.part = (uint8_t)(c < 0 ? 0 : c > 7 ? 7 : c); ui.dirty = 1; }
            a = &sys.area[ui.part];
            if ((e = fm1_enc_take(ENC_KNOB1)) != 0) play_select(a->voice & 0x40u ? BANK_CARD : BANK_INT, e);
            if ((e = fm1_enc_take(ENC_KNOB2)) != 0) { int32_t c = (int32_t)a->ch + e; a->ch = (uint8_t)(c < 0 ? 0 : c > 15 ? 15 : c); pc[ui.part].ch = a->ch; dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1; }
            if ((e = fm1_enc_take(ENC_KNOB3)) != 0) {   /* POLY: areas 1-4 and 5-8 share 8 notes each */
                uint32_t g = ui.part & 4u, sum = 0, i;
                int32_t c = (int32_t)a->poly + e;
                for (i = g; i < g + 4u; i++) if (i != ui.part) sum += sys.area[i].poly;
                if (c < 0) c = 0;
                if ((uint32_t)c + sum > 8u) c = (int32_t)(8u - sum);
                a->poly = (uint8_t)c; pc[ui.part].poly = a->poly; pc[ui.part].on = a->poly > 0u;
                dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
            }
            if ((e = fm1_enc_take(ENC_KNOB4)) != 0) { int32_t c = (int32_t)a->level + e; a->level = (uint8_t)(c < 0 ? 0 : c > 99 ? 99 : c); dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1; }
        }
        if (b & (1u << BTN_SAVE)) {
            ui.page = PG_WRITE; ui.w_what = 0;
            ui.w_bank = sys.mode == MODE_OPMEM ? sys.sel_op_bank : work_bank[ui.part] == BANK_PRESET ? BANK_INT : work_bank[ui.part];
            ui.w_num = sys.mode == MODE_OPMEM || sys.mode == MODE_COMBI ? sys.sel_op : work_num[ui.part];
            if (ui.w_bank == BANK_PRESET) ui.w_bank = BANK_INT;
        }
        if (b & (1u << BTN_LFO)) { ui.page = PG_MENU; ui.menu = 1; ui.fn[1] = 0; ui.graphic = 1; }   /* LINE */
        break;

    case PG_WRITE:
        if (b & (1u << BTN_ARP)) ui.w_bank = BANK_INT;
        if (b & (1u << BTN_SEQ)) ui.w_bank = BANK_CARD;
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0 || (e = fm1_enc_take(ENC_KNOB1)) != 0) ui.w_num = (uint8_t)(((int32_t)ui.w_num + e) & 63);
        if ((e = fm1_enc_take(ENC_KNOB2)) != 0 && sys.mode != MODE_NORMAL) ui.w_what ^= 1u;
        if (b & (1u << BTN_PLAY)) write_exec();
        if (b & (1u << BTN_REC)) ui.page = PG_PLAY;
        break;

    case PG_COPY:
        if ((e = fm1_enc_take(ENC_KNOB2)) != 0) { int32_t c = (int32_t)ui.c_dest + e; ui.c_dest = (uint8_t)(c < 0 ? 0 : c > 8 ? 8 : c); }
        if (b & (1u << BTN_PLAY)) {
            uint32_t f = ui.fn[ui.menu];
            if (ui.menu == 1u) {
                if (ui.c_dest >= 8u) { fn_bytes(f, ui.mod, each_init, 0); if (f == 3u) fn_bytes(17u, 8u, each_init, 0); }
                else if (ui.c_dest != ui.mod) m1_copy(f, ui.mod, ui.c_dest);
                edited[ui.part] = 1;
                patch_decode(ui.part);
            } else if (ui.menu == 2u && f >= 1u && f <= 6u) {
                uint8_t tmp[VZ_SD_LEN], *fx = FX();
                sd_init(tmp, fx[0]);
                if (f == 1u) { fx[1] = (uint8_t)((fx[1] & ~8u) | (tmp[1] & 8u)); fx[2] = tmp[2]; }
                else if (f == 2u) fx[3] = tmp[3];
                else { fx[4u + 2u * (f - 3u)] = tmp[4u + 2u * (f - 3u)]; fx[5u + 2u * (f - 3u)] = 0; }
                dirty_sys = 1; t_dirty = fm1_ms;
            }
            ui.page = PG_MENU;
            ui_message(ui.c_dest >= 8u ? "INITIALIZE OK!" : "COPY OK!", 1000);
        }
        if (b & (1u << BTN_REC)) ui.page = PG_MENU;
        break;

    case PG_MENU: {
        uint32_t f = ui.fn[ui.menu];
        prm_t q;
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {   /* the function: skip what this mode does not have */
            int32_t g = (int32_t)f;
            uint32_t tries = 0;
            int32_t steps = e < 0 ? -e : e;
            while (steps-- > 0) {
                tries = 0;
                do { g += e > 0 ? 1 : -1; if (g < 0) g = NFN[ui.menu] - 1; if (g >= NFN[ui.menu]) g = 0; }
                while (!fn_ok(ui.menu, (uint32_t)g) && ++tries < 20u);
            }
            ui.fn[ui.menu] = (uint8_t)g; ui.cur = 0; ui.dirty = 1;
            f = (uint32_t)g;
        }
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {   /* the module (MENU 1), the patch / area (MENU 2) */
            int32_t c;
            if (ui.menu == 1u) { c = (int32_t)ui.mod + e; ui.mod = (uint8_t)(c < 0 ? 0 : c > 7 ? 7 : c); }
            else if (ui.menu == 2u && (sys.mode == MODE_COMBI || sys.mode == MODE_MULTI)) {
                c = (int32_t)ui.part + e; ui.part = (uint8_t)(c < 0 ? 0 : c > (sys.mode == MODE_MULTI ? 7 : 3) ? (sys.mode == MODE_MULTI ? 7 : 3) : c);
            }
            ui.dirty = 1;
        }
        if (!fn_ok(ui.menu, f)) break;
        n = fn_params(p);
        if (!n) break;
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) { int32_t c = (int32_t)ui.cur + e; ui.cur = (uint8_t)(c < 0 ? 0 : c >= (int32_t)n ? (int32_t)n - 1 : c); ui.dirty = 1; }
        if (ui.cur >= n) ui.cur = (uint8_t)(n - 1u);
        q = p[ui.cur];
        for (k = 0; k < 4u; k++) {              /* KNOB 1..4: the parameter at the cursor and the three after it */
            static const uint8_t KN[4] = {ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4};
            int32_t lo, hi, x;
            prm_t r;
            if ((e = fm1_enc_take(KN[k])) == 0 || ui.cur + k >= n) continue;
            r = p[ui.cur + k];
            prm_range(r, &lo, &hi);
            x = prm_get(r);
            if (r.kind == K_CONT && x == 0) x = 11;
            if (r.kind == K_HARM && x == 0) x = 1;
            x += e;
            x = x < lo ? lo : x > hi ? hi : x;
            prm_set(r, x);
            ui.dirty = 1;
        }
        if (b & (1u << BTN_PLAY)) {             /* YES: actions, or a toggle / ON */
            int32_t lo, hi;
            prm_range(q, &lo, &hi);
            if (q.kind == K_EXEC || q.kind == K_FORMAT || q.kind == K_PRESET || q.kind == K_CCOPY) prm_yes(q);
            else if (hi == 1 && lo == 0) prm_set(q, 1);
        }
        if (b & (1u << BTN_REC)) {              /* NO: a toggle OFF */
            int32_t lo, hi;
            prm_range(q, &lo, &hi);
            if (hi == 1 && lo == 0) prm_set(q, 0);
        }
        if (ui.menu == 1u && (f == 3u || f == 9u)) {   /* SUSTAIN (INTERNAL) and END (CARD) on the cursor's step */
            uint32_t st = ui.cur >> 1, m = f == 3u ? 8u : ui.mod, s2;
            uint8_t *v = V();
            if (b & (1u << BTN_ARP)) {
                int was = (v[30u + 18u * st + m] & 0x80u) != 0;
                for (s2 = 0; s2 < 8u; s2++) v[30u + 18u * s2 + m] &= 0x7Fu;
                if (!was) v[30u + 18u * st + m] |= 0x80u;
                edited[ui.part] = 1; patch_decode(ui.part);
            }
            if (b & (1u << BTN_SEQ)) {
                uint8_t *e2 = &v[m == 8u ? 173u : 165u + m];
                uint32_t end = (*e2 >> 4) & 7u;
                set_bits(e2, 0x70u, (end == st ? 7u : st) << 4);
                edited[ui.part] = 1; patch_decode(ui.part);
            }
        }
        if (ui.menu == 1u && (b & (1u << BTN_LFO))) {   /* MODULE ON/OFF */
            V()[175u + ui.mod] ^= 0x80u;
            edited[ui.part] = 1; patch_decode(ui.part);
        }
        if (b & (1u << BTN_SAVE)) {             /* WRITE in a menu: COPY / INITIALIZE */
            if (ui.menu == 1u || (ui.menu == 2u && f >= 1u && f <= 6u)) {
                ui.page = PG_COPY;
                ui.c_dest = ui.menu == 1u && (f == 1u || f == 2u || (f >= 9u && f <= 12u) || f == 14u) ? (uint8_t)((ui.mod + 1u) & 7u) : 8u;
            } else if (ui.menu == 2u && sys.mode == MODE_OPMEM && f == 0u) {
                ui.page = PG_WRITE; ui.w_what = 0; ui.w_bank = sys.sel_op_bank == BANK_PRESET ? BANK_INT : sys.sel_op_bank; ui.w_num = sys.sel_op;
            }
        }
        break;
    }
    }
    if (ui.page != PG_PLAY && ui.page != PG_MENU) { (void)fm1_enc_take(ENC_SELECT); (void)fm1_enc_take(ENC_ALGORITHM); (void)fm1_enc_take(ENC_KNOB3); (void)fm1_enc_take(ENC_KNOB4); }
    if (ui.page == PG_COPY) (void)fm1_enc_take(ENC_PRESETS);
    if (ui.page == PG_MENU) { (void)fm1_enc_take(ENC_KNOB1); (void)fm1_enc_take(ENC_KNOB2); (void)fm1_enc_take(ENC_KNOB3); (void)fm1_enc_take(ENC_KNOB4); }   /* (past the parameters, or none) */
    if (ui.page == PG_PLAY && sys.mode != MODE_MULTI) { (void)fm1_enc_take(ENC_KNOB1); (void)fm1_enc_take(ENC_KNOB2); (void)fm1_enc_take(ENC_KNOB3); (void)fm1_enc_take(ENC_KNOB4); }
    if (ui.page == PG_PLAY && sys.mode != MODE_COMBI) (void)fm1_enc_take(ENC_ALGORITHM);
    if (ui.page == PG_PLAY && sys.mode == MODE_NORMAL) (void)fm1_enc_take(ENC_SELECT);
#if VZ_SEQ
    sq.entry_ok = ui.page == PG_SEQ && !ui.seq_clear;
#endif
    leds();
}

static void ui_draw(void)
{
    uint32_t msg = fm1_ms < ui_flash_until;
    if (msg != ui.msg_drawn) { ui.msg_drawn = msg; ui.dirty = 1; }
#if VZ_SEQ
    if (sq.redraw && ui.page == PG_SEQ && !ui.seq_clear && !msg) {
        static uint8_t shown_run, shown_pat;     /* ai_comment: the lines above the grid changed too */
        if (shown_run != sq.run || shown_pat != seqs.pat) { shown_run = sq.run; shown_pat = seqs.pat; ui.dirty = 1; }
        if (!ui.dirty) draw_seq_grid();
    }
#endif
    if (ui.dirty) ui_draw_now();
}
