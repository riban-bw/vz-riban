/* SPDX-License-Identifier: GPL-3.0-only */
/* The VZ-riban core's descriptor: the Dinghy family's (dinghy_desc.h), with changes made before the host first asks
 * for it: the buttons carry the VZ-1 names they stand for (docs/PANEL.md), midi_in passes SysEx to the firmware's
 * own byte stream (core_vz1.c fm1core_vz_sysex_in: the VZ-1's dumps are longer than the glue's frames), and the knob
 * map (core_vz1.c: params, param_epoch, knob_target) says what each knob sets on the screen showing now. */
#define FM1CORE_DG_NAME "VZ-riban"
#ifndef VZ1_REPO
#define VZ1_REPO "vz-1"                        /* (tools/build_fm1core.sh: VZ1_REPO, the repository it is published at) */
#endif
#define FM1CORE_DG_REPO VZ1_REPO
#include "dinghy_desc.h"

int fm1core_vz_sysex_in(uint32_t pkt);
/* the knob map (core_vz1.c) */
extern fm1param_t fm1core_vz_params[];
extern const uint32_t fm1core_vz_nparams;
uint32_t fm1core_vz_param_epoch(void);
int32_t fm1core_vz_knob_target(int role);

static int fm1core_vz_midi_in(uint32_t pkt)
{
    const int r = fm1core_vz_sysex_in(pkt);
    return r >= 0 ? r : fm1core_dg_midi_in(pkt);
}

__attribute__((constructor)) static void fm1core_vz_desc(void)
{
    /* FM1P_B_* order: FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+ */
    static const char *const NAMES[FM1P_NB] = {"MENU 2", "MODE", "DISPLAY", "MOD ON", "MENU 1", "MENU 3", "PLAY",
                                               "WRITE", "INT/SUS", "CARD/END", "YES", "NO", "OCT-", "OCT+"};
    unsigned i;
    for (i = 0; i < FM1P_NB; i++)
        CORE.button_names[i] = NAMES[i];
    CORE.midi_in = fm1core_vz_midi_in;
    CORE.params = fm1core_vz_params;           /* what each knob sets on the screen showing now (core_vz1.c) */
    CORE.nparams = fm1core_vz_nparams;
    CORE.param_epoch = fm1core_vz_param_epoch;
    CORE.knob_target = fm1core_vz_knob_target;
}
