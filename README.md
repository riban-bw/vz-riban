# VZ-riban for the M-VAVE FM-1

**A Casio VZ-1 / VZ-10M compatible synthesizer as firmware for the M-VAVE FM-1:** iPD synthesis with 8 modules
in 4 lines, 16 voices, the VZ-1's memories, modes and menus, and its MIDI implementation and System Exclusive, so
VZ voice and operation dumps load as they are.

* **The sound:** SINE, SAW1..5, NOISE1/2 in MIX, RING and PHASE lines with EXT PHASE between them; 8-step
  envelopes with sustain and end for each module and the pitch; key follow, velocity curves, vibrato and tremolo
  (MULTI or shared), octave, A4 = 442 Hz.
* **The memories:** PRESET (ROM), INTERNAL and CARD, each 64 voices + 64 operations, kept in the FM-1's flash.
* **The modes:** NORMAL, COMBINATION (4 patches by key assign: split, layer, velocity split, positional
  crossfade, delay trigger), OPERATION MEMORY, MULTI CHANNEL (8 areas).
* **The menus:** MENU 1 00-18, MENU 2 00-18, MENU 3 00-07, with the graphic display, COPY / INITIALIZE,
  COMPARE/RECALL, WRITE, memory protect, SYSTEM ALL INITIALIZE.
* **Sequencer (FM-1 only, not on the VZ-1):** 8 patterns of 64 steps, chords, step entry and live record, its own
  tempo or a MIDI clock ([docs/PANEL.md](docs/PANEL.md#the-sequencer-fm-1-only)).
* **MIDI:** USB and the TRS jack; notes, program change (0-127 / 0-63), pitch bend, after touch, wheels and foot
  VR by controller, sustain, portamento, volume, local control; voice, operation and memory dumps in and out.

How the FM-1's buttons stand in for the VZ-1's: **[docs/PANEL.md](docs/PANEL.md)**. The data formats:
[docs/VZ1-DATA.md](docs/VZ1-DATA.md). What is still a guess: [docs/VZ1-CALIBRATION.md](docs/VZ1-CALIBRATION.md).

```
firmware/src/vz1.c         the app: modes, parts, note handling, MIDI, saving
firmware/src/vz_engine.h   the iPD engine (integer only: the chip has no FPU)
firmware/src/vz_ui.h       the panel: MENU 1/2/3, the LCD, graphic editing, WRITE / COPY
firmware/src/vz_seq.h      the FM-1's step sequencer
firmware/src/vz_store.h    memories and system settings in flash
firmware/src/vz_sysex.h    Casio's System Exclusive
tools/gen_vz_tables.py     waves, pitch, rates, curves -> firmware/gen/vz_tables.h
tools/syx2bank.py          a VZ .syx dump -> a built-in bank (firmware/gen/vz_bank_*.h)
tools/voices/              128 original voices -> assets/banks/VZ-riban-*.syx (docs/VOICES.md)
fm1core/                   VZ-riban as an FM1VST core (tools/build_fm1core.sh -> build/VZ-riban.fm1core)
lv2/                       VZ-riban as an LV2 instrument, with DPF (make -C lv2 -> lv2/bin/vz_riban.lv2)
```

## Hear it, build it

To try it on your computer, with no FM-1 and no JieLi tools:

```sh
tests/run_host.sh tests/scripts/vz1.txt    # build/host/vz1.wav and the screens as PNG
VZ_ONLY=1 sh tests/run_tests.sh            # the engine, all 64 presets rendered, the panel, a bank by SysEx
```

### Build the firmware

You need Python 3 with Pillow, git, curl, JieLi's compiler (the toolchain) and JieLi's AC79 SDK. The compiler runs
only on x86-64; how it is run depends on your computer.

**1. Get the toolchain and the SDK** (all systems, once):

```sh
tools/get_toolchain.sh                     # to ~/.jieli/toolchain
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 \
    https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
```

If you keep them elsewhere, set `JIELI_TOOLCHAIN` and `AC79_SDK`.

**2. Build**, using the section for your computer. All of them write `build/vz-riban.fwsc`.

**Linux, x86-64:**

```sh
./build.sh
```

**macOS:** install Docker, start it, then run `./build.sh`. It runs the compiler in a `linux/amd64` container.

**ChromeOS (Crostini) on ARM64:** Docker cannot run x86-64 programs here (`exec format error`, and `binfmt_misc`
cannot be mounted), so use QEMU directly. Set up once, on Debian:

```sh
sudo dpkg --add-architecture amd64
sudo apt update
sudo apt install qemu-user-static libc6:amd64 libstdc++6:amd64 zlib1g:amd64 python3-pil
```

Then build with this instead of `./build.sh`:

```sh
sh tools/build_qemu.sh
```

**Other ARM64 Linux** (not tried): `tools/build_qemu.sh` as above should work. Or use `./build.sh` with Docker, after
enabling x86-64 emulation (needed again after a restart):

```sh
docker run --privileged --rm tonistiigi/binfmt --install amd64
```

### Install it

**From a browser, with [M-Flasher for the web](https://jvitkauskas.github.io/m-apps/flasher/web/).** This works on an
FM-1 with [m-bootloader](https://github.com/jvitkauskas/m-bootloader), including from a Chromebook. The web version
is an experimental beta and needs a browser with Web MIDI, such as Chrome.

1. Hold **PLAY** while switching the FM-1 on, and choose **MIDI MODE** in the recovery menu.
2. Connect it by USB, open the page in Chrome and allow MIDI access.
3. Choose `build/vz-riban.fwsc` and install. Keep the tab in front, and wait until the FM-1 has finished too.

On a Chromebook, close Linux apps that may be using the FM-1. The built file is under **Linux files** in the Files app.

**From the command line**, on a system that sees the FM-1's USB MIDI port:

```sh
pip3 install mido python-rtmidi            # once
python3 tools/fm1_install.py build/vz-riban.fwsc
```

Crostini does not pass MIDI devices through to Linux, so use the browser there.

**On Zynthian (or in FM1VST):** `tools/build_fm1core.sh` builds `build/VZ-riban.fm1core`, a core module (ABI 6)
for FM1Player, the Zynthian FM-1 instrument: [docs/FM1CORE.md](docs/FM1CORE.md).

**As an LV2 plugin (zynthian, Ardour, Carla...):** `make -C lv2` builds `lv2/bin/vz_riban.lv2`, the same engine
with a native GUI, a zynthian widget and the 128 voices as presets. Optional: the firmware never needs it, and it
fetches DPF itself: [lv2/README.md](lv2/README.md).

**New voices:** 128 original voices in 16 styled banks, free to share with the firmware:
[docs/VOICES.md](docs/VOICES.md).

**Edit voices on a computer:** [VZ Editor](https://github.com/riban-bw/vz-editor), a VZ-1 voice and operation editor
in one web page, over MIDI SysEx. [Open it online](https://riban-bw.github.io/vz-editor/) in Chrome, Edge or Opera.

If an installed build will not start, hold **OCT-** while switching on: the USB
rescue, from which any firmware can be installed again. Installing firmware is at your own risk.

Built on [Dinghy](docs/DINGHY.md) (zvenson), Felucca (Leo Kuroshita, Hügelton Instruments) and their platform;
GPL-3.0-only. See [LICENSING.md](LICENSING.md).

Casio, VZ-1, VZ-8 and VZ-10 are registered trademarks of Casio Electronics Co Ltd.
VZ-riban is an independent synthesizer compatible with them, not a Casio product and not made or endorsed by Casio.
