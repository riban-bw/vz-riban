#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build VZ-riban as an FM1VST core module, build/VZ-riban.fm1core (core ABI 6; hosts that load ABI 5..6 take it): for
# FM1VST and for FM1Player, the Zynthian LV2 instrument (copy it into FM1Player's cores/ and rebuild its bundle, or
# into an installed fm1player.lv2/cores/ ... see docs/FM1CORE.md).
#
#   tools/build_fm1core.sh
#   FM1VST_SRC=/path/to/FM1VST tools/build_fm1core.sh     an FM1VST checkout to use (else one is cloned into build/)
#   VZ1_REPO=https://... VZ1_VERSION=0.1 tools/build_fm1core.sh   what the descriptor says about the source
#
# FM1VST's own build is macOS-only; like FM1Player's build_cores.sh this uses its core recipe machinery
# (cmake/FM1Cores.cmake, core-glue/) on a copy, with a linker version script for the one exported symbol and a no-op
# os/lock.h (a core runs on one thread). Needs: git cmake build-essential. Linux (x86-64 or arm64: a Raspberry Pi).
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
BLD=$HERE/build/fm1core
FM1VST_COMMIT=177e27a7643284833f06b37435faf7a611ecf065   # the FM1VST commit this was tested against (core ABI 6)
SRC=${FM1VST_SRC:-$HERE/build/FM1VST}
if [ ! -f "$SRC/core-api/fm1core.h" ]; then
    mkdir -p "$SRC"; git -C "$SRC" init -q; git -C "$SRC" remote add origin https://github.com/Quixotic7/FM1VST
    git -C "$SRC" fetch -q --depth 1 origin "$FM1VST_COMMIT"; git -C "$SRC" checkout -q -f FETCH_HEAD
fi
ABI=$(sed -n 's/^#define FM1CORE_ABI \([0-9]*\)u.*/\1/p' "$SRC/core-api/fm1core.h")
case "$ABI" in 5|6) ;; *) echo "FM1VST in $SRC has core ABI '$ABI': this needs 5 or 6"; exit 1 ;; esac
[ -f "$SRC/core-glue/dinghy/dinghy_glue.h" ] || { echo "no Dinghy glue in $SRC/core-glue/dinghy"; exit 1; }

rm -rf "$BLD"; mkdir -p "$BLD/shim/os"
for d in core-glue core-api engine tests; do if [ -e "$SRC/$d" ]; then ln -s "$SRC/$d" "$BLD/$d"; fi; done
cp -r "$SRC/cmake" "$BLD/cmake"
printf '{ global: fm1core_get; local: *; };\n' > "$BLD/fm1core.map"
cat > "$BLD/shim/os/lock.h" <<'EOT'
/* SPDX-License-Identifier: GPL-3.0-only: <os/lock.h> for Linux: a core runs on one thread (fm1core.h), nothing to exclude */
#pragma once
typedef int os_unfair_lock;
#define OS_UNFAIR_LOCK_INIT 0
static inline void os_unfair_lock_lock(os_unfair_lock *l) { (void)l; }
static inline void os_unfair_lock_unlock(os_unfair_lock *l) { (void)l; }
static inline _Bool os_unfair_lock_trylock(os_unfair_lock *l) { (void)l; return 1; }
EOT
python3 - "$BLD/cmake/FM1Cores.cmake" <<'EOT'
import sys
p = sys.argv[1]; s = open(p).read()
old = '    target_link_options(${id}_core PRIVATE -Wl,-exported_symbol,_fm1core_get)'
new = ('    if(APPLE)\n        target_link_options(${id}_core PRIVATE -Wl,-exported_symbol,_fm1core_get)\n'
       '    else()\n        target_link_options(${id}_core PRIVATE -Wl,--version-script=${FM1_CORE_MAP})\n    endif()')
if old in s:
    s = s.replace(old, new)
elif '--version-script' not in s:
    sys.exit("FM1Cores.cmake changed upstream: the link line was not found")
open(p, "w").write(s)
EOT
cat > "$BLD/CMakeLists.txt" <<'EOT'
cmake_minimum_required(VERSION 3.22)
project(VZ1Core C CXX)
find_library(MATH_LIB m)
option(FM1_PUBLIC_BUILD "" OFF)
set(FM1_CORE_MAP ${CMAKE_SOURCE_DIR}/fm1core.map)
include(cmake/FM1Cores.cmake)
include(${VZ1_SRC}/fm1core/core_vz1.cmake)
EOT
cmake -S "$BLD" -B "$BLD/b" -DCMAKE_BUILD_TYPE=Release -DVZ1_SRC="$HERE" -DVZ1_VERSION="${VZ1_VERSION:-0.1}" \
      -DVZ1_REPO="${VZ1_REPO:-vz-1}" "-DCMAKE_C_FLAGS=-I$BLD/shim -D_DEFAULT_SOURCE" "-DCMAKE_CXX_FLAGS=-I$BLD/shim" >/dev/null
cmake --build "$BLD/b" --target VZ-riban_core -j"$(nproc)"
cp "$BLD/b/cores/VZ-riban.fm1core" "$HERE/build/VZ-riban.fm1core"
echo "core (ABI $ABI) -> $HERE/build/VZ-riban.fm1core"
