# The VZ-1's data, as this firmware reads it

Sources: the VZ-1 owner's manual; Casio's data maps as transcribed in riban-bw/vzeditor (`VZ sound creation.txt`,
`VZ operation creation.txt`); VZEdit's decoder; real VZ dumps. Code:
`firmware/src/vz_engine.h` (`vz_decode`), `vz_ui.h` (`prm_get` / `prm_set`), `vz_sysex.h`, `tools/syx2bank.py`.

## A voice: 336 bytes

| byte | |
| --- | --- |
| 0 | EXT PHASE: bit 0 line A→B, bit 1 B→C, bit 2 C→D |
| 1..4 | line A..D: bits 7-6 mode (0 MIX, 1 PHASE, 2 RING), bits 5-3 wave of the odd module (M2, M4 ...), bits 2-0 of the even (M1, M3 ...): 0 SINE, 1..5 SAW1..5, 6 NOISE1, 7 NOISE2 |
| 5+2m | module m's detune: bits 7-2 FINE (1/64 semitone), bit 1 PITCH FIX, bit 0 RANGE (fixed: x1/16) |
| 6+2m | bit 7 polarity (+), bits 6-0 the note offset (fixed: the note) |
| 21+18s+m | step s's RATE of module m's envelope (m = 8: the pitch envelope); bit 7: the step follows VEL RATE |
| 30+18s+m | step s's LEVEL; bit 7: SUSTAIN here. DCA: 0, or the shown level + 28. DCO: the shown level + 64 |
| 165+m | bits 6-4 END step, bits 2-0 AMP SENS |
| 173 | bits 6-4 the pitch envelope's END step |
| 174 | 99 − TOTAL LEVEL |
| 175+m | bit 7 module OFF, bits 6-0 99 − DCA ENV DEPTH (0x7F: depth 0) |
| 183 | bit 7 DCO RANGE WIDE, bits 5-0 63 − DCO ENV DEPTH |
| 184+12m+2i, 185+... | module m's DCA KF point i: the key (MIDI note), 99 − the level |
| 280+2i, 281+2i | DCO KF point i: the key, 63 − the level |
| 292+2i, 293+2i | KF RATE point i: the key, the rate |
| 304+m, 312, 313 | velocity: bits 7-5 CURVE − 1, bits 4-0 SENSITIVITY (304+m DCA, 312 DCO, 313 RATE) |
| 314 | bit 7 OCTAVE polarity, bits 6-5 OCTAVE, bit 3 VIBRATO MULTI, bits 1-0 VIBRATO WAVE |
| 315..317 | VIBRATO DEPTH, RATE, DELAY |
| 318 | bit 3 TREMOLO MULTI, bits 1-0 TREMOLO WAVE |
| 319..321 | TREMOLO DEPTH, RATE, DELAY |
| 322..333 | the name, ASCII |

Rates, LFO depth / rate / delay are stored as the shown 0..99 × 1.28 (0..127).

## An operation: 100 bytes

| byte | |
| --- | --- |
| 0 | KEY ASSIGN 0..8 (the order is ours: see VZ1-CALIBRATION.md) |
| 1..12 | the name |
| 15 | bit 1: POS CROSSFADE on |
| 16 | the split point; 17..19 the three split points (LOWER, MIDDLE, UPPER) |
| 20..27 | the crossfade points |
| 28+18p | patch p's sound data, 18 bytes: |

Sound data: 0 the voice (bit 6 CARD), 1 flags (bit 7 TREMOLO INV, 6 VIBRATO INV, 5 VEL INVERSE, 4 SUSTAIN, 3 SOLO),
2 portamento (bit 7 mode, bits 6-0 time), 3 bend (bit 7 release, bits 5-0 range), 4/5 6/7 8/9 10/11 after touch,
wheel 1, wheel 2, foot VR: the sensitivity (bit 7 +) and what it moves (bit 7 ENV BIAS ... bit 0 VIB DEPTH),
12 LEVEL, 13 FINE (bits 7-2), 14 NOTE (bit 7 +), 15 / 16 VEL SPLIT min / max, 17 DELAY TRIG.

## System Exclusive

```
F0 44 03 00 7n 00 II <336 bytes as 672 nibbles, high first> CS F7      one voice (II 40: NORMAL; 41..44: COMBINATION patch 1..4)
F0 44 03 00 7n 01 II <100 bytes as 200 nibbles> CS F7                  one operation
F0 44 03 00 7n 70 dd F7                                                SAVE/LOAD begins (dd 0 VOICE, 1 OP MEM, 2 VC+OP)
F0 44 03 00 7n 74 <64 x (672 nibbles, CS)> <64 x (200 nibbles, CS)> F7 the memory
F0 44 03 00 7n 71 F7                                                   SAVE/LOAD ends
F0 44 03 00 7n 10 II F7, 11 II F7                                      requests (ours: unconfirmed)
```

n is the MIDI channel; CS makes the sum of the data bytes and CS 0 mod 128. Received only with EXCLUSIVE ENA, a
memory only into INTERNAL and not while it is protected. A received bank goes to INTERNAL; a single voice to the
edit buffer it names.

`tools/syx2bank.py BANK.syx NAME` turns a dump into a built-in bank (`firmware/gen/vz_bank_<name>.h`).
