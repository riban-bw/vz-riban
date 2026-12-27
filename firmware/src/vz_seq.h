/* ai_comment: SPDX-License-Identifier: GPL-3.0-only */
/* ai_comment: The FM-1's step sequencer: 8 patterns of up to 64 steps, 8 notes a step, step entry and live record.
 * It plays as the FM-1's keys do (the mode's split and layers, KEY TRANSPOSE, LOCAL CONTROL) and sends its notes on
 * the SEND channel. The tempo is kit_clock.h's: our own, or a MIDI clock's (SYNC AUTO).
 *
 * The audio ISR only counts the clock's ticks (seq_tick_isr, 24 a quarter). Notes start and stop from the main loop
 * (seq_poll), as the keys' and MIDI's do, so the voices keep one writer.
 *
 * The patterns live in flash slot 4 (the banks have 0..3). Included by vz1.c, after note_on / note_off. */

#define SEQ_NPAT 8u
#define SEQ_STEPS 64u
#define SEQ_POLY 8u
#define SEQ_SLOT 4u
#define SEQ_VER 1u
#define SEQ_KEY 0x80u                           /* ai_comment: marks a voice's key as the sequencer's, not a held key's */
#define SEQ_NACT 32u
#define SEQ_NDIV 6u

static const uint8_t SEQ_DIV_TICKS[SEQ_NDIV] = {24, 12, 8, 6, 4, 3};
static const char *const SEQ_DIV_NAME[SEQ_NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};

typedef struct { uint8_t note, vel, len; } seq_note_t;   /* ai_comment: vel 0: empty; len in steps */
typedef struct {
    uint8_t len, div, gate;                     /* ai_comment: steps 1..64; SEQ_DIV_TICKS; % of the last step */
    seq_note_t s[SEQ_STEPS][SEQ_POLY];
} seq_pat_t;
typedef struct {
    uint8_t ver, pat, sync_int, tempo;          /* ai_comment: one tempo (BPM) for all patterns */
    seq_pat_t p[SEQ_NPAT];
} seq_store_t;
_Static_assert(sizeof(seq_store_t) <= SLOT_MAX, "the sequencer's patterns must fit one slot");

static seq_store_t seqs __attribute__((section(".pool")));
static uint8_t dirty_seq;

static volatile uint32_t seq_count, seq_origin; /* ai_comment: written by the ISR: ticks so far; the count at START */

static struct {
    uint8_t run, fresh, rec, erase, entry_ok;   /* ai_comment: entry_ok: the SEQ page shows (step entry allowed) */
    uint8_t step, cur, next;                    /* ai_comment: playing step; edit cursor; the pattern queued */
    uint8_t redraw;                             /* ai_comment: the grid changed (the playhead, a note) */
    uint32_t base, done, step_at, anchor;       /* ai_comment: ticks: of START; handled; this step, this pattern began */
    uint32_t entry[4];                          /* ai_comment: the keys held in step entry, a bit a note */
    struct { uint16_t left; uint8_t note, ch, on; } act[SEQ_NACT];          /* ai_comment: notes sounding */
    struct { uint32_t start; uint8_t note, step, pat, used; } held[16];     /* ai_comment: live notes not let go */
    struct { uint8_t note, step, pat, used; } skip[16];  /* ai_comment: recorded ahead: not to be played a second time */
} sq;

static void seq_tick_isr(uint32_t tick)         /* ai_comment: CLOCK_TICK, in the audio ISR */
{
    if (!tick) seq_origin = seq_count;
    seq_count++;
}

static seq_pat_t *seq_pat(void) { return &seqs.p[seqs.pat]; }
static uint32_t seq_step_ticks(void) { return SEQ_DIV_TICKS[seq_pat()->div]; }

static void seq_changed(void) { dirty_seq = 1; t_dirty = fm1_ms; sq.redraw = 1; }

/* ---- ai_comment: the patterns */
static void seq_pat_clear(seq_pat_t *p)
{
    memset(p->s, 0, sizeof p->s);
}

static void seq_defaults(void)
{
    uint32_t k;
    memset(&seqs, 0, sizeof seqs);
    seqs.ver = SEQ_VER;
    seqs.tempo = 120;
    for (k = 0; k < SEQ_NPAT; k++) { seqs.p[k].len = 16; seqs.p[k].div = 3; seqs.p[k].gate = 50; }
}

static void seq_apply(void)                     /* ai_comment: the tempo, the SYNC setting */
{
    clk_tempo = seqs.tempo;
    clock_set_sync(seqs.sync_int);
    if (sq.cur >= seq_pat()->len) sq.cur = 0;
    sq.redraw = 1;
}

static void seq_load(void)
{
    uint32_t k, s, n;
    if (slot_load(SEQ_SLOT, &seqs, sizeof seqs) || seqs.ver != SEQ_VER) seq_defaults();
    if (seqs.pat >= SEQ_NPAT) seqs.pat = 0;
    if (seqs.tempo < 40u || seqs.tempo > 240u) seqs.tempo = 120;
    for (k = 0; k < SEQ_NPAT; k++) {
        seq_pat_t *p = &seqs.p[k];
        if (!p->len || p->len > SEQ_STEPS) p->len = 16;
        if (p->div >= SEQ_NDIV) p->div = 3;
        if (p->gate < 10u || p->gate > 100u) p->gate = 50;
        for (s = 0; s < SEQ_STEPS; s++)
            for (n = 0; n < SEQ_POLY; n++) {
                seq_note_t *x = &p->s[s][n];
                if (x->note > 127u || x->vel > 127u) x->vel = 0;
                if (!x->len || x->len > SEQ_STEPS) x->len = 1;
            }
    }
    sq.next = seqs.pat;
    seq_apply();
}

/* ai_comment: an erase now would be heard or cost keys: recording, or a pattern playing */
static int seq_busy(void)
{
    uint32_t s, n;
    if (!clk_run) return 0;
    if (sq.rec) return 1;
    for (s = 0; s < seq_pat()->len; s++)
        for (n = 0; n < SEQ_POLY; n++) if (seq_pat()->s[s][n].vel) return 1;
    return 0;
}

static void seq_save(void)
{
    slot_save(SEQ_SLOT, &seqs, sizeof seqs);
    dirty_seq = 0;
}

static seq_note_t *seq_find(uint32_t pat, uint32_t step, uint32_t note)
{
    uint32_t n;
    for (n = 0; n < SEQ_POLY; n++) {
        seq_note_t *x = &seqs.p[pat].s[step][n];
        if (x->vel && x->note == note) return x;
    }
    return 0;
}

static int seq_add(uint32_t step, uint32_t note, uint32_t vel)   /* ai_comment: 0: the step is full */
{
    seq_note_t *x = seq_find(seqs.pat, step, note);
    uint32_t n;
    for (n = 0; !x && n < SEQ_POLY; n++)
        if (!seq_pat()->s[step][n].vel) x = &seq_pat()->s[step][n];
    if (!x) return 0;
    x->note = (uint8_t)note; x->vel = (uint8_t)vel; x->len = 1;
    seq_changed();
    return 1;
}

static void seq_unskip_all(void) { memset(sq.skip, 0, sizeof sq.skip); }

static void seq_clear_step(uint32_t step)
{
    uint32_t i;
    for (i = 0; i < 16u; i++) if (sq.skip[i].step == step) sq.skip[i].used = 0;
    memset(seq_pat()->s[step], 0, sizeof seq_pat()->s[step]);
    seq_changed();
}

/* ---- ai_comment: the notes sounding */
static void seq_act_off(uint32_t i)
{
    sq.act[i].on = 0;
    note_off(sys.rx_ch, SEQ_KEY | sq.act[i].note, 1);
    midi_send(0x80u | sq.act[i].ch, sq.act[i].note, 64);
}

static void seq_release(void)
{
    uint32_t i;
    for (i = 0; i < SEQ_NACT; i++) if (sq.act[i].on) seq_act_off(i);
}

static void seq_note(uint32_t note, uint32_t vel, uint32_t ticks)
{
    uint32_t i, at = SEQ_NACT;
    for (i = 0; i < SEQ_NACT; i++)
        if (sq.act[i].on && sq.act[i].note == note) seq_act_off(i);      /* ai_comment: struck again: off first */
    for (i = 0; i < SEQ_NACT; i++) if (!sq.act[i].on) { at = i; break; }
    if (at == SEQ_NACT) { at = 0; seq_act_off(0); }
    sq.act[at].on = 1; sq.act[at].note = (uint8_t)note; sq.act[at].ch = sys.tx_ch;
    sq.act[at].left = (uint16_t)ticks;
    if (local_on) note_on(sys.rx_ch, SEQ_KEY | note, vel, 1);
    midi_send(0x90u | sys.tx_ch, note, vel);
}

/* ---- ai_comment: playback */
static void seq_play_step(void)
{
    uint32_t n, i, st = seq_step_ticks(), gate = st * seq_pat()->gate / 100u;
    if (!gate) gate = 1;
    if (sq.erase) { seq_clear_step(sq.step); return; }
    for (n = 0; n < SEQ_POLY; n++) {
        const seq_note_t *x = &seq_pat()->s[sq.step][n];
        uint32_t skipped = 0;
        if (!x->vel) continue;
        for (i = 0; i < 16u; i++)
            if (sq.skip[i].used && sq.skip[i].pat == seqs.pat && sq.skip[i].step == sq.step && sq.skip[i].note == x->note) { sq.skip[i].used = 0; skipped = 1; }
        if (!skipped) seq_note(x->note, x->vel, (x->len - 1u) * st + gate);
    }
}

static void seq_tick(uint32_t tick)             /* ai_comment: one clock tick since START */
{
    uint32_t i;
    for (i = 0; i < SEQ_NACT; i++)
        if (sq.act[i].on && !--sq.act[i].left) seq_act_off(i);
    if (!sq.fresh && (tick - sq.anchor) % seq_step_ticks()) return;
    if (sq.fresh) { sq.fresh = 0; sq.step = 0; sq.anchor = tick; }
    else if (++sq.step >= seq_pat()->len) {
        sq.step = 0;
        if (sq.next != seqs.pat) {
            seqs.pat = sq.next; sq.anchor = tick;
            seq_unskip_all(); seq_apply(); seq_changed();
        }
    }
    sq.step_at = tick;
    sq.redraw = 1;
    seq_play_step();
}

/* ---- ai_comment: live record: to the nearest step; the length from how long the key was held */
static void seq_rec_on(uint32_t note, uint32_t vel)
{
    uint32_t st = seq_step_ticks(), now = sq.done - 1u - sq.base, step = sq.step, start = sq.step_at, i, ahead = 0;
    if ((now - sq.step_at) * 2u >= st) {        /* ai_comment: nearer the next step */
        step = step + 1u >= seq_pat()->len ? 0u : step + 1u;
        start += st;
        ahead = 1;
    }
    if (!seq_add(step, note, vel)) return;
    if (ahead)
        for (i = 0; i < 16u; i++)
            if (!sq.skip[i].used) { sq.skip[i].used = 1; sq.skip[i].pat = seqs.pat; sq.skip[i].step = (uint8_t)step; sq.skip[i].note = (uint8_t)note; break; }
    for (i = 0; i < 16u; i++)
        if (!sq.held[i].used) {
            sq.held[i].used = 1; sq.held[i].start = start;
            sq.held[i].note = (uint8_t)note; sq.held[i].step = (uint8_t)step; sq.held[i].pat = seqs.pat;
            break;
        }
}

static void seq_rec_off(uint32_t note)
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        uint32_t p, st, len;
        int32_t ticks;
        seq_note_t *x;
        if (!sq.held[i].used || sq.held[i].note != note) continue;
        sq.held[i].used = 0;
        p = sq.held[i].pat;
        st = SEQ_DIV_TICKS[seqs.p[p].div];
        ticks = (int32_t)(sq.done - 1u - sq.base - sq.held[i].start);
        len = ticks > 0 ? ((uint32_t)ticks + st / 2u) / st : 1u;
        if (!len) len = 1;
        if (len > seqs.p[p].len) len = seqs.p[p].len;
        x = seq_find(p, sq.held[i].step, note);
        if (x) { x->len = (uint8_t)len; seq_changed(); }
    }
}

/* ---- ai_comment: step entry (stopped, REC armed, on the SEQ page) */
static void seq_advance(void)
{
    sq.cur = (uint8_t)(sq.cur + 1u >= seq_pat()->len ? 0u : sq.cur + 1u);
    sq.redraw = 1;
}

/* ai_comment: notes from earlier steps that end at (tie) or run past (rest) the cursor */
static void seq_tie_or_rest(int tie)
{
    uint32_t s, n;
    if (sq.entry[0] | sq.entry[1] | sq.entry[2] | sq.entry[3]) return;   /* ai_comment: a chord still held */
    for (s = 0; s < sq.cur; s++)
        for (n = 0; n < SEQ_POLY; n++) {
            seq_note_t *x = &seq_pat()->s[s][n];
            if (!x->vel) continue;
            if (tie && s + x->len == sq.cur) x->len++;
            else if (!tie && s + x->len > sq.cur) x->len = (uint8_t)(sq.cur - s);
        }
    seq_clear_step(sq.cur);
    seq_advance();
}

static void seq_entry(uint32_t on, uint32_t note, uint32_t vel)
{
    uint32_t *w = &sq.entry[note >> 5 & 3u], bit = 1u << (note & 31u);
    if (on) {
        if (!sq.entry_ok) return;
        if (!(sq.entry[0] | sq.entry[1] | sq.entry[2] | sq.entry[3])) seq_clear_step(sq.cur);  /* ai_comment: a new chord */
        *w |= bit;
        seq_add(sq.cur, note, vel);
    } else if (*w & bit) {
        *w &= ~bit;
        if (!(sq.entry[0] | sq.entry[1] | sq.entry[2] | sq.entry[3])) seq_advance();   /* ai_comment: all let go */
    }
}

static void seq_input(uint32_t on, uint32_t note, uint32_t vel)  /* ai_comment: a key, or a note on the RECEIVE channel */
{
    note &= 127u;
    if (!on) {                                  /* ai_comment: always: a key held across STOP or REC off ends cleanly */
        if (sq.run) seq_rec_off(note);
        seq_entry(0, note, 0);
    } else if (sq.rec) {
        if (sq.run) seq_rec_on(note, vel);
        else seq_entry(1, note, vel);
    }
}

static void seq_select_pattern(uint32_t n)
{
    sq.next = (uint8_t)n;
    if (!sq.run) { seqs.pat = sq.next; sq.cur = 0; seq_apply(); seq_changed(); }
    sq.redraw = 1;
}

static void seq_stopped(void)
{
    uint32_t i;
    seq_release();
    for (i = 0; i < 16u; i++) {
        if (sq.held[i].used) seq_rec_off(sq.held[i].note);
        sq.skip[i].used = 0;
    }
    sq.run = 0;
    if (sq.next != seqs.pat) seq_select_pattern(sq.next);
    sq.redraw = 1;
}

static void seq_poll(void)                      /* ai_comment: the main loop, and while the screen is sent */
{
    uint32_t origin, total;
    clock_poll();
    if (!clk_run) {
        if (sq.run) { seq_stopped(); sq.rec = 0; }   /* ai_comment: STOP disarms, so the take gets saved */
        return;
    }
    do { origin = seq_origin; total = seq_count; } while (origin != seq_origin);
    if (!sq.run || origin != sq.base) {         /* ai_comment: START (again) */
        if (sq.run) seq_stopped();
        sq.run = 1; sq.fresh = 1; sq.base = origin; sq.done = origin;
        memset(sq.entry, 0, sizeof sq.entry);
    }
    if (total - sq.done > 96u) {                /* ai_comment: stalled for a beat or more: no burst of old notes */
        seq_release();
        sq.done = total - 1u;
    }
    while (sq.done != total) {
        uint32_t t = sq.done - sq.base;
        sq.done++;
        seq_tick(t);
    }
}
