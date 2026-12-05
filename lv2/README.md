# VZ-riban LV2

The VZ-riban synthesizer as an LV2 instrument: the firmware's own engine (`firmware/src/vz_engine.h`), a Casio VZ-1 /
VZ-10M compatible iPD synthesizer, playing one VZ voice with 16 notes. Built with [DPF](https://github.com/DISTRHO/DPF),
with a native GUI that works as the VZ-1's panel (X11, Cairo: an LCD, MODE, MENU 1 / 2, DISPLAY, the module keys) and a [zynthian](https://zynthian.org) widget (`zyngui:widget`) in the same bundle.

- URI `urn:riban:vz-riban` · symbol `vz_riban` · GPL-3.0-only (as the repository)
- Mono out, MIDI in: notes, sustain, pitch bend, channel after touch, all notes off, and VZ-1 voice and operation
  dumps (SysEx), as [VZ Editor](https://riban-bw.github.io/vz-editor/) sends them
- The VZ-1's four modes (the Mode page): NORMAL, COMBINATION (up to 4 voices split or layered by the key assign),
  OPERATION MEMORY (an operation as a VZ-1 or VZ Editor sends it) and MULTI CHANNEL (8 parts on their own MIDI
  channels); the parts' voices come from the 128 VZ-riban voices
- 119 controls in 31 pages (Mode, 4-way split, Voice, Lines, Ext phase, Module, Detune, Envelope, Env 1-2 .. 7-8,
  Key follow 1-2 .. 5-6, Velocity, Rate key follow 1-2 .. 5-6, Vibrato, Tremolo, After touch 1..2, Part 1..8); the
  whole voice is the plugin's state, so presets and snapshots keep everything
- A module editor: Module selects M1 .. M8 or PITCH, and the pages after it edit that module: level, wave, detune,
  the 8-step envelope, key follow, velocity. On zynthian the knobs follow the module selected (dynamic range
  controllers: its values and ranges, a preset or a SysEx dump included); other hosts get a nudge (+1 / -1)
- Presets: the 128 VZ-riban voices (`assets/banks/`), in 16 banks of 8, a style a bank
- At 44.1 kHz the sound is the FM-1's, sample for sample; at other rates the engine runs at 44.1 kHz and is resampled

What it does and why, in detail: [SPEC.md](SPEC.md).

## Build

An optional part of this repository: the FM-1 firmware never needs it. DPF is not a submodule: the first `make`
clones it, at the commit pinned in `Makefile` (`DPF_COMMIT`), into `lv2/dpf/` (ignored by git).

```sh
make -C lv2 -j4         # -> lv2/bin/vz_riban.lv2 (clones DPF the first time)
make -C lv2 test        # the offline tests (below)
make -C lv2 install     # PREFIX=/usr/local (LV2_DIR=$PREFIX/lib/lv2)
make -C lv2 dpf-update  # after changing DPF_COMMIT: clone DPF again
```

Build dependencies: build-essential, pkg-config, git, python3, libcairo2-dev, libx11-dev, libxext-dev,
libxrandr-dev, libxcursor-dev, libgl-dev; for the tests liblilv-dev and lv2-dev. DPF writes the TTL by running the
plugin, so build on the target architecture (no cross-compiling).

## Tests

`tests/run.sh` loads the built bundle in a small offline LV2 host (`tests/lv2_test.cpp`, lilv): no audio system.
It plays the plugin against the firmware's engine (`tools/voices/render.c`):

- at 44.1 kHz, INIT and the voices of `VZ-riban-1.syx` sent as voice dumps are the firmware's samples, bit for bit
  (voices with a shared LFO: close; the FM-1 steps those every 256 samples, the plugin every 16)
- A4 = 442 Hz at 44.1 and 48 kHz, the same level at both
- the controls write the right bytes of the voice; the state saves and restores it; the outputs follow it
- every preset restores its voice exactly; two instances don't share an engine

It also draws the native GUI to `build/tests/gui*.png` and checks what its keys set (`tests/gui_shot.cpp`).

## On zynthian

GitHub Actions (`.github/workflows/build.yml`, job `lv2`) builds the bundle for x86_64 and arm64 in Debian trixie
and runs the tests. The bundles (`vz_riban-lv2-<arch>.tar.gz`) are attached to each `vX.Y` release, and to a rolling
`latest` prerelease from the default branch. By hand:

```sh
tar -xzf vz_riban-lv2-arm64.tar.gz -C /zynthian/zynthian-plugins/lv2
```

then `regenerate_engines_db.sh` and enable VZ-riban in webconf → Engines (new plugins are added disabled).

`package/` is the plugin's entry for the zynthian package catalog
([zynthian-packages](https://github.com/zynthian/zynthian-packages)). The plugin ships in the firmware's releases,
so its version is the release's: release X.Y is `d_version(X, Y, 0)` in `plugins/vz_riban/Plugin.cpp`. After the
CI has built a tag, `tools/package_pr.py vX.Y` checks the release, sets it in `package/` and sends the PR from your
fork (`--dry-run`, `--no-pr`, `--latest-build`, `-h`).

## Layout

| Path | Contents |
|---|---|
| `spec.json`, `SPEC.md` | The ports as data, and the specification |
| `plugins/vz_riban/ParamDefs.hpp` | Controls, outputs and port groups (generated from `spec.json`) |
| `plugins/vz_riban/Plugin.cpp` | DSP: MIDI, state, outputs |
| `plugins/vz_riban/vz_slots.hpp`, `vz_slot.inc` | The firmware's engine, once per instance (8 per host process) |
| `plugins/vz_riban/vz_voice.hpp` | Controls ↔ the voice's bytes, voice dumps |
| `plugins/vz_riban/vz_edit.hpp` | The module editor: what each of its knobs sets (the firmware's MENU 1 fields) |
| `plugins/vz_riban/Resampler.hpp` | 44.1 kHz → the host's rate |
| `plugins/vz_riban/UI.cpp`, `VZView.hpp` | Native GUI |
| `zyngui/` | zynthian widget, help page, `zyngui:widget` declaration, port extras |
| `tools/zyngui_bundle.py`, `tools/gen_presets.py` | Add the widget and the presets to the bundle after DPF writes it |
| `tests/` | Offline tests |
