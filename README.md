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

```sh
tests/run_host.sh tests/scripts/vz1.txt    # on this computer: build/host/vz1.wav and the screens as PNG
VZ_ONLY=1 sh tests/run_tests.sh            # the engine, all 64 presets rendered, the panel, a bank by SysEx
tools/get_toolchain.sh                     # JieLi's toolchain (Linux x86-64; on macOS the build uses Docker)
./build.sh                                 # -> build/vz-riban.fwsc
python3 tools/fm1_install.py build/vz-riban.fwsc
```

**On Zynthian (or in FM1VST):** `tools/build_fm1core.sh` builds `build/VZ-riban.fm1core`, a core module (ABI 6)
for FM1Player, the Zynthian FM-1 instrument: [docs/FM1CORE.md](docs/FM1CORE.md).

**As an LV2 plugin (zynthian, Ardour, Carla...):** `make -C lv2` builds `lv2/bin/vz_riban.lv2`, the same engine
with a native GUI, a zynthian widget and the 128 voices as presets. Optional: the firmware never needs it, and it
fetches DPF itself: [lv2/README.md](lv2/README.md).

**New voices:** 128 original voices in 16 styled banks, free to share with the firmware:
[docs/VOICES.md](docs/VOICES.md).

**Edit voices on a computer:** [VZ Editor](https://github.com/riban-bw/vz-editor), a VZ-1 voice and operation editor
in one web page, over MIDI SysEx. [Open it online](https://riban-bw.github.io/vz-editor/) in Chrome, Edge or Opera.

The device build needs the JieLi toolchain and the AC79 SDK (tag `AC79NN_SDK_V1.2.1_2023-12-13`) as
[docs/DINGHY.md](docs/DINGHY.md) describes. If a build will not start, hold **OCT-** while switching on: the USB
rescue, from which any firmware can be installed again. Installing firmware is at your own risk.

Built on [Dinghy](docs/DINGHY.md) (zvenson), Felucca (Leo Kuroshita, Hügelton Instruments) and their platform;
GPL-3.0-only. See [LICENSING.md](LICENSING.md).

Casio, VZ-1, VZ-8 and VZ-10 are registered trademarks of Casio Electronics Co Ltd.
VZ-riban is an independent synthesizer compatible with them, not a Casio product and not made or endorsed by Casio.

