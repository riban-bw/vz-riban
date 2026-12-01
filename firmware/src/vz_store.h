/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ-1's memories, in its own data format (docs/VZ1-DATA.md), and where they live on the FM-1.
 *
 *   PRESET     64 voices + 64 operation memories in ROM (flash, const): what MENU 3-07 PRESET CALL and a SYSTEM ALL
 *              INITIALIZE (WRITE held at power-on) take
 *   INTERNAL   64 voices + 64 operation memories, the VZ-1's battery-backed RAM: flash slots 0 and 1
 *   CARD       a RAM card (64 voices + 64 operations), slots 2 and 3; it starts as the card bank built in
 *   system     MENU 3 settings, the NORMAL mode's effect data, the MULTI CHANNEL areas, what was selected: settings
 *
 * The voices stay in the 336-byte form the VZ-1 sends and stores, so SysEx, cards and editing all work on the same
 * bytes; the engine plays a decoded copy (vz_patch_t). Voice numbers: bank A..H x 1..8 = 0..63 (A1 = 0). */
#ifndef VZ_STORE_H
#define VZ_STORE_H

#define VZ_VOICE_LEN 336u
#define VZ_OP_LEN 100u
#define VZ_SD_LEN 18u                           /* the "sound data" of one patch in an operation (bytes 28..45) */

typedef struct {
    uint8_t v[64][VZ_VOICE_LEN];
    uint8_t op[64][VZ_OP_LEN];
} vz_bank_t;

enum { BANK_INT, BANK_CARD, BANK_PRESET };

static vz_bank_t bank_int __attribute__((section(".pool")));
static vz_bank_t bank_card __attribute__((section(".pool")));

static const uint8_t *bank_voice(uint32_t bank, uint32_t n)
{
    n &= 63u;
    return bank == BANK_CARD ? bank_card.v[n] : bank == BANK_PRESET ? VZ_BANK_PRESET_VOICE[n] : bank_int.v[n];
}
static const uint8_t *bank_op(uint32_t bank, uint32_t n)
{
    n &= 63u;
    return bank == BANK_CARD ? bank_card.op[n] : bank == BANK_PRESET ? VZ_BANK_PRESET_OP[n] : bank_int.op[n];
}

/* ---- the system settings (MENU 3, the modes' data that is not in a voice or an operation) */
#define SYS_VER 3u
typedef struct {
    uint8_t voice, ch, poly, level;             /* voice: bit 6 card, 0..5 number; ch 0..15; poly 0..16; level 0..99 */
    uint8_t fx[VZ_SD_LEN];                      /* MENU 2-01..06 as in an operation's sound data; fx[13], [14]: PITCH */
} vz_area_t;

typedef struct {
    uint8_t ver, mode;                          /* MODE_* */
    uint8_t rx_ch, tx_ch;                       /* MENU 3-03: 0..15 */
    uint8_t prog;                               /* MENU 3-04 PROG NO: 0 = 0-127, 1 = 0-63, 2 = DIS */
    uint8_t excl, cont_no, vol_in;              /* EXCLUSIVE ENA, CONT NO (0 OFF, 12..31), VOLUME ENA */
    uint8_t total_bend, bend_range, bend_rel;   /* MENU 3-05 */
    int8_t tune;                                /* MENU 3-00 MASTER TUNE: -64..63 (1.6 cent steps, CAL) */
    int8_t transpose;                           /* MENU 3-00 KEY TRANSPOSE: -12..12 */
    uint8_t prot_int, prot_card;                /* MENU 3-01 */
    uint8_t sel_bank, sel_voice;                /* NORMAL: the voice selected */
    uint8_t sel_op_bank, sel_op;                /* OPERATION MEMORY: the one selected */
    int8_t oct;                                 /* the FM-1's keyboard octave */
    uint8_t vel;                                /* the FM-1's keys: their velocity (no velocity sensing) */
    uint8_t normal_fx[VZ_SD_LEN];               /* NORMAL mode's MENU 2-01..06 */
    vz_area_t area[8];                          /* MULTI CHANNEL areas 1..8 */
    uint8_t combi[VZ_OP_LEN];                   /* the COMBINATION working area */
} vz_sys_t;

static vz_sys_t sys;

static void sd_init(uint8_t *sd, uint32_t voice)   /* a sound data block as MENU 2 initializes it */
{
    uint32_t i;
    for (i = 0; i < VZ_SD_LEN; i++) sd[i] = 0;
    sd[0] = (uint8_t)voice;
    sd[1] = 0x10;                               /* sustain pedal ENA */
    sd[3] = 0x80 | 2u;                          /* bend range 2, release ENA */
    sd[4] = 0x80; sd[6] = 0x80; sd[8] = 0x80; sd[10] = 0x80;   /* sensitivities + 0 */
    sd[12] = 99;                                /* level */
    sd[14] = 0x80;                              /* pitch + 0 */
    sd[15] = 1; sd[16] = 127;                   /* velocity split: all */
}

static void op_init(uint8_t *o)
{
    uint32_t k;
    for (k = 0; k < VZ_OP_LEN; k++) o[k] = 0;
    o[0] = 0;
    for (k = 0; k < 12u; k++) o[1u + k] = (uint8_t)"INIT OPERATE"[k];
    o[16] = 60; o[17] = 52; o[18] = 68; o[19] = 84;   /* C4; E3 G#4 C6 */
    o[20] = 48; o[21] = 72; o[22] = 36; o[23] = 48; o[24] = 60; o[25] = 72; o[26] = 84; o[27] = 96;
    for (k = 0; k < 4u; k++) sd_init(o + 28u + VZ_SD_LEN * k, k);
}

static void sys_defaults(void)
{
    uint32_t i;
    uint8_t *b = (uint8_t *)&sys;
    for (i = 0; i < sizeof sys; i++) b[i] = 0;
    sys.ver = SYS_VER;
    sys.excl = 1; sys.cont_no = 0; sys.vol_in = 1;
    sys.bend_range = 2; sys.bend_rel = 1;
    sys.vel = 100;
    sd_init(sys.normal_fx, 0);
    for (i = 0; i < 8u; i++) {
        sys.area[i].voice = (uint8_t)i;
        sys.area[i].ch = (uint8_t)i;
        sys.area[i].poly = 2;
        sys.area[i].level = 99;
        sd_init(sys.area[i].fx, i);
    }
    op_init(sys.combi);
}

static void sys_check(void)
{
    uint32_t i;
    if (sys.mode > 3u) sys.mode = 0;
    sys.rx_ch &= 15u; sys.tx_ch &= 15u;
    if (sys.prog > 2u) sys.prog = 0;
    if (sys.cont_no && (sys.cont_no < 12u || sys.cont_no > 31u)) sys.cont_no = 0;
    if (sys.bend_range > 48u) sys.bend_range = 2;
    if (sys.tune < -64) sys.tune = 0;
    if (sys.transpose < -12 || sys.transpose > 12) sys.transpose = 0;
    if (sys.sel_bank > 2u) sys.sel_bank = 0;
    sys.sel_voice &= 63u; sys.sel_op &= 63u;
    if (sys.sel_op_bank > 2u) sys.sel_op_bank = 0;
    if (sys.oct < -2 || sys.oct > 3) sys.oct = 0;
    if (!sys.vel || sys.vel > 127u) sys.vel = 100;
    for (i = 0; i < 8u; i++) {
        sys.area[i].ch &= 15u;
        if (sys.area[i].poly > 16u) sys.area[i].poly = 2;
        if (sys.area[i].level > 99u) sys.area[i].level = 99;
    }
    if (sys.combi[0] > 8u) sys.combi[0] = 0;
}

/* ---- flash: INTERNAL in slots 0 (voices A1..F8) and 1 (G1..H8, operations); CARD in 2 and 3 */
#define VZ_SPLIT 48u
static uint8_t slot_buf[VZ_SPLIT * VZ_VOICE_LEN] __attribute__((section(".pool")));

static int bank_save(uint32_t which)
{
    vz_bank_t *b = which == BANK_CARD ? &bank_card : &bank_int;
    uint32_t s = which == BANK_CARD ? 2u : 0u, i;
    int rc = slot_save(s, b->v[0], VZ_SPLIT * VZ_VOICE_LEN);
    uint8_t *p = slot_buf;
    for (i = VZ_SPLIT; i < 64u; i++, p += VZ_VOICE_LEN) memcpy(p, b->v[i], VZ_VOICE_LEN);
    memcpy(p, b->op, sizeof b->op);
    rc |= slot_save(s + 1u, slot_buf, (64u - VZ_SPLIT) * VZ_VOICE_LEN + sizeof b->op);
    return rc;
}

static int bank_load(uint32_t which)
{
    vz_bank_t *b = which == BANK_CARD ? &bank_card : &bank_int;
    uint32_t s = which == BANK_CARD ? 2u : 0u, i;
    const uint8_t *p = slot_buf;
    if (slot_load(s, slot_buf, VZ_SPLIT * VZ_VOICE_LEN)) return -1;
    memcpy(b->v[0], slot_buf, VZ_SPLIT * VZ_VOICE_LEN);
    if (slot_load(s + 1u, slot_buf, (64u - VZ_SPLIT) * VZ_VOICE_LEN + sizeof b->op)) return -1;
    for (i = VZ_SPLIT; i < 64u; i++, p += VZ_VOICE_LEN) memcpy(b->v[i], p, VZ_VOICE_LEN);
    memcpy(b->op, p, sizeof b->op);
    return 0;
}

static void bank_factory(uint32_t which)        /* INTERNAL: the presets (SYSTEM ALL INITIALIZE); CARD: the card ROM */
{
    uint32_t i;
    for (i = 0; i < 64u; i++) {
        if (which == BANK_CARD) {
            memcpy(bank_card.v[i], VZ_BANK_CARD_VOICE[i], VZ_VOICE_LEN);
            memcpy(bank_card.op[i], VZ_BANK_CARD_OP[i], VZ_OP_LEN);
        } else {
            memcpy(bank_int.v[i], VZ_BANK_PRESET_VOICE[i], VZ_VOICE_LEN);
            memcpy(bank_int.op[i], VZ_BANK_PRESET_OP[i], VZ_OP_LEN);
        }
    }
}

/* ---- display values <-> the VZ's internal bytes (the manual's ranges; VZEdit and riban-bw/vzeditor agree on the
 * mappings: rates and LFO values are x 1.28, levels and depths are attenuations) */
static uint32_t rate_in(uint32_t d) { return d >= 99u ? 127u : (d * 127u + 49u) / 99u; }
static uint32_t rate_out(uint32_t i) { return i >= 127u ? 99u : (i * 99u + 63u) / 127u; }

static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_u(char *p, uint32_t v, uint32_t digits)   /* digits: at least (zero padded) */
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v || n < digits);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static char *put_s(char *p, int32_t v, uint32_t digits)    /* with its sign, always */
{
    *p++ = v < 0 ? '-' : '+';
    return put_u(p, (uint32_t)(v < 0 ? -v : v), digits);
}
static char *put_note(char *p, uint32_t n)      /* MIDI note -> C4 = 60 (the VZ-1 names the keys so: C2 .. C7) */
{
    int32_t o = (int32_t)(n / 12u) - 1;
    p = put(p, NOTE_NAME[n % 12u]);
    if (o < 0) { *p++ = '-'; o = -o; }
    *p++ = (char)('0' + o);
    *p = 0;
    return p;
}
static char *put_voice(char *p, uint32_t bank, uint32_t n)   /* "INT A-1" */
{
    p = put(p, bank == BANK_CARD ? "CRD " : bank == BANK_PRESET ? "PRE " : "INT ");
    *p++ = (char)('A' + (n >> 3) % 8u);
    *p++ = '-';
    *p++ = (char)('1' + (n & 7u));
    *p = 0;
    return p;
}
static void name12(char *d, const uint8_t *s)
{
    uint32_t i;
    for (i = 0; i < 12u; i++) d[i] = s[i] >= 32u && s[i] < 127u ? (char)s[i] : ' ';
    d[12] = 0;
}
#endif
