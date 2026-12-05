/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ-riban core: this firmware (firmware/src/vz1.c) as an FM1VST core module (core-api/fm1core.h, ABI 6), for
 * FM1VST and FM1Player (the Zynthian LV2 instrument). Built with FM1VST's Dinghy family glue
 * (core-glue/dinghy/dinghy_pre.h, dinghy_glue.h) on Dinghy's own fake FM-1, tests/host.c, in its DINGHY_CORE mode
 * (no script, no main: the glue runs app_main as a coroutine, one pass a device millisecond, and renders app_audio's
 * 256-frame blocks with the device's MASTER curve).
 *
 *   the flash    host.c's stores go straight into the core's flash image, in the device's own format at the
 *                device's offsets (platform.c area_load / area_save; store.h): the settings 0xFC000, the four bank
 *                slots 0x97000.. (INTERNAL, CARD). A flash image saved by the host boots the same sounds.
 *   SysEx        the VZ-1's dumps are longer than the glue's 640-byte frames (a voice: 680 bytes, a memory: 56 KB),
 *                so they bypass it: the descriptor's midi_in (core_vz1_desc.c) streams SysEx bytes into vz1.c's
 *                ring as the device's usb.c does (SYSEX_HOOK), and refuses the packet (0: the host retries) while
 *                the ring is nearly full. Out: whole messages into the MIDI out queue as USB-MIDI SysEx packets; a
 *                long one (a memory dump) waits a pass whenever the queue is full, so the host takes it in parts.
 *   MIDI out     midi_send -> the glue's queue (USB-MIDI, cable 0)
 *   not here     USB audio, the updater's identity, the rescue, the boot guard (the device's alone) */
#define DINGHY_HOST 1
#define DINGHY_CORE 1
#include "dinghy_pre.h"

/* ---- what host.c and vz1.c call into (defined before them: they need only the glue's helpers) */
#define HOST_POLL() fm1core_dg_poll()
#define HOST_MIDI_OUT(st, d1, d2) fm1core_dg_midi_out((st), (d1), (d2))

static void fm1core_vz_sysex_out(const uint8_t *p, uint32_t n)
{
    while (n) {                                /* (a part at a time, the rest after the host has taken some) */
        uint32_t room = FM1CORE_DG_MQ - (fm1core_dg_mo_w - fm1core_dg_mo_r), k;
        if (room < 8u) {
            if (!fm1coro_inside())
                return;                        /* (outside the main loop: no one to wait; never happens) */
            fm1coro_yield();
            continue;
        }
        k = (room - 4u) * 3u;
        if (k >= n) {
            fm1core_dg_sysex_out(p, n);
            return;
        }
        k -= k % 3u;                           /* a part that is not the end: whole CIN 4 packets */
        {
            uint32_t i;
            for (i = 0; i < k; i += 3u)
                fm1core_dg_midi_pkt(4u | (uint32_t)p[i] << 8 | (uint32_t)p[i + 1u] << 16 | (uint32_t)p[i + 2u] << 24);
        }
        p += k;
        n -= k;
    }
}
#define HOST_SYSEX_OUT(p, n) fm1core_vz_sysex_out((p), (n))

/* platform.c's area_load / area_save on the core's flash image: [magic][length][crc32] then the bytes, the header
 * written last; an erase stalls the audio as on the device (common/nor.c) */
static int host_area_load(uint32_t at, uint32_t max, uint32_t magic, void *p, uint32_t n)
{
    uint32_t h[3];
    if (n > max || fm1nor_read(at, h, sizeof h) || h[0] != magic || h[1] != n || fm1nor_read(at + sizeof h, p, n))
        return -1;
    return fm1core_dg_crc32((const uint8_t *)p, n) == h[2] ? 0 : -1;
}
static int host_area_save(uint32_t at, uint32_t sectors, uint32_t magic, const void *p, uint32_t n)
{
    uint32_t h[3] = {magic, n, 0}, k;
    if (n > sectors * 0x1000u - sizeof h)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    for (k = 0; k < sectors; k++)
        if (fm1nor_erase(at + k * 0x1000u))
            return -8;
    if (fm1nor_prog_span(at + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(at, h, sizeof h);
}

#include "vz1.c"
#include "exit_end.h"

/* ---- SysEx in (core_vz1_desc.c's midi_in): the bytes of a USB-MIDI SysEx packet into vz1.c's ring */
int fm1core_vz_sysex_in(uint32_t pkt)
{
    static const uint8_t NB[4] = {3, 1, 2, 3};
    const uint32_t cin = pkt & 0xFu;
    uint32_t i;
    if (cin < 4u || cin > 7u)
        return -1;                             /* (not SysEx: the glue's) */
    if (sx_room() < 8u)
        return 0;                              /* (full: the host offers it again) */
    for (i = 0; i < NB[cin - 4u]; i++)
        sx_hook((pkt >> (8u * (i + 1u))) & 0xFFu, 1u);
    return 1;
}

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;                        /* (fm1_input_edges: taken by the app's pass) */
    host_rel |= up;
    for (i = 0; i < FM1P_NENC; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return host_leds >> id & 1u ? FM1P_LED_LIT : host_glow >> id & 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq[mq_w % 64u][3] = 1;                     /* (USB) */
    mq_w++;
    return 1;
}
static void fm1core_dg_stores_load(void) {}    /* (the stores are the image itself) */
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    /* save_poll's deferred saves, now (it waits 2 s after the last change, and for silence) */
    if (dirty_sys) { sys_check(); settings_save(&sys, sizeof sys); dirty_sys = 0; }
    if (dirty_int) { bank_save(BANK_INT); dirty_int = 0; }
    if (dirty_card) { bank_save(BANK_CARD); dirty_card = 0; }
    return 1;
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    char v[40] = "";
    if (sys.mode == MODE_NORMAL)
        put_voice(v, work_bank[0], work_num[0]);
    else if (sys.mode == MODE_COMBI || sys.mode == MODE_OPMEM)   /* a layered KEY ASSIGN shares the 16 voices */
        snprintf(v, sizeof v, "KEY ASSIGN %s, %u notes", KA[cur_op()[0] <= 8u ? cur_op()[0] : 0].name, (unsigned)mode_notes());
    snprintf(buf, n, "%s, %s%s%s", MODE_NAME[sys.mode], ui.page == PG_MENU ? "menu" : "play", v[0] ? ", " : "", v);
}

/* ---- the knob map (fm1core.h ABI 4: params, param_epoch, knob_target): what each knob sets on the screen showing
 * now, with its range, so a host can show it as a value (FM1Player on Zynthian: an absolute controller, a MIDI knob
 * with its LED ring). It follows ui_poll (vz_ui.h): a knob that sets a value there is that value here; a knob that
 * navigates (the function, the voice list, a WRITE toggle) is -1 (the host turns it as before).
 * The entries are knob targets only (FM1P_HIDDEN); their ranges and names are rewritten for the screen at each
 * param_epoch(), which moves when what any knob sets has changed. get / set run on the clock's thread, between
 * device milliseconds (outside the firmware's main loop), and do what the knob would. */
enum { VK_CUR, VK_PRM, VK_PRM1, VK_PRM2, VK_PRM3, VK_MOD, VK_PART, VK_COMBI, VK_CH, VK_POLY, VK_LEVEL, VK_WNUM, VK_CDEST,
       VK_VOICE, VK_N };
static prm_t vk_p[32];
static char vk_prm_name[4][24];
static uint32_t vk_menu(void)                  /* the menu's parameters (as ui_poll's), their count; 0: none */
{
    if (ui.page != PG_MENU || !fn_ok(ui.menu, ui.fn[ui.menu]))
        return 0;
    return fn_params(vk_p);
}
static uint32_t vk_cur(uint32_t n) { return ui.cur < n ? ui.cur : n - 1u; }
static prm_t vk_q(uint32_t n) { return vk_p[vk_cur(n)]; }
static int vk_has(uint32_t n, uint32_t k) { return n && vk_cur(n) + k < n; }   /* KNOB k+1 has a parameter */
static int32_t vk_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static uint32_t vk_poly_max(void)              /* POLY: areas 1-4 and 5-8 share 8 notes each */
{
    uint32_t g = ui.part & 4u, sum = 0, i;
    for (i = g; i < g + 4u; i++) if (i != ui.part) sum += sys.area[i].poly;
    return sum > 8u ? 0u : 8u - sum;
}
static int32_t vk_get_cur(void) { return ui.cur; }
static void vk_set_cur(int32_t v)
{
    uint32_t n = vk_menu();
    if (n) { ui.cur = (uint8_t)vk_clamp(v, 0, (int32_t)n - 1); ui.dirty = 1; }
}
static int32_t vk_get_prm_k(uint32_t k)        /* KNOB k+1: the parameter k on from the cursor */
{
    uint32_t n = vk_menu();
    int32_t lo, hi;
    if (!vk_has(n, k)) return 0;
    prm_range(vk_p[vk_cur(n) + k], &lo, &hi);
    return vk_clamp(prm_get(vk_p[vk_cur(n) + k]), lo, hi);   /* (CONT NO. 0 shows as 11, a HARMONIC below the note as 1) */
}
static void vk_set_prm_k(uint32_t k, int32_t v)
{
    uint32_t n = vk_menu();
    int32_t lo, hi;
    if (!vk_has(n, k)) return;
    prm_range(vk_p[vk_cur(n) + k], &lo, &hi);
    prm_set(vk_p[vk_cur(n) + k], vk_clamp(v, lo, hi));
    ui.dirty = 1;
}
static int32_t vk_get_prm(void) { return vk_get_prm_k(0); }
static int32_t vk_get_prm1(void) { return vk_get_prm_k(1); }
static int32_t vk_get_prm2(void) { return vk_get_prm_k(2); }
static int32_t vk_get_prm3(void) { return vk_get_prm_k(3); }
static void vk_set_prm(int32_t v) { vk_set_prm_k(0, v); }
static void vk_set_prm1(int32_t v) { vk_set_prm_k(1, v); }
static void vk_set_prm2(int32_t v) { vk_set_prm_k(2, v); }
static void vk_set_prm3(int32_t v) { vk_set_prm_k(3, v); }
static int32_t vk_get_mod(void) { return ui.mod; }
static void vk_set_mod(int32_t v) { ui.mod = (uint8_t)vk_clamp(v, 0, 7); ui.dirty = 1; }
static int32_t vk_get_part(void) { return ui.part; }
static void vk_set_part(int32_t v) { ui.part = (uint8_t)vk_clamp(v, 0, sys.mode == MODE_MULTI ? 7 : 3); ui.dirty = 1; }
static int32_t vk_get_combi(void) { return sys.combi[0]; }
static void vk_set_combi(int32_t v)
{
    sys.combi[0] = (uint8_t)vk_clamp(v, 0, 8);
    perf_setup(); dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
}
static int32_t vk_get_ch(void) { return sys.area[ui.part & 7u].ch; }
static void vk_set_ch(int32_t v)
{
    vz_area_t *a = &sys.area[ui.part & 7u];
    a->ch = (uint8_t)vk_clamp(v, 0, 15); pc[ui.part & 7u].ch = a->ch;
    dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
}
static int32_t vk_get_poly(void) { return sys.area[ui.part & 7u].poly; }
static void vk_set_poly(int32_t v)
{
    vz_area_t *a = &sys.area[ui.part & 7u];
    a->poly = (uint8_t)vk_clamp(v, 0, (int32_t)vk_poly_max()); pc[ui.part & 7u].poly = a->poly; pc[ui.part & 7u].on = a->poly > 0u;
    dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
}
static int32_t vk_get_level(void) { return sys.area[ui.part & 7u].level; }
static void vk_set_level(int32_t v)
{
    sys.area[ui.part & 7u].level = (uint8_t)vk_clamp(v, 0, 99);
    dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
}
/* MULTI CHANNEL play, KNOB 1: the area's voice, 0..63 INTERNAL, 64..127 CARD (as the area keeps it: bit 6 the card),
 * set as play_select sets it */
static int32_t vk_get_voice(void) { return sys.area[ui.part & 7u].voice & 0x7Fu; }
static void vk_set_voice(int32_t v)
{
    const uint32_t k = ui.part & 7u, vb = (uint32_t)vk_clamp(v, 0, 127);
    if (sys.mode != MODE_MULTI || vb == (sys.area[k].voice & 0x7Fu)) return;
    sys.area[k].voice = (uint8_t)vb;
    all_sound_off();
    work_take(k, vb & 0x40u ? BANK_CARD : BANK_INT, vb & 63u);
    compare = 0;
    patch_decode(k);
    dirty_sys = 1; t_dirty = fm1_ms; ui.dirty = 1;
}
static int32_t vk_get_wnum(void) { return ui.w_num; }
static void vk_set_wnum(int32_t v) { ui.w_num = (uint8_t)vk_clamp(v, 0, 63); ui.dirty = 1; }
static int32_t vk_get_cdest(void) { return ui.c_dest; }
static void vk_set_cdest(int32_t v) { ui.c_dest = (uint8_t)vk_clamp(v, 0, 8); ui.dirty = 1; }

/* text(): each value as the LCD shows it (vz_ui.h's prm_text, draw_play, draw_page), for a host that shows the knob's
 * values (FM1Player: the controller's labels). Into a buffer of the LCD's width, then cut to n. */
static void vk_out(const char *s, char *b, uint32_t n)
{
    uint32_t i = 0;
    while (*s == ' ') s++;                      /* (put_u pads to its digits with spaces) */
    if (!n) return;
    for (; s[i] && i + 1u < n; i++) b[i] = s[i];
    b[i] = 0;
}
static void vk_t_cur(int32_t v, char *b, uint32_t n)        /* the parameter at that cursor position: its label */
{
    char s[40] = "";
    uint32_t c = vk_menu();
    if (c && v >= 0 && (uint32_t)v < c) prm_label(vk_p[v], s);
    vk_out(s, b, n);
}
static void vk_t_prm_k(uint32_t k, int32_t v, char *b, uint32_t n)
{
    char s[40] = "";
    uint32_t c = vk_menu();
    if (vk_has(c, k)) prm_text(vk_p[vk_cur(c) + k], v, s);
    vk_out(s, b, n);
}
static void vk_t_prm(int32_t v, char *b, uint32_t n) { vk_t_prm_k(0, v, b, n); }
static void vk_t_prm1(int32_t v, char *b, uint32_t n) { vk_t_prm_k(1, v, b, n); }
static void vk_t_prm2(int32_t v, char *b, uint32_t n) { vk_t_prm_k(2, v, b, n); }
static void vk_t_prm3(int32_t v, char *b, uint32_t n) { vk_t_prm_k(3, v, b, n); }
static void vk_t_mod(int32_t v, char *b, uint32_t n) { char s[4] = {'M', (char)('1' + (v & 7)), 0}; vk_out(s, b, n); }
static void vk_t_part(int32_t v, char *b, uint32_t n)
{
    char s[12], *q = put(s, sys.mode == MODE_MULTI ? "AREA " : "PATCH ");
    *q++ = (char)('1' + (v & 7)); *q = 0;
    vk_out(s, b, n);
}
static void vk_t_combi(int32_t v, char *b, uint32_t n) { vk_out(KA[v >= 0 && v <= 8 ? v : 0].name, b, n); }
static void vk_t_num1(int32_t v, char *b, uint32_t n) { char s[8]; put_u(s, (uint32_t)(v + 1), 2); vk_out(s, b, n); }
static void vk_t_num(int32_t v, char *b, uint32_t n) { char s[8]; put_u(s, (uint32_t)(v < 0 ? 0 : v), 2); vk_out(s, b, n); }
static void vk_t_wnum(int32_t v, char *b, uint32_t n) { char s[16]; put_voice(s, ui.w_bank, (uint32_t)v & 63u); vk_out(s, b, n); }
static void vk_t_voice(int32_t v, char *b, uint32_t n)        /* "INT A-1 IPD GRAND" */
{
    char s[40], *q;
    const uint32_t bank = v & 0x40 ? BANK_CARD : BANK_INT;
    q = put_voice(s, bank, (uint32_t)v & 63u);
    *q++ = ' ';
    name12(q, bank_voice(bank, (uint32_t)v & 63u) + 322);
    for (q += 12; q > s && q[-1] == ' '; q--) *q = 0;
    *q = 0;
    vk_out(s, b, n);
}
static void vk_t_cdest(int32_t v, char *b, uint32_t n)
{
    char s[12] = {'M', (char)('1' + (v & 7)), 0};
    vk_out(v >= 8 ? "INITIALIZE" : s, b, n);
}

#define VK(nm, lo, hi, g, st, tx) {.name = nm, .min = lo, .max = hi, .def = lo, .unit = "", .get = g, .set = st, \
                                   .text = tx, .flags = FM1P_HIDDEN}
fm1param_t fm1core_vz_params[VK_N] = {
    VK("Cursor", 0, 0, vk_get_cur, vk_set_cur, vk_t_cur), VK("Value", 0, 0, vk_get_prm, vk_set_prm, vk_t_prm),
    VK("Value 2", 0, 0, vk_get_prm1, vk_set_prm1, vk_t_prm1), VK("Value 3", 0, 0, vk_get_prm2, vk_set_prm2, vk_t_prm2),
    VK("Value 4", 0, 0, vk_get_prm3, vk_set_prm3, vk_t_prm3),
    VK("Module", 0, 7, vk_get_mod, vk_set_mod, vk_t_mod), VK("Part", 0, 3, vk_get_part, vk_set_part, vk_t_part),
    VK("Combination", 0, 8, vk_get_combi, vk_set_combi, vk_t_combi),
    VK("MIDI Ch", 0, 15, vk_get_ch, vk_set_ch, vk_t_num1),
    VK("Poly", 0, 8, vk_get_poly, vk_set_poly, vk_t_num), VK("Level", 0, 99, vk_get_level, vk_set_level, vk_t_num),
    VK("Write To", 0, 63, vk_get_wnum, vk_set_wnum, vk_t_wnum), VK("Copy To", 0, 8, vk_get_cdest, vk_set_cdest, vk_t_cdest),
    VK("Voice", 0, 127, vk_get_voice, vk_set_voice, vk_t_voice),
};
const uint32_t fm1core_vz_nparams = VK_N;

uint32_t fm1core_vz_param_epoch(void)
{
    static uint32_t epoch = 1, sig_last;
    static const char *const DEF[4] = {"Value", "Value 2", "Value 3", "Value 4"};
    uint32_t n = vk_menu(), sig, k, rs = 0;
    int32_t lo = 0, hi = 0;
    for (k = 0; k < 4u; k++) {                  /* KNOB 1..4: the cursor's parameter and the three after it */
        int32_t l = 0, h = 0;
        if (vk_has(n, k)) {
            prm_range(vk_p[vk_cur(n) + k], &l, &h);
            prm_label(vk_p[vk_cur(n) + k], vk_prm_name[k]);
        }
        fm1core_vz_params[VK_PRM + k].min = l;
        fm1core_vz_params[VK_PRM + k].max = h;
        fm1core_vz_params[VK_PRM + k].name = vk_has(n, k) ? vk_prm_name[k] : DEF[k];
        rs = rs * 31u + (uint32_t)(l + 128) * 257u + (uint32_t)h + (vk_has(n, k) ? vk_p[vk_cur(n) + k].kind : 0u);
        if (!k) { lo = l; hi = h; }
    }
    fm1core_vz_params[VK_CUR].max = n ? (int32_t)n - 1 : 0;
    fm1core_vz_params[VK_PART].max = sys.mode == MODE_MULTI ? 7 : 3;
    fm1core_vz_params[VK_POLY].max = (int32_t)vk_poly_max();
    sig = ui.page | ui.menu << 3 | (uint32_t)ui.fn[ui.menu & 3u] << 5 | (uint32_t)sys.mode << 10 | ui.cur << 12 | (ui.part & 7u) << 17
        | (ui.mod & 7u) << 20 | n << 23;
    sig ^= (uint32_t)(lo + 128) << 1 ^ (uint32_t)hi << 9 ^ (uint32_t)vk_poly_max() << 27 ^ rs * 2654435761u;
    if (sig != sig_last) { sig_last = sig; epoch++; }
    return epoch;
}

int32_t fm1core_vz_knob_target(int role)
{
    const uint32_t m = sys.mode;
    uint32_t n;
    int32_t lo, hi;
    switch (ui.page) {
    case PG_PLAY:
        if (m == MODE_COMBI) return role == FM1P_E_ALGO ? VK_COMBI : role == FM1P_E_SELECT ? VK_PART : -1;
        if (m == MODE_MULTI) return role == FM1P_E_SELECT ? VK_PART : role == FM1P_E_K1 ? VK_VOICE : role == FM1P_E_K2 ? VK_CH
                                    : role == FM1P_E_K3 ? VK_POLY : role == FM1P_E_K4 ? VK_LEVEL : -1;
        return -1;
    case PG_WRITE:
        return role == FM1P_E_PRESETS || role == FM1P_E_K1 ? VK_WNUM : -1;
    case PG_COPY:
        return role == FM1P_E_K2 ? VK_CDEST : -1;
    case PG_MENU:
        if (role == FM1P_E_PRESETS) return ui.menu == 1u ? VK_MOD : ui.menu == 2u && (m == MODE_COMBI || m == MODE_MULTI) ? VK_PART : -1;
        if (!(n = vk_menu())) return -1;
        if (role == FM1P_E_SELECT) return n > 1u ? VK_CUR : -1;
        if (role >= FM1P_E_K1 && role <= FM1P_E_K4) {   /* the cursor's parameter and the three after it */
            const uint32_t k = (uint32_t)(role - FM1P_E_K1);
            if (!vk_has(n, k)) return -1;
            prm_range(vk_p[vk_cur(n) + k], &lo, &hi);
            return hi > lo ? VK_PRM + (int32_t)k : -1;
        }
        return -1;
    default:
        return -1;
    }
}

#include "dinghy_glue.h"
