/* ai_comment: SPDX-License-Identifier: GPL-3.0-only */
/* ai_comment: The FM-1's sequencer on the host: the whole app (vz1.c on tests/host.c), its panel driven here
 * millisecond by millisecond, the notes checked in what goes out over MIDI.
 *   cc -O1 -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o build/host/vz_seq_test tests/vz_seq_test.c */
#include <stdint.h>
static void midi_log(uint32_t st, uint32_t d1, uint32_t d2);
#define HOST_MIDI_OUT(st, d1, d2) midi_log((st), (d1), (d2))
#define main host_main                          /* ai_comment: (tests/host.c has its own) */
#include "../firmware/src/vz1.c"
#undef main

static struct { uint32_t t, st, note; } ev[4096];
static uint32_t nev, fails;
static void midi_log(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)d2;
    if (nev < 4096u) { ev[nev].t = fm1_ms; ev[nev].st = st & 0xF0u; ev[nev].note = d1; nev++; }
}

#define CHECK(c, what) do { if (c) printf("  ok    %s\n", what); else { printf("  FAIL  %s (line %d)\n", what, __LINE__); fails++; } } while (0)

static void run(uint32_t ms)                    /* ai_comment: as app_main's loop, a pass a millisecond */
{
    static int32_t blk[2u * HALF_FRAMES];
    static uint32_t owed;
    uint32_t k;
    while (ms--) {
        fm1_ms++;
        for (owed += FS; owed >= 1000u * HALF_FRAMES; owed -= 1000u * HALF_FRAMES) {
            memset(blk, 0, sizeof blk);
            app_audio(blk, HALF_FRAMES);
        }
        midi_in();
        seq_poll();
        delay_poll();
        for (k = 0; k < nparts; k++) if (pc[k].on) part_update(k);
        ui_poll();
        ui_draw();
        save_poll();
    }
}

static void tap(uint32_t b) { host_edges |= 1u << b; host_rel_next |= 1u << b; run(2); }
static void turn(uint32_t e, int32_t n) { host_enc[e] += n; run(2); }
#define KEY(n) (1u << ((n) - 53u))              /* ai_comment: the FM-1 key that plays MIDI note n */
static void keys(uint32_t mask, uint32_t ms) { fm1_in.notes = mask; run(ms); }
static void press(uint32_t mask) { keys(mask, 5); keys(0, 5); }

static uint32_t count(uint32_t st, uint32_t note)
{
    uint32_t i, c = 0;
    for (i = 0; i < nev; i++) c += ev[i].st == st && ev[i].note == note;
    return c;
}
static uint32_t when(uint32_t st, uint32_t note, uint32_t nth)   /* ai_comment: ms of the nth (0..), 0: none */
{
    uint32_t i;
    for (i = 0; i < nev; i++)
        if (ev[i].st == st && ev[i].note == note && !nth--) return ev[i].t;
    return 0;
}
static int near(uint32_t a, uint32_t b) { return a + 12u >= b && b + 12u >= a; }   /* ai_comment: an audio block and a bit */
static int silent(void)
{
    uint32_t v;
    for (v = 0; v < VZ_NVOICE; v++) if (vz_voice[v].active && vz_voice[v].gate) return 0;
    return 1;
}
static int balanced(void)                       /* ai_comment: every note sent on was sent off */
{
    uint32_t n;
    for (n = 0; n < 128u; n++) if (count(0x90, n) != count(0x80, n)) return 0;
    return 1;
}
static seq_note_t *at(uint32_t step, uint32_t note) { return seq_find(seqs.pat, step, note); }

int main(void)
{
    uint32_t i, t0;
    ctl_reset();
    sys_defaults();
    bank_factory(BANK_INT);
    bank_factory(BANK_CARD);
    perf_setup();
    normal_select(sys.sel_bank, sys.sel_voice);
    seq_load();
    ui_init(0);
    run(50);

    printf("step entry\n");
    tap(BTN_REC);
    CHECK(ui.page == PG_SEQ && sq.rec && !sq.run, "REC while stopped opens the sequencer, armed");
    press(KEY(60) | KEY(64));
    CHECK(at(0, 60) && at(0, 64) && sq.cur == 1, "a chord goes in step 1, the cursor moves on");
    tap(BTN_ARP);
    CHECK(at(0, 60)->len == 2 && sq.cur == 2, "ARP ties it over step 2");
    tap(BTN_SEQ);
    CHECK(sq.cur == 3 && !at(2, 60), "SEQ is a rest");
    keys(KEY(67), 5);
    tap(BTN_ARP);
    tap(BTN_SEQ);
    keys(0, 5);
    CHECK(at(3, 67) && sq.cur == 4, "a note in step 4; ARP / SEQ while it is held change nothing");
    CHECK(!count(0x90, 72) && silent(), "entry leaves nothing sounding");

    printf("playback, 120 BPM, 1/16, gate 50%%\n");
    tap(BTN_REC);
    nev = 0;
    tap(BTN_PLAY);
    t0 = fm1_ms;
    run(2400);
    CHECK(count(0x90, 60) == 2 && count(0x90, 67) == 2, "two passes of a 16-step (2 s) pattern");
    CHECK(near(when(0x90, 60, 0), t0 + 4), "step 1 starts with PLAY");
    CHECK(near(when(0x90, 67, 0) - when(0x90, 60, 0), 375), "step 4 is three 16ths (375 ms) later");
    CHECK(near(when(0x90, 60, 1) - when(0x90, 60, 0), 2000), "it loops after 2000 ms");
    CHECK(near(when(0x80, 67, 0) - when(0x90, 67, 0), 62), "a note lasts half a step");
    CHECK(near(when(0x80, 60, 0) - when(0x90, 60, 0), 187), "the tied chord lasts a step and a half");
    tap(BTN_PLAY);
    run(20);
    CHECK(!sq.run && balanced() && silent(), "PLAY stops; no note is left on");
    tap(BTN_PLAY);
    tap(BTN_REC);
    tap(BTN_PLAY);
    run(20);
    CHECK(!sq.rec, "STOP disarms REC");

    printf("a held key and the sequencer's same note\n");
    keys(KEY(67), 5);
    tap(BTN_PLAY);
    run(700);
    CHECK(!silent(), "the key still sounds after the sequencer's note ended");
    keys(0, 5);
    tap(BTN_PLAY);
    run(20);
    CHECK(silent(), "and ends when let go");

    printf("live record\n");
    turn(ENC_PRESETS, 1);
    CHECK(seqs.pat == 1, "PRESETS picks pattern 2 at once when stopped");
    tap(BTN_PLAY);
    tap(BTN_REC);
    run(250 - 4);                               /* ai_comment: ~step 3 */
    run(100);                                   /* ai_comment: 100 ms into step 3: nearer step 4 */
    nev = 0;
    keys(KEY(72), 250);                         /* ai_comment: held two steps */
    keys(0, 10);
    CHECK(at(3, 72) && at(3, 72)->len == 2, "quantized to step 4, two steps long");
    CHECK(count(0x90, 72) == 1, "not played a second time as the playhead gets there");
    tap(BTN_REC);
    run(2000);
    CHECK(count(0x90, 72) == 2, "played on the next pass");

    printf("erase\n");
    tap(BTN_REC);
    fm1_in.buttons |= 1u << BTN_SEQ;
    run(2100);
    fm1_in.buttons &= ~(1u << BTN_SEQ);
    run(5);
    CHECK(!at(3, 72), "SEQ held while recording clears the steps passed");
    tap(BTN_REC);

    printf("pattern change, saving\n");
    turn(ENC_PRESETS, -1);
    CHECK(seqs.pat == 1 && sq.next == 0, "while playing, the change waits");
    run(2100);
    CHECK(seqs.pat == 0, "and happens at the loop's end");
    run(2500);
    CHECK(dirty_seq, "the patterns are not written to flash while it plays");
    tap(BTN_PLAY);
    run(2500);
    CHECK(!dirty_seq, "saved after it stops");
    memset(&seqs, 0, sizeof seqs);
    seq_load();
    CHECK(seqs.pat == 0 && at(0, 60) && at(0, 60)->len == 2 && at(3, 67), "the pattern loads back");

    printf("pattern change between step sizes; saving while a clock runs\n");
    seq_pat()->len = 3;                         /* ai_comment: pattern 1: three 16ths; pattern 2: quarters */
    seqs.p[1].div = 0; seqs.p[1].len = 2;
    seqs.p[1].s[0][0] = (seq_note_t){48, 100, 1};
    seqs.p[1].s[1][0] = (seq_note_t){50, 100, 1};
    nev = 0;
    tap(BTN_PLAY);
    turn(ENC_PRESETS, 1);
    run(1500);
    CHECK(near(when(0x90, 50, 0) - when(0x90, 48, 0), 500), "the new pattern's first quarter is a whole one");
    tap(BTN_PLAY);
    run(20);
    turn(ENC_PRESETS, 4);                       /* ai_comment: an empty pattern */
    tap(BTN_PLAY);
    dirty_int = 1; t_dirty = fm1_ms;
    run(3000);
    CHECK(sq.run && !dirty_int, "with an empty pattern running, a WRITE is still saved");
    tap(BTN_PLAY);
    turn(ENC_PRESETS, -5);
    seq_pat()->len = 16;

    printf("MIDI clock, 100 BPM\n");
    nev = 0;
    clock_rt(0xFA);
    t0 = fm1_ms;
    for (i = 0; i < 24u * 48u; i++) { clock_rt(0xF8); run(25); }
    CHECK(sq.run && clk_ext(), "START and clock run the sequencer");
    CHECK(near(when(0x90, 60, 10) - when(0x90, 60, 9), 2400), "once locked, a 16-step pass takes 2400 ms at 100 BPM");
    clock_rt(0xFC);
    run(20);
    CHECK(!sq.run && balanced() && silent(), "STOP ends it cleanly");
    turn(ENC_ALGORITHM, -1);
    clock_rt(0xFA);
    run(20);
    CHECK(seqs.sync_int && !sq.run, "SYNC INTERNAL ignores a MIDI START");

    printf("clear, the other pages\n");
    tap(BTN_SAVE);
    CHECK(ui.seq_clear == 1, "SAVE asks to clear");
    tap(BTN_REC);
    CHECK(!ui.seq_clear && at(0, 60), "NO keeps the pattern");
    tap(BTN_SAVE);
    tap(BTN_PLAY);
    CHECK(!at(0, 60) && !at(3, 67) && !sq.run, "YES clears it, and does not start the transport");
    tap(BTN_HOME);
    CHECK(ui.page == PG_PLAY, "HOME goes back to play");
    tap(BTN_HOME);
    CHECK(ui.page == PG_SEQ, "HOME again opens the sequencer");
    tap(BTN_EDIT);
    tap(BTN_PLAY);
    CHECK(ui.page == PG_MENU && !sq.run, "in a menu PLAY is YES, not the transport");

    printf("%s\n", fails ? "FAILED" : "all passed");
    return fails ? 1 : 0;
}
