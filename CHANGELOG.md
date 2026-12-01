# Changelog

Every VZ-1 release. The FM-1 packages (`.fwsc`) and the FM1VST / FM1Player cores (`VZ-1.fm1core`, x86-64 and arm64) are
on the GitHub releases page, made by `.github/workflows/build.yml` from a tag `vX.Y`. The release notes are the section
below whose heading is the version. Identity: FM-1_95Y for release 0.Y. Dinghy's own history, which this is built on:
[docs/DINGHY-CHANGELOG.md](docs/DINGHY-CHANGELOG.md).

## 0.1

The first release: the Casio VZ-1 / VZ-10M on the M-VAVE FM-1.

- iPD synthesis: 8 modules in 4 lines (MIX, RING, PHASE, EXT PHASE), SINE, SAW1..5, NOISE1/2, 16 voices.
- The PRESET, INTERNAL and CARD memories, NORMAL, COMBINATION, OPERATION MEMORY and MULTI CHANNEL modes, MENU 1, 2
  and 3 (docs/PANEL.md).
- Casio's MIDI implementation and System Exclusive: voices, operations and whole memories in and out.
- As an FM1VST core for FM1Player on Zynthian (docs/FM1CORE.md).
- Still estimates: the calibration in docs/VZ1-CALIBRATION.md.
