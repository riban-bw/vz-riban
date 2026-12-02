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
    char v[16] = "";
    if (sys.mode == MODE_NORMAL)
        put_voice(v, work_bank[0], work_num[0]);
    snprintf(buf, n, "%s, %s%s%s", MODE_NAME[sys.mode], ui.page == PG_MENU ? "menu" : "play", v[0] ? ", " : "", v);
}

#include "dinghy_glue.h"
