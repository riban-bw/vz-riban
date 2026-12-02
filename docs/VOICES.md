# The original voices

128 voices made for this firmware, in two memories of 64 voices. Each memory has 8 banks (A..H) of 8 voices, and each
bank has a style. They are the firmware's built-in banks: memory 1 is PRESET, memory 2 the CARD a new unit
starts with. They are new: each one is built from the code in `tools/voices/library.py`, not copied or changed
from Casio's voices or anyone else's. Like the rest of this repository they are GPL-3.0-only (see
[LICENSING.md](../LICENSING.md)).

| File | |
| --- | --- |
| `assets/banks/VZ-riban-1.syx` | memory 1: pianos to bells |
| `assets/banks/VZ-riban-2.syx` | memory 2: basses to effects |

## Load them

Each file is a whole memory (64 voices) as MENU 3-02 SAVE sends one, with no operations.

* **VZ Editor:** OPEN the file, then SEND VOICES. MENU 3-01's INTERNAL protect must be OFF. The library also lets you
  hear any voice first with SOUND on.
* **Any SysEx sender:** on the synth choose MENU 3-02 LOAD / MIDI, then send the file.
* **Built in:** they already are. After changing them, `python3 tools/syx2bank.py assets/banks/VZ-riban-1.syx preset`
  and `python3 tools/syx2bank.py assets/banks/VZ-riban-2.syx card` remake the banks (with INIT operations).

## The banks

| | Memory 1 | Memory 2 |
| --- | --- | --- |
| **A** | **Pianos & EPs:** IPD GRAND, UPRIGHT, TINE EP, REED EP, PUNCHY EP, HARPSICHORD, FUNKY CLAV, TOY PIANO | **Bass:** FINGER BASS, PICK BASS, SLAP BASS, FRETLESS, UPRIGHT BAS, MUTED BASS, ROUND BASS, FUNKY BASS |
| **B** | **Organs:** ROCK ORGAN, JAZZ ORGAN, GOSPEL ORGN, SOFT FLUTES, CHURCH PIPE, REED ORGAN, COMBO ORGAN, THEATRE ORG | **Synth bass:** SAW BASS, SQUARE BASS, SWEEP BASS, SUB BASS, GROWL BASS, ZAP BASS, OCTAVE BASS, HOLLOW BASS |
| **C** | **Strings:** STRING ENS, SLOW STRING, CHAMBER STR, PIZZICATO, CELLO SOLO, TREMOLO STR, SYNTH STRNG, HIGH STRINGS | **Leads:** SAW LEAD, SQUARE LEAD, SCREAMER, SINE LEAD, OVERDRIVE, 8-BIT LEAD, BRASSY LEAD, WAH LEAD |
| **D** | **Brass:** BRASS SECT, SOFT HORNS, TRUMPET, TROMBONE, FRENCH HORN, SYNTH BRASS, STAB BRASS, MUTE TRUMPT | **Pads:** WARM PAD, ANALOG PAD, SILK PAD, SWEEP PAD, HOLLOW PAD, NIGHT PAD, MOVING PAD, BOWED PAD |
| **E** | **Woodwinds:** FLUTE, PAN PIPES, CLARINET, OBOE, BASSOON, SMOOTH SAX, BLUES HARP, OCARINA | **Ethereal:** STARDUST, AURORA, GLASS PAD, HALO, SHIMMER, NEBULA, MORNING MIST, CELESTIAL |
| **F** | **Plucked:** NYLON GTR, STEEL GTR, 12 STRING, ARCHTOP GTR, CLEAN ELEC, HARP, SITARISH, BANJO | **Choir:** AAH CHOIR, OOH CHOIR, MALE CHOIR, HIGH VOICES, VOCAL PAD, WHISPERS, DOO VOICE, HUMMING |
| **G** | **Mallets:** MARIMBA, VIBRAPHONE, XYLOPHONE, GLOCKENSPIEL, KALIMBA, STEEL PAN, LOG DRUM, CELESTA | **Percussion:** KICK DRUM, SNARE DRUM, CLOSED HAT, OPEN HAT, TOM TOM, CONGA, HAND CLAP, WOOD BLOCK |
| **H** | **Bells:** TUBULAR BEL, TOWER BELL, HANDBELLS, MUSIC BOX, CRYSTAL, TEMPLE GONG, WINE GLASS, TINY BELLS | **Effects:** WIND, SURF, LASER, TWO TONE, UFO, DROPLETS, THUNDER, HEARTBEAT |

The percussion voices are pitched: each plays at the key's pitch, so C4 is where they were set.

## How they are made, and checked

```
tools/voices/vzvoice.py    a voice from panel values: lines, modules, envelopes in dB and seconds, key follow, LFOs
tools/voices/library.py    the 128 voices; sets their levels, checks them, writes the .syx files and demo WAVs
tools/voices/measure.py    plays a voice through the firmware's own engine and measures it
tools/voices/render.c      that engine as a command: a voice and notes in, 44.1 kHz audio out
```

```sh
python3 tools/voices/library.py      # -> assets/banks/VZ-riban-*.syx, build/voices/*.wav, a report
python3 tools/voices/measure.py assets/banks/VZ-riban-1.syx    # the measurements of any memory
```

Every value is one the panel can set, so a voice reads back on the synth as it was made. `library.py` plays each
voice through the firmware's engine and:

* sets its level: the loudest 100 ms at C4, velocity 100, is −24 dBFS (pads, ethereal and choir −25, percussion
  −23), about where typical VZ voices sit. A short hit whose main module is already
  at full depth may be up to 3 dB under, or more when its peak is as high as the others';
* checks that a pitched voice is on the note: most of its energy on the note's harmonics, little an octave down;
* checks that a held note does not swing more than 8 dB (detuned modules start in phase on the VZ, so two equal ones
  cancel once a beat): detuned partners are 10 dB or more below the main one. The voices that move on purpose are
  listed in `MOVES`;
* checks that it is gone 3 s after the key up, that a six-note chord stays under full scale, and that C2 and C6 are
  within 12 dB of C4.

The last run reports 0 problems. The demo WAVs (`build/voices/`) play each bank's voices in turn: a chord, then a
short phrase.

These are tuned on this firmware's engine. On a Casio VZ-1 they will be close, but the engine's estimates
([VZ1-CALIBRATION.md](VZ1-CALIBRATION.md)) make the difference: chiefly levels, envelope times and LFO depths.
