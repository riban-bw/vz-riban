# VZ-riban on the FM-1: the panel

The firmware is the VZ-1 (the VZ-10M is the same without the keyboard): 16 voices of iPD, 8 modules in 4 lines,
the PRESET, INTERNAL and CARD memories of 64 voices and 64 operations each, the 4 modes, MENU 1, 2 and 3 with
their functions as the owner's manual numbers them, and Casio's MIDI implementation and System Exclusive.

The FM-1 has other buttons than the VZ-1, so each VZ-1 key has a place:

| FM-1 | VZ-1 | |
| --- | --- | --- |
| **SEL** | MODE | NORMAL → COMBINATION → OPERATION MEMORY → MULTI CHANNEL |
| **HOME** | PLAY | back to the play page |
| **EDIT / FX / GLO** | MENU 1 / MENU 2 / MENU 3 | HOME held + FX in NORMAL: MENU 2 initialized |
| **ENV** | DISPLAY | graphic display: lines, envelopes, key follow, velocity curves |
| **LFO** | MODULE ON/OFF | in MENU 1, the module shown; from PLAY: straight to MENU 1-00 LINE |
| **SAVE** | WRITE | PLAY: write the voice / operation; in a menu: COPY / INITIALIZE of that function |
| **ARP** | INTERNAL, SUSTAIN | PLAY and WRITE: the INTERNAL memory; in an envelope: the SUSTAIN point on the cursor's step |
| **SEQ** | CARD, END | PLAY and WRITE: the CARD memory; in an envelope: the END point on the cursor's step |
| **PLAY** | YES | execute, or a switch ON |
| **REC** | NO | cancel, or a switch OFF |
| **OCT- / OCT+** | | the keyboard's octave (−2..+3) |
| **OCT- and OCT+ together** | COMPARE/RECALL | play the voice as it was before editing; again: back to the edit |
| **ALGORITHM** | MENU + function number | the function (skips those the mode does not have); COMBINATION play: KEY ASSIGN |
| **SELECT** | cursor | the parameter in the function; COMBINATION / MULTI play: the patch / area |
| **KNOB 1** | VALUE | the parameter at the cursor (MULTI play: the area's voice) |
| **KNOB 2** | VALUE | the parameter after the cursor (MULTI play: the area's channel) |
| **KNOB 3** | VALUE | the second parameter after the cursor (MULTI play: POLY) |
| **KNOB 4** | VALUE | the third parameter after the cursor (MULTI play: the area's level) |
| **PRESETS** | the voice number / module | PLAY: the next / previous voice (or operation); MENU 1: the module M1..M8; MENU 2: the patch 1..4 or area 1..8 |
| **the keys** | keyboard | at KEY VELOCITY (MENU 3-08), also sent on the SEND channel |

The FM-1's keys have no velocity, so the firmware adds **MENU 3-08 FM-1 KEYS**: KEY VELOCITY (1..127) and the
keyboard's octave. Notes from MIDI play with their own velocity.

## The screen

The top line says where you are (the mode, or `MENU 1-09 M3`: menu, function, module), `EDIT` when the voice has
changed since it was selected, `C/R` while COMPARE is on. The green area is the VZ-1's LCD; the row under it shows
the 8 modules (lit: on; the one being edited inverted) and what the knobs do on this page.

## The modes

* **NORMAL** – one voice over the whole keyboard, 16 voices. MENU 2-01..06 (portamento, bend, after touch, the
  wheels, the foot VR) belong to the mode.
* **COMBINATION** – up to 4 patches, each a voice with its own MENU 2 settings, placed by the KEY ASSIGN (ALGORITHM
  in play): split, layered, velocity split, positional crossfade, delay trigger. Editing it changes the combination
  working area; WRITE stores it as an operation (KNOB 2 in the WRITE dialog: the operation, or the patch's voice).
  The patches share the 16 voices: each key plays a voice for every patch it sounds, so a layered KEY ASSIGN plays
  fewer notes at once ("1+2": 8, "1+2+3+4": 4; a split such as "1/2": 16), as on the VZ-1. The play page shows how
  many (`8 NOTES`). Program change does nothing in COMBINATION mode (as on the VZ-1).
* **OPERATION MEMORY** – plays the operations stored in the memories; MENU 2-00 names one, WRITE stores it.
* **MULTI CHANNEL** – 8 areas, each a voice on its own MIDI channel with a share of the 16 voices (POLY; areas 1-4
  and 5-8 share 8 each) and a level: the VZ-1 as a multitimbral sound module.

## MENU 1 – the voice (NORMAL, COMBINATION)

| | | |
| --- | --- | --- |
| 00 LINE | INT LINE (MIX / RING / PHASE), EXT PHASE | per line: PRESETS picks the line by its modules |
| 01 WAVE FORM | SINE, SAW1..5, NOISE1, NOISE2 | per module |
| 02 DETUNE | PITCH FIX; HARMONIC or OCTAVE / NOTE / FINE, polarity; RANGE (fixed) | per module |
| 03 DCO ENVELOPE | 8 steps of RATE and LEVEL (−63..63), SUSTAIN (ARP), END (SEQ) | the pitch envelope |
| 04 DCO ENV DEPTH | DEPTH 0..63, RANGE NARROW / WIDE | |
| 05 DCO KF LEVEL | 6 points of KEY and LEVEL | |
| 06 DCO VEL LEVEL | CURVE 1..8, SENSITIVITY 0..31 | |
| 07 VIBRATO | WAVE, DEPTH, RATE, DELAY, MULTI | |
| 08 OCTAVE | −2..+2 | |
| 09 DCA ENVELOPE | 8 steps of RATE and LEVEL (0..99), SUSTAIN, END | per module |
| 10 DCA ENV DEPTH | 0..99 | per module |
| 11 DCA KF LEVEL | 6 points | per module |
| 12 DCA VEL LEVEL | CURVE, SENSITIVITY | per module |
| 13 TREMOLO | WAVE, DEPTH, RATE, DELAY, MULTI | |
| 14 AMP SENS | 0..7 | per module |
| 15 TOTAL LEVEL | 0..99 | |
| 16 KF RATE | 6 points of KEY and RATE | |
| 17 VEL RATE | CURVE, SENSITIVITY; which steps of the pitch / amp envelopes follow it | |
| 18 VOICE NAME | 12 characters | |

SAVE in MENU 1: **COPY** the function from this module to another (KNOB 2), or **INITIALIZE** it (KNOB 2 past M8),
then YES.

## MENU 2 – the performance

00 OPERATION NAME, 01 PORTAMENTO/SOLO, 02 PITCH BEND, 03 AFTER TOUCH, 04 DEF WHEEL 1, 05 DEF WHEEL 2, 06 FOOT VR
(each: a sensitivity and what it moves: VIB DEPTH, VIB RATE, PITCH+, PITCH−, PORTA TIME, TREM DEPTH, TREM RATE,
ENV BIAS), 07 LEVEL, 08 PITCH, 09 SPLIT POINT, 10 SUSTAIN PEDAL, 11 VEL SPLIT, 12 VEL INVERSE, 13 POS CROSSFADE,
14 DELAY TRIG, 15 VIBRATO INV, 16 TREMOLO INV, 17 COMBI COPY, 18 PITCH (MULTI). Each only where the VZ-1 has it.

MIDI: DEF WHEEL 1 is the mod wheel (CC 1), DEF WHEEL 2 is the controller MENU 3-04 CONT NO. names, the FOOT VR is
CC 4, after touch is channel pressure; CC 5 portamento time, CC 7 volume, CC 64 sustain, CC 65 portamento on/off.

## MENU 3 – the system

00 TUNE/TRANSPOSE, 01 MEMORY PROTECT, 02 SAVE/LOAD (SAVE / LOAD, CARD / MIDI, VOICE / OP MEM / VC+OP, EXECUTE),
03 MIDI CH (RECEIVE, SEND), 04 MIDI DATA (PROG NO., EXCLUSIVE, CONT NO., VOLUME), 05 PITCH BEND (TOTAL BEND,
RANGE, RELEASE), 06 CARD FORMAT, 07 PRESET CALL (a preset into the edit buffer), 08 FM-1 KEYS (the FM-1's own).

The CARD is a second bank of 64 voices and 64 operations in the FM-1's flash, so CARD SAVE / LOAD and CARD FORMAT
work as on a VZ-1 with a RAM card in.

**SYSTEM ALL INITIALIZE:** hold **SAVE** (WRITE) while switching on, then YES. INTERNAL and CARD get the factory
banks, the system its defaults. (OCT- at power-on stays the USB rescue.)

Everything is saved by itself, about 2 seconds after the last change, while nothing sounds.
