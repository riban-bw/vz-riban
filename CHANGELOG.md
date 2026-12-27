# Changelog

Every VZ-riban release. The FM-1 packages (`.fwsc`), the FM1VST / FM1Player cores (`VZ-riban.fm1core`, x86-64 and arm64) and,
from 0.2, the LV2 plugin (`vz_riban-lv2-<arch>.tar.gz`) are
on the GitHub releases page, made by `.github/workflows/build.yml` from a tag `vX.Y`. The release notes are the section
below whose heading is the version. Identity: FM-1_95Y for release 0.Y. Dinghy's own history, which this is built on:
[docs/DINGHY-CHANGELOG.md](docs/DINGHY-CHANGELOG.md).

## Unreleased

- A step sequencer on the FM-1: 8 saved patterns of up to 64 steps and 8 notes a step, step entry, live record, MIDI
  clock sync. PLAY / REC in PLAY mode, HOME again for its page (docs/PANEL.md). Not in the SMK-37, FM1VST or LV2
  builds.
- An envelope edited while a note sounds now follows the new shape. Before, a note held at its sustain or at the
  end kept the old level until it ended (and an envelope whose end is not 0 holds it for ever, released or not), so
  setting the end to 0 did not silence it. Now it moves from where it is to the new level at the step's rate, or on
  to a later end step. Unedited voices sound exactly as before.
- Renamed VZ-riban (it was VZ-1): the packages `vz-riban*.fwsc`, the core `VZ-riban.fm1core` (core id
  `VZ-riban`, so FM1Player keeps its flash in `~/.fm1player/VZ-riban/`), and the name on the screens.
- 128 original voices in two memories, `assets/banks/VZ-riban-1.syx` and `-2.syx`: 16 banks of 8 (pianos,
  organs, strings, brass, woodwinds, plucked, mallets, bells, bass, synth bass, leads, pads, ethereal, choir,
  percussion, effects). GPL like the rest; made and checked by `tools/voices/` (docs/VOICES.md).
- The built-in PRESET and CARD banks are now these voices (with INIT operations) instead of Casio's ROM card voices,
  which are no longer in the repository.
- Tremolo was about 6 times too shallow: at depth 99 and AMP SENS 7 it now dips about 18 dB, as intended, not 2.8.
- A module's phase now runs on while it is silent, as the VZ's counters do. Before, a modulator and its carrier
  that became audible at different times kept the phase offset between them, so the same voice could sound different
  from one note to the next, and a module's level did not scale its output exactly.
- `tools/syx2bank.py` takes a memory of voices alone (its operations become INIT).
- VZ-riban as an LV2 instrument (`lv2/`, an optional build with DPF, which it fetches): the firmware's engine with
  51 controls, the whole voice kept as state, the 128 voices as presets in 16 banks, VZ-1 voice dumps by SysEx, a
  native GUI and a zynthian widget. Built and tested by CI for x86-64 and arm64 (`vz_riban-lv2-<arch>.tar.gz` in
  the releases and a rolling `latest` prerelease).

## 0.1

The first release: a Casio VZ-1 / VZ-10M compatible synthesizer on the M-VAVE FM-1.

- iPD synthesis: 8 modules in 4 lines (MIX, RING, PHASE, EXT PHASE), SINE, SAW1..5, NOISE1/2, 16 voices.
- The PRESET, INTERNAL and CARD memories, NORMAL, COMBINATION, OPERATION MEMORY and MULTI CHANNEL modes, MENU 1, 2
  and 3 (docs/PANEL.md).
- Casio's MIDI implementation and System Exclusive: voices, operations and whole memories in and out.
- As an FM1VST core for FM1Player on Zynthian (docs/FM1CORE.md).
- Still estimates: the calibration in docs/VZ1-CALIBRATION.md.
