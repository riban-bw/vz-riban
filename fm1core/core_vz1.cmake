# SPDX-License-Identifier: GPL-3.0-only
# The VZ-1 (this repository) as an FM1VST core: FM1VST's Dinghy family glue (core-glue/dinghy/) over this tree, on
# Dinghy's own fake FM-1 tests/host.c in its DINGHY_CORE mode (fm1core/core_vz1.c). The generated headers in
# firmware/gen are committed (NO_GEN). Built by tools/build_fm1core.sh (VZ1_SRC: this tree).
include(${CMAKE_SOURCE_DIR}/core-glue/dinghy/dinghy.cmake)
fm1_add_core(VZ-1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${VZ1_SRC}
             UNIT core_vz1.c DESC core_vz1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "VZ-1 for the M-VAVE FM-1, an independent emulation of the Casio VZ-1 / VZ-10M (Casio, VZ-1 and VZ-10M are Casio's trademarks), GPL-3.0-only. On Dinghy by zvenson (Felucca by Leo Kuroshita, Hügelton Instruments, with SLOOP's changes by isod89). The built-in voice banks are the VZ-riban voices, made for it (GPL-3.0-only). The screen's font: Terminus Font (Dimitar Toshkov Zhekov), SIL OFL 1.1."
             NO_GEN VERSION ${VZ1_VERSION} DEFINES VZ1_REPO="${VZ1_REPO}"
             INCLUDES ${VZ1_SRC}/firmware/gen ${VZ1_SRC}/firmware/hal ${CMAKE_SOURCE_DIR}/core-glue/dinghy)
dinghy_core(VZ-1 core_vz1.c)
