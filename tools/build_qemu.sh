#!/bin/sh
# ai_comment: SPDX-License-Identifier: GPL-3.0-only
# ai_comment: Build VZ-riban on ARM64 Linux without Docker or binfmt_misc (e.g. ChromeOS Crostini): see README.md.
# ai_comment:   sh tools/build_qemu.sh [--release X.Y]
# ai_comment: JieLi's x86-64 tools are run by calling qemu-x86_64 ourselves.
set -e
REAL="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
QEMU="${QEMU:-$(command -v qemu-x86_64-static || command -v qemu-x86_64 || true)}"
[ -n "$QEMU" ] || { echo "no qemu-x86_64: sudo apt install qemu-user-static"; exit 1; }
cd "$(dirname "$0")/.."
[ -f "$SDK/cpu/wl82/tools/uboot.boot" ] || { echo "no JieLi AC79 SDK in $SDK (see README.md)"; exit 1; }
[ -x "$REAL/pi32v2/bin/clang" ] || { echo "no toolchain in $REAL (tools/get_toolchain.sh)"; exit 1; }

# ai_comment: a stand-in toolchain whose tools are small scripts that start the real ones under QEMU
W="$HOME/.jieli/qemu-toolchain"
mkdir -p "$W/pi32v2/bin" "$W/common/bin"
for t in pi32v2/bin/ld common/bin/objcopy common/bin/objdump; do
    printf '#!/bin/sh\nexec "%s" "%s" "$@"\n' "$QEMU" "$REAL/$t" > "$W/$t"
done
# ai_comment: clang starts further copies of itself, which would fail without binfmt_misc:
# ai_comment: ask it for those commands (-###) and run each one under QEMU here
cat > "$W/pi32v2/bin/clang" <<WRAP
#!/bin/sh
out=\$("$QEMU" "$REAL/pi32v2/bin/clang" -### "\$@" 2>&1) || { printf '%s\n' "\$out" >&2; exit 1; }
cmds=\$(printf '%s\n' "\$out" | grep '^ "') || { printf '%s\n' "\$out" >&2; exit 1; }
printf '%s\n' "\$cmds" | while IFS= read -r c; do eval "\"$QEMU\" \$c" || exit 1; done
WRAP
chmod +x "$W"/pi32v2/bin/* "$W"/common/bin/*

JIELI_DOCKER=0 JIELI_TOOLCHAIN="$W" AC79_SDK="$SDK" exec python3 tools/build.py "$@"
