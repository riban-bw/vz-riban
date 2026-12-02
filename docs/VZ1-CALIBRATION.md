# What is a guess (CAL)

The data formats, the menus and the routing are the VZ-1's. How the sound behaves inside comes from the manual and
listening, not from measuring a VZ-1, so these are best guesses. Each one sits in one place and is marked `CAL` in
the code. A recording of a real VZ-1 settles any of them.

| What | Now | Where |
| --- | --- | --- |
| The factory PRESET bank | the VZ-riban voices stand in (docs/VOICES.md); Casio's 64 presets are not included | `tools/syx2bank.py` → `firmware/gen/vz_bank_preset.h` |
| The order of the 9 KEY ASSIGN values (operation byte 0) | `1+2, 1/2, 1+2+3+4, 1+2/3+4, 1/3, 1/3+4, 1+2/3, 1+2+3/4, 1/2/3/4` | `KA[]` in `vz1.c` |
| EXT PHASE bit order | bit 0 = A→B (VZEdit's; it fits the real dumps best) | `vz_decode` |
| The saw waves SAW1..5 | phase-distorted sines with knees 0.30, 0.20, 0.12, 0.07, 0.035 | `KNEE` in `tools/gen_vz_tables.py` |
| NOISE2 | a sine whose phase wanders | `vz_osc` |
| The level step | 0.75 dB a unit (DCA level, depth, KF, total level) | `vz_engine.h` |
| Envelope times | rate 0: 40 s for the whole range; ×2 every 8.64 steps; 99: ~1.5 ms | `VZ_RATE` |
| Phase modulation depth | a full-scale modulator moves the carrier ±2 cycles | `VZ_PM_SHIFT` |
| LFO rates and delays | 0.05..30 Hz; delay 0..6 s | `VZ_LFO_INC`, `VZ_LFO_DELAY` |
| Tremolo depth | depth 99 with AMP SENS 7: about −18 dB at the dips (AMP SENS scales it) | `vz_voice_block` |
| The 8 velocity curves | 1 linear, 2-4 convex, 5-7 concave, 8 an S | `curve()` in the generator |
| DCO depth NARROW | a bit more than ±1 octave at depth 63 (WIDE: 100 cents a step, ±5 octaves) | `vz_engine.h` |
| Portamento times | TIME 99 ≈ 1 s for any interval | `fx_porta_rate` |
| The sensitivity of the wheels, after touch, foot VR | linear in −99..99 | `part_update` |
| The SysEx request codes 10h / 11h, MULTI and master tune messages | not known | `vz_sysex.h` |
| The output gain | 8 modules sum without clipping; a soft knee above −6 dBFS | `app_audio` |
| CPU | 16 voices × 8 modules is not yet measured on the FM-1 (the host runs it easily) | |
