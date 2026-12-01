/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ-1's System Exclusive messages (Casio, manufacturer 44h; VZ-1/VZ-10M MIDI System Exclusive Format):
 *
 *   F0 44 03 00 7n 00 II <voice: 336 bytes as 672 nibbles, high first> CS F7      Tone Data 1 (one voice)
 *   F0 44 03 00 7n 01 II <operation: 100 bytes as 200 nibbles> CS F7              Operation Data 1
 *   F0 44 03 00 7n 70 dd F7                                                       SAVE/LOAD (MENU 3-02) begins:
 *                                                                                 dd 0 VOICE, 1 OP MEM, 2 VC+OP
 *   F0 44 03 00 7n 74 <64 x (voice, CS)> <64 x (operation, CS)> F7                SAVE/LOAD data (as dd says)
 *   F0 44 03 00 7n 71 F7                                                          SAVE/LOAD ends
 *   F0 44 03 00 7n 10 II F7 / 11 II F7                                            send request: a voice / an op.
 *
 *   n   the basic channel (MENU 3-03 RECEIVE), II the receive area: 40 NORMAL C/R (the voice being edited),
 *       41..44 COMBINATION C/R of patch 1..4; for an operation 40, the sound area
 *   CS  7 bit: the sum of the data bytes plus CS is 0 mod 128 (checked against real VZ dumps)
 *
 * Nothing is received unless MENU 3-04 EXCLUSIVE = ENA; a SAVE/LOAD writes the INTERNAL memory and is refused while
 * MENU 3-01 INTERNAL protect is ON. The request codes (10h, 11h) follow Casio's CZ habit: CAL, unconfirmed.
 *
 * Bytes come in through SYSEX_HOOK (usb.c, midi_uart.c, in the timer ISR) into a ring; the main loop parses them
 * as a stream, so a 56 KB bank never needs a buffer of its size. */
#ifndef VZ_SYSEX_H
#define VZ_SYSEX_H

#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif
#define SXR 4096u
static uint8_t sxr[SXR];
static volatile uint32_t sxr_w, sxr_r;
static uint32_t sx_room(void) { return SXR - (sxr_w - sxr_r); }
static void sx_hook(uint32_t b, uint32_t src)   /* ISR */
{
    (void)src;
    if (sxr_w - sxr_r < SXR) { sxr[sxr_w % SXR] = (uint8_t)b; RING_PUBLISH(); sxr_w++; }
}

/* what the parser reports to the app (vz1.c) */
static void sx_got_voice(uint32_t area, const uint8_t *v);
static void sx_got_op(const uint8_t *o);
static void sx_send_voice(uint32_t area);
static void sx_send_op(void);
static void sx_bank_begin(void);
static void sx_bank_end(uint32_t voices, uint32_t ops, uint32_t bad);

enum { SX_IDLE, SX_HEAD, SX_DATA, SX_SKIP };
static struct {
    uint8_t state, head[8], hn, cmd, area, dtype, nib, hi;
    uint8_t buf[VZ_VOICE_LEN];
    uint32_t pos, want, rec, sum, voices, ops, bad;
    uint8_t loading;                            /* a 70 came: the 74 that follows is a bank */
} sx;

static int sx_ours(void)
{
    return sx.head[1] == 0x44u && sx.head[2] == 0x03u && sx.head[3] == 0x00u && (sx.head[4] & 0xF0u) == 0x70u &&
           (sx.head[4] & 15u) == sys.rx_ch && sys.excl;
}

static void sx_record_done(void)                /* a voice or an operation and its checksum are in */
{
    int ok = ((sx.sum + sx.hi) & 0x7Fu) == 0u;
    if (sx.cmd == 0x74u) {
        int voices = sx.dtype != 1u, rec = (int)sx.rec;
        if (!ok) sx.bad++;
        else if (voices && rec < 64) { memcpy(bank_int.v[rec], sx.buf, VZ_VOICE_LEN); sx.voices++; }
        else if (rec < 128) { memcpy(bank_int.op[voices ? rec - 64 : rec], sx.buf, VZ_OP_LEN); sx.ops++; }
        sx.rec++;
        sx.want = (sx.dtype != 1u && sx.rec < 64u) ? VZ_VOICE_LEN : VZ_OP_LEN;
        if ((sx.dtype == 0u && sx.rec >= 64u) || sx.rec >= (sx.dtype == 2u ? 128u : 64u)) sx.state = SX_SKIP;
    } else {
        if (ok) { if (sx.cmd == 0x00u) sx_got_voice(sx.area, sx.buf); else sx_got_op(sx.buf); }
        sx.state = SX_SKIP;
    }
    sx.pos = 0; sx.sum = 0; sx.nib = 0;
}

static void sx_byte(uint32_t b)
{
    if (b == 0xF0u) { sx.state = SX_HEAD; sx.hn = 0; sx.head[sx.hn++] = 0xF0; return; }
    if (b == 0xF7u) {
        if (sx.state == SX_HEAD && sx.hn >= 6u && sx_ours()) {   /* the short ones */
            uint32_t c = sx.head[5];
            if (c == 0x70u && sx.hn >= 7u) { sx.loading = 1; sx.dtype = sx.head[6] <= 2u ? sx.head[6] : 2u; sx_bank_begin(); }
            else if (c == 0x71u) { sx.loading = 0; }
            else if (c == 0x10u) sx_send_voice(sx.hn >= 7u ? sx.head[6] : 0x40u);
            else if (c == 0x11u) sx_send_op();
        }
        if (sx.cmd == 0x74u && sx.state != SX_IDLE) { sx_bank_end(sx.voices, sx.ops, sx.bad); sx.cmd = 0; }
        sx.state = SX_IDLE;
        return;
    }
    if (b & 0x80u) { sx.state = SX_IDLE; return; }
    switch (sx.state) {
    case SX_HEAD:
        sx.head[sx.hn++] = (uint8_t)b;
        if (sx.hn == 6u) {
            if (!sx_ours()) { sx.state = SX_SKIP; break; }
            sx.cmd = sx.head[5];
            if (sx.cmd == 0x74u) {              /* a bank: data from the next byte on */
                if (!sx.loading) sx.dtype = 2u;
                if (sys.prot_int) { sx.state = SX_SKIP; sx_bank_end(0, 0, 1); sx.cmd = 0; break; }
                sx.rec = 0; sx.voices = sx.ops = sx.bad = 0;
                sx.want = sx.dtype == 1u ? VZ_OP_LEN : VZ_VOICE_LEN;
                sx.pos = 0; sx.sum = 0; sx.nib = 0;
                sx.state = SX_DATA;
                if (!sx.loading) sx_bank_begin();
            }
        } else if (sx.hn == 7u && (sx.cmd == 0x00u || sx.cmd == 0x01u)) {
            sx.area = (uint8_t)b;
            sx.want = sx.cmd ? VZ_OP_LEN : VZ_VOICE_LEN;
            sx.pos = 0; sx.sum = 0; sx.nib = 0;
            sx.state = SX_DATA;
        } else if (sx.hn >= sizeof sx.head) sx.state = SX_SKIP;
        break;
    case SX_DATA:
        if (sx.pos < sx.want) {                 /* nibbles, high first */
            if (!sx.nib) { sx.hi = (uint8_t)(b & 15u); sx.nib = 1; }
            else { sx.buf[sx.pos] = (uint8_t)(sx.hi << 4 | (b & 15u)); sx.sum += sx.buf[sx.pos]; sx.pos++; sx.nib = 0; }
        } else {                                /* the checksum byte */
            sx.hi = (uint8_t)b;
            sx_record_done();
        }
        break;
    default:
        break;
    }
}

static void sx_poll(void)                       /* main loop: what has come */
{
    uint32_t n = 0;
    while (sxr_r != sxr_w && n++ < 8192u) {
        uint8_t b;
        RING_PUBLISH();
        b = sxr[sxr_r % SXR];
        sxr_r++;
        sx_byte(b);
    }
}

/* ---- out: the messages built whole, then sent as one (usb.c's ota_wire_send waits for room, feeding USB) */
static uint8_t sx_out[6u + 64u * (2u * VZ_VOICE_LEN + 1u) + 64u * (2u * VZ_OP_LEN + 1u) + 1u] __attribute__((section(".pool")));

static uint32_t sx_put_data(uint8_t *p, const uint8_t *d, uint32_t n)
{
    uint32_t i, s = 0;
    for (i = 0; i < n; i++) { p[2u * i] = d[i] >> 4; p[2u * i + 1u] = d[i] & 15u; s += d[i]; }
    p[2u * n] = (uint8_t)((128u - (s & 0x7Fu)) & 0x7Fu);
    return 2u * n + 1u;
}
static uint32_t sx_head(uint8_t *p, uint32_t cmd)
{
    p[0] = 0xF0; p[1] = 0x44; p[2] = 0x03; p[3] = 0x00; p[4] = (uint8_t)(0x70u | sys.tx_ch); p[5] = (uint8_t)cmd;
    return 6u;
}

static void sx_wire(const uint8_t *p, uint32_t n);   /* vz1.c: USB (device) or a file (host) */

static void sx_dump_voice(const uint8_t *v, uint32_t area)
{
    uint32_t w = sx_head(sx_out, 0x00u);
    sx_out[w++] = (uint8_t)area;
    w += sx_put_data(sx_out + w, v, VZ_VOICE_LEN);
    sx_out[w++] = 0xF7;
    sx_wire(sx_out, w);
}
static void sx_dump_op(const uint8_t *o)
{
    uint32_t w = sx_head(sx_out, 0x01u);
    sx_out[w++] = 0x40;
    w += sx_put_data(sx_out + w, o, VZ_OP_LEN);
    sx_out[w++] = 0xF7;
    sx_wire(sx_out, w);
}
static void sx_dump_bank(const vz_bank_t *b, uint32_t dtype)   /* MENU 3-02 SAVE to MIDI */
{
    uint32_t w = sx_head(sx_out, 0x70u), i;
    sx_out[w++] = (uint8_t)dtype;
    sx_out[w++] = 0xF7;
    sx_wire(sx_out, w);
    w = sx_head(sx_out, 0x74u);
    if (dtype != 1u) for (i = 0; i < 64u; i++) w += sx_put_data(sx_out + w, b->v[i], VZ_VOICE_LEN);
    if (dtype != 0u) for (i = 0; i < 64u; i++) w += sx_put_data(sx_out + w, b->op[i], VZ_OP_LEN);
    sx_out[w++] = 0xF7;
    sx_wire(sx_out, w);
    w = sx_head(sx_out, 0x71u);
    sx_out[w++] = 0xF7;
    sx_wire(sx_out, w);
}
#endif
