# SPDX-License-Identifier: GPL-3.0-only
"""128 original VZ-1 voices, designed here from scratch (none is derived from Casio's or anyone else's): two memories
of 64, each 8 banks of 8 (A-1 .. H-8), a style a bank.

  python3 tools/voices/library.py        -> assets/banks/VZ-riban-1.syx, VZ-riban-2.syx and a report:
                                            each voice played through the firmware's engine and measured, its
                                            level set so the voices match (measure.py), the checks it must pass

Notation in the designs: a line is two modules; PHASE: the first modulates the second (index from the first's
level: -20 dB ~ 1.3 rad); MIX: both heard; RING: the second, plus the two multiplied. Levels in dB, times in seconds,
ratio = the module's frequency over the note's.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vzvoice import Voice, memory_syx  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INIT = open(os.path.join(ROOT, "firmware", "gen", "vz_bank_init.h")).read()


def _init_voice():                              # the INIT VOICE bytes from firmware/gen/vz_bank_init.h
    import re
    body = INIT[INIT.index("VZ_BANK_INIT_VOICE"):]
    body = body[body.index("{") + 1:]
    body = body[body.index("{") + 1: body.index("}")]
    vals = [int(x, 0) for x in re.findall(r"0x[0-9A-Fa-f]+|\d+", body)]
    assert len(vals) == 336, len(vals)
    return bytes(vals)


BASE = _init_voice()

# ---- envelope shapes: (steps, SUSTAIN step); levels in dB (None: silent), times in seconds; a release's time is
# for a fall from 0 dB
def adsr(a, d, s, r, peak=0.0):
    return dict(env=[(peak, a), (s, d), (None, r)], sus=1)


def organ(a=0.004, r=0.04):
    return dict(env=[(0, a), (None, r)], sus=0)


def swell(a, r, s=0.0):                          # a slow rise to s, held
    return dict(env=[(s, a), (None, r)], sus=0)


def perc(decay, r=0.3, a=0.002, end=None):       # struck: a fall to silence (or `end` dB) while held
    return dict(env=[(0, a), (end, decay), (None, r)], sus=1)


def perc2(d1db, d1, decay, r=0.3, a=0.002):      # struck, a fast first fall then a long one
    return dict(env=[(0, a), (d1db, d1), (None, decay), (None, r)], sus=2)


def blip(t, a=0.001):                            # a short burst, whatever the key does
    return dict(env=[(0, a), (None, t)], sus=None)


# key follow shapes [(MIDI note, dB)]
DARKER = [(36, 0), (60, -2), (84, -8), (108, -16)]        # a modulator: less index up the keyboard
DARKER2 = [(36, 0), (60, -4), (84, -12), (108, -22)]
SOFTTOP = [(36, 0), (72, 0), (96, -6), (120, -12)]        # a carrier: the top keys a little quieter
LOWLESS = [(24, -12), (48, 0), (127, 0)]                  # a carrier: thinner in the bass
PIANO_RATES = [(21, 0), (48, 4), (72, 11), (96, 19), (108, 24)]
PLUCK_RATES = [(28, 0), (52, 5), (76, 12), (100, 20)]


class Lib:
    def __init__(self):
        self.voices = []                         # (Voice, bank name, check flags)

    def add(self, name, bank, pitched=True, sub_ok=False, target=None):
        v = Voice(name, BASE)
        v.bank, v.pitched, v.sub_ok, v.target = bank, pitched, sub_ok, target
        self.voices.append(v)
        return v


def pm(v, l, mod, car):
    """A PHASE pair. A modulator with no detune of its own follows its carrier's: else the two drift apart and the
    tone sweeps slowly over and over (a fixed-pitch one is left alone)."""
    v.line(l, "PHASE")
    if "cents" not in mod and "hz" not in mod and "hz" not in car and car.get("cents"):
        mod = dict(mod, cents=car["cents"])
    v.module(2 * l, **mod)
    v.module(2 * l + 1, **car)


def mix(v, l, a, b=None):
    v.line(l, "MIX")
    v.module(2 * l, **a)
    if b:
        v.module(2 * l + 1, **b)


def ring(v, l, a, b):
    v.line(l, "RING")
    v.module(2 * l, **a)
    v.module(2 * l + 1, **b)


def M(wave="SINE", ratio=1.0, level=0.0, shape=None, **kw):
    d = dict(wave=wave, ratio=ratio, level=level)
    d.update(shape or organ())
    d.update(kw)
    return d


def build():
    L = Lib()

    # ======================================== MEMORY 1 ========================================================
    # ---- A: pianos and electric pianos ---------------------------------------------------------------------------
    B = "Pianos & EPs"
    v = L.add("IPD GRAND", B)        # hammer brightness that falls away, an octave partial, two unison strings
    pm(v, 0, M(ratio=1.0, level=-8, shape=perc2(-14, 0.25, 5.0, 0.35), kf=DARKER2, vel=(1, 20)),
       M(ratio=1.0, shape=perc2(-8, 0.4, 7.5, 0.35), kf=SOFTTOP, vel=(2, 12)))
    pm(v, 1, M(ratio=2.0, cents=1, level=-14, shape=perc(1.4, 0.3), kf=DARKER2, vel=(1, 22)),
       M(ratio=2.0, cents=2, level=-9, shape=perc2(-10, 0.3, 4.5, 0.35), kf=SOFTTOP, vel=(2, 12)))
    pm(v, 2, M(ratio=1.0, level=-16, shape=perc(0.9, 0.3), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, cents=3, level=-5, shape=perc2(-9, 0.45, 8.0, 0.35), kf=SOFTTOP, vel=(2, 12)))
    mix(v, 3, M("NOISE1", level=-24, shape=blip(0.03), vel=(1, 20)))
    v.rate_kf(PIANO_RATES).rate_vel(1, 6).vel_rate(0, [1]).vel_rate(1, [1])

    v = L.add("UPRIGHT", B)          # a darker, woodier piano
    pm(v, 0, M(ratio=1.0, level=-12, shape=perc2(-16, 0.2, 4.0, 0.3), kf=DARKER2, vel=(1, 22)),
       M(ratio=1.0, shape=perc2(-10, 0.35, 6.0, 0.3), kf=SOFTTOP, vel=(2, 12)))
    pm(v, 1, M(ratio=3.0, level=-26, shape=perc(0.5, 0.3), kf=DARKER2, vel=(1, 22)),
       M(ratio=1.0, cents=-3, level=-4, shape=perc2(-12, 0.5, 6.5, 0.3), kf=SOFTTOP, vel=(2, 12)))
    mix(v, 2, M("NOISE1", level=-28, shape=blip(0.02), vel=(1, 20)))
    v.rate_kf(PIANO_RATES).rate_vel(1, 4)

    v = L.add("TINE EP", B)          # a soft bell-like tine over a round body
    pm(v, 0, M(ratio=1.0, level=-20, shape=perc2(-10, 0.6, 6.0, 0.25), kf=DARKER, vel=(1, 24)),
       M(ratio=1.0, shape=perc2(-6, 1.0, 7.0, 0.25), kf=SOFTTOP, vel=(2, 10)))
    pm(v, 1, M(ratio=14.0, level=-12, shape=perc(0.25, 0.2), kf=DARKER2, vel=(1, 24)),
       M(ratio=1.0, level=-10, shape=perc(0.7, 0.25), kf=SOFTTOP, vel=(1, 16)))
    v.tremolo(40, 4.5, wave="TRI").rate_kf(PIANO_RATES)
    for m in (1, 3):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 3

    v = L.add("REED EP", B)          # odd harmonics (1:2 phase), a bark when played hard
    pm(v, 0, M(ratio=2.0, level=-12, shape=perc2(-8, 0.3, 4.0, 0.2), kf=DARKER, vel=(1, 26)),
       M(ratio=1.0, shape=perc2(-5, 0.8, 6.0, 0.2), kf=SOFTTOP, vel=(2, 10)))
    pm(v, 1, M(ratio=1.0, level=-18, shape=perc(0.4, 0.2), kf=DARKER, vel=(1, 28)),
       M(ratio=1.0, cents=4, level=-8, shape=perc2(-6, 0.8, 5.5, 0.2), kf=SOFTTOP, vel=(2, 10)))
    v.tremolo(50, 5.5).rate_kf(PIANO_RATES)
    for m in (1, 3):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 4

    v = L.add("PUNCHY EP", B)        # a brighter, harder tine piano
    pm(v, 0, M(ratio=1.0, level=-12, shape=perc2(-8, 0.35, 5.0, 0.2), kf=DARKER, vel=(1, 22)),
       M(ratio=1.0, shape=perc2(-6, 0.8, 6.0, 0.2), kf=SOFTTOP, vel=(2, 10)))
    pm(v, 1, M(ratio=11.0, level=-8, shape=perc(0.18, 0.15), kf=DARKER2, vel=(1, 26)),
       M(ratio=1.0, cents=-4, level=-6, shape=perc(1.0, 0.2), kf=SOFTTOP, vel=(1, 14)))
    pm(v, 2, M(ratio=1.0, level=-22, shape=perc(1.0, 0.2), kf=DARKER),
       M(ratio=2.0, level=-16, shape=perc(1.5, 0.2), kf=SOFTTOP, vel=(1, 14)))
    v.rate_kf(PIANO_RATES)

    v = L.add("HARPSICHORD", B)      # 8' and 4' registers, bright plucked quills
    pm(v, 0, M(ratio=3.0, level=-14, shape=perc(0.9, 0.12), kf=DARKER),
       M("SAW4", ratio=1.0, shape=perc2(-8, 0.15, 3.0, 0.12), kf=SOFTTOP))
    pm(v, 1, M(ratio=5.0, level=-18, shape=perc(0.5, 0.12), kf=DARKER),
       M("SAW3", ratio=2.0, cents=3, level=-6, shape=perc2(-8, 0.12, 2.4, 0.12), kf=SOFTTOP))
    mix(v, 2, M("SAW2", ratio=1.0, cents=-4, level=-10, shape=perc(2.8, 0.12), kf=SOFTTOP))
    v.rate_kf(PLUCK_RATES)

    v = L.add("FUNKY CLAV", B)       # a thin, bright, damped string with a nasal pickup
    pm(v, 0, M(ratio=1.0, level=-6, shape=perc2(-10, 0.15, 1.6, 0.06), kf=DARKER, vel=(1, 20)),
       M("SAW2", ratio=1.0, shape=perc2(-6, 0.2, 2.2, 0.06), kf=SOFTTOP, vel=(1, 10)))
    ring(v, 1, M(ratio=3.0, level=-6, shape=perc(1.0, 0.06)),
         M(ratio=1.0, level=-10, shape=perc(1.6, 0.06), kf=SOFTTOP))
    v.rate_kf(PLUCK_RATES)

    v = L.add("TOY PIANO", B)        # struck metal rods: an off-harmonic partial, a quick fall
    pm(v, 0, M(ratio=3.53, level=-14, shape=perc(0.35, 0.2)),
       M(ratio=1.0, shape=perc(1.4, 0.25), kf=SOFTTOP))
    mix(v, 1, M(ratio=4.08, level=-14, shape=perc(0.4, 0.2), kf=DARKER),
        M(ratio=2.0, level=-16, shape=perc(0.8, 0.2)))
    v.octave(1).rate_kf(PLUCK_RATES)
    v.pitched = True

    # ---- B: organs ------------------------------------------------------------------------------------------------
    B = "Organs"
    def drawbars(v, regs, click=-30, perc_h=None):
        """regs: [(ratio, dB)] up to 8 sine ranks, MIX; a key click; optional percussion (a harmonic that decays)."""
        regs = list(regs)
        for i, (r, lv) in enumerate(regs[:8]):
            v.line(i // 2, "MIX")
            shape = perc(0.6, 0.04, a=0.002) if perc_h is not None and i == perc_h else organ(0.003, 0.03)
            v.module(i, ratio=r, level=lv, kf=SOFTTOP, **shape)
    v = L.add("ROCK ORGAN", B)       # 16' 8' 5 1/3' 4' 2' 1', a little grit, a fast rotor
    drawbars(v, [(0.5, -3), (1, 0), (1.5, -3), (2, -6), (4, -9), (8, -12)])
    pm(v, 3, M(ratio=1.0, level=-20, kf=DARKER), M(ratio=1.0, level=-9, kf=SOFTTOP))
    v.vibrato(9, 6.6).tremolo(70, 6.4)
    for m in range(8):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 2
    v.sub_ok = True

    v = L.add("JAZZ ORGAN", B)       # 16' 8' and a percussive third harmonic, slow rotor
    drawbars(v, [(0.5, -2), (1, 0), (3, -4), (1.5, -20)], perc_h=2)
    v.vibrato(7, 1.0).tremolo(50, 0.9)
    v.sub_ok = True

    v = L.add("GOSPEL ORGN", B)      # every drawbar out, a rotor speeding
    drawbars(v, [(0.5, -4), (1, 0), (1.5, -2), (2, -3), (3, -5), (4, -6), (5, -9), (8, -9)])
    v.vibrato(10, 6.0, delay=0.6).tremolo(60, 6.2, delay=0.6)
    v.sub_ok = True

    v = L.add("SOFT FLUTES", B)      # 8' and 4' flute stops, gentle
    drawbars(v, [(1, 0), (2, -8), (1, -4), (4, -22)])
    v.module(2, ratio=1.0, cents=6, level=-11, kf=SOFTTOP, **organ(0.03, 0.08))
    mix(v, 2, M("NOISE2", ratio=2.0, level=-34, shape=organ(0.02, 0.05)))
    v.vibrato(6, 5.0)

    v = L.add("CHURCH PIPE", B)      # principals with a reedy edge, the slow speech of a pipe
    mix(v, 0, M("SAW1", ratio=1.0, shape=swell(0.06, 0.25)), M("SINE", ratio=0.5, level=-6, shape=swell(0.12, 0.35)))
    mix(v, 1, M("SAW1", ratio=2.0, level=-6, shape=swell(0.05, 0.25)), M("SINE", ratio=3.0, level=-12, shape=swell(0.05, 0.25)))
    mix(v, 2, M("SINE", ratio=4.0, level=-12, shape=swell(0.04, 0.2)), M("SAW2", ratio=1.0, cents=3, level=-8, shape=swell(0.07, 0.25)))
    mix(v, 3, M("NOISE2", ratio=2.0, level=-36, shape=perc(0.12, 0.1)))
    v.sub_ok = True

    v = L.add("REED ORGAN", B)       # a pumped harmonium: two reeds a little apart
    mix(v, 0, M("SAW2", ratio=1.0, cents=-5, shape=swell(0.08, 0.12)), M("SAW3", ratio=1.0, cents=5, level=-3, shape=swell(0.09, 0.12)))
    pm(v, 1, M(ratio=2.0, level=-18, shape=swell(0.08, 0.12)), M(ratio=1.0, level=-6, shape=swell(0.08, 0.12)))
    v.tremolo(30, 4.0)
    for m in range(4):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 2

    v = L.add("COMBO ORGAN", B)      # a thin transistor organ: hollow odd harmonics, fast vibrato
    pm(v, 0, M(ratio=2.0, level=-8, shape=organ()), M(ratio=1.0, shape=organ()))
    pm(v, 1, M(ratio=2.0, level=-12, shape=organ()), M(ratio=2.0, level=-8, shape=organ()))
    v.vibrato(18, 7.0)

    v = L.add("THEATRE ORG", B)      # tibias with a deep tremulant
    drawbars(v, [(1, 0), (2, -4), (0.5, -8), (4, -16)])
    v.vibrato(28, 7.2).tremolo(45, 7.2)
    for m in range(4):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 7
    v.sub_ok = True

    # ---- C: strings -------------------------------------------------------------------------------------------------
    B = "Strings"
    def ensemble(v, waves, cents, levels, a, r, ratio=1.0, lines=(0, 1)):
        """Detuned players. The VZ starts every module in phase, so equal detuned players would cancel each other
        once a beat: the partners are 10 dB and more below the main one, and the thickness comes from an octave."""
        lv = [(0, -10), (-15, -11)]
        rt = [(ratio, ratio), (ratio, 2 * ratio)]
        for i, l in enumerate(lines):
            mix(v, l, M(waves[0], ratio=rt[i][0], cents=cents[2 * i], level=levels[0] + lv[i][0], shape=swell(a, r), kf=SOFTTOP),
                M(waves[1], ratio=rt[i][1], cents=cents[2 * i + 1], level=levels[1] + lv[i][1], shape=swell(a * 1.2, r * 1.1),
                  kf=SOFTTOP))
    v = L.add("STRING ENS", B)       # a section: four detuned bows, vibrato after the attack
    ensemble(v, ("SAW3", "SAW2"), (-7, 6, -2, 11), (0, -2), 0.22, 0.55)
    pm(v, 2, M(ratio=1.0, level=-22, shape=swell(0.3, 0.5), kf=DARKER), M(ratio=2.0, cents=-3, level=-10, shape=swell(0.3, 0.6), kf=SOFTTOP))
    v.vibrato(12, 5.4, delay=0.35, multi=True).rate_vel(1, 10).vel_rate(1, [0]).vel_rate(3, [0])

    v = L.add("SLOW STRING", B)      # a long swell and release for pads of strings
    ensemble(v, ("SAW2", "SAW2"), (-6, 7, -11, 2), (0, -2), 0.9, 1.4)
    v.vibrato(10, 5.0, delay=0.8, multi=True)

    v = L.add("CHAMBER STR", B)      # a smaller, brighter group: the bow's bite at the start
    for l, c, lv in ((0, -4, 0), (1, 5, -10)):
        pm(v, l, M(ratio=1.0, level=-10, shape=adsr(0.05, 0.3, -6, 0.35), kf=DARKER, vel=(1, 14)),
           M("SAW1", ratio=1.0, cents=c, level=lv, shape=swell(0.12, 0.4), kf=SOFTTOP))
    v.vibrato(14, 5.6, delay=0.3, multi=True)

    v = L.add("PIZZICATO", B)        # plucked strings: a short woody note
    pm(v, 0, M(ratio=1.0, level=-12, shape=perc(0.12, 0.1), vel=(1, 16)),
       M("SAW1", ratio=1.0, shape=perc(0.45, 0.15), kf=SOFTTOP))
    mix(v, 1, M("SINE", ratio=1.0, cents=6, level=-6, shape=perc(0.6, 0.15)), M("SINE", ratio=2.0, level=-14, shape=perc(0.25, 0.1)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("CELLO SOLO", B)       # one bow, an octave down: rosin at the start, a singing vibrato
    pm(v, 0, M(ratio=1.0, level=-8, shape=adsr(0.08, 0.4, -4, 0.25), kf=DARKER, vel=(1, 12)),
       M(ratio=1.0, shape=swell(0.1, 0.3)))
    pm(v, 1, M(ratio=1.0, level=-16, shape=swell(0.1, 0.3), kf=DARKER),
       M(ratio=3.0, level=-12, shape=swell(0.12, 0.3)))
    mix(v, 2, M("NOISE2", ratio=1.0, level=-30, shape=perc(0.15, 0.1)))
    v.octave(-1).vibrato(22, 5.2, delay=0.35, multi=True).pitch_env([(-0.5, 0), (0, 0.08)], wide=False)

    v = L.add("TREMOLO STR", B, target=-25.5)   # a section playing tremolo: the level trembles (its dips: a little
    ensemble(v, ("SAW3", "SAW2"), (-6, 5, -2, 9), (0, -2), 0.12, 0.5)   # lower than the rest)
    v.tremolo(55, 10.0)
    for m in range(4):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 7

    v = L.add("SYNTH STRNG", B)      # a string machine: bright saws, wide detune
    ensemble(v, ("SAW4", "SAW4"), (-12, 10, -4, 15), (0, -1), 0.15, 0.7)
    mix(v, 2, M("SAW3", ratio=2.0, cents=-8, level=-8, shape=swell(0.2, 0.8)), M("SAW3", ratio=2.0, cents=8, level=-18, shape=swell(0.2, 0.8)))
    v.vibrato(8, 4.2, multi=True)

    v = L.add("HIGH STRINGS", B)     # violins in octaves, airy
    ensemble(v, ("SAW2", "SAW1"), (-5, 6, -9, 3), (0, -3), 0.3, 0.7, lines=(0,))
    mix(v, 1, M("SAW2", ratio=2.0, cents=-4, level=-3, shape=swell(0.35, 0.8)), M("SAW1", ratio=2.0, cents=7, level=-5, shape=swell(0.4, 0.8)))
    v.vibrato(14, 5.8, delay=0.4, multi=True)

    # ---- D: brass -------------------------------------------------------------------------------------------------------
    B = "Brass"
    def brass_line(v, l, cents, mod_db, a, s_db=-3, r=0.12, wave="SINE", vel=18, level=0.0):
        pm(v, l, M(ratio=1.0, level=mod_db, shape=adsr(a * 1.6, 0.3, s_db - 3, r), kf=DARKER, vel=(1, vel)),
           M(wave, ratio=1.0, cents=cents, level=level, shape=adsr(a, 0.25, s_db, r), kf=SOFTTOP, vel=(1, 8)))
    v = L.add("BRASS SECT", B)       # a section: brightness opens with the breath, three players a little apart
    for l, c, lv in ((0, -5, 0), (1, 3, -10), (2, 11, -14)):
        brass_line(v, l, c, -9, 0.05, level=lv)
    v.pitch_env([(-1, 0), (0, 0.05)], wide=False).vibrato(8, 5.5, delay=0.5, multi=True)

    v = L.add("SOFT HORNS", B)       # mellow, slower
    for l, c, lv in ((0, -5, 0), (1, 6, -10)):
        brass_line(v, l, c, -17, 0.12, r=0.25, vel=12, level=lv)
    v.vibrato(8, 5.0, delay=0.6, multi=True)

    v = L.add("TRUMPET", B)          # one bright player, a lip at the start
    brass_line(v, 0, 0, -5, 0.03, vel=22)
    pm(v, 1, M(ratio=1.0, level=-12, shape=adsr(0.04, 0.3, -6, 0.1), kf=DARKER), M(ratio=2.0, level=-12, shape=adsr(0.04, 0.3, -4, 0.1)))
    mix(v, 2, M("NOISE2", ratio=1.0, level=-32, shape=perc(0.06, 0.05)))
    v.pitch_env([(-2, 0), (0, 0.04)], wide=False).vibrato(16, 5.6, delay=0.45)

    v = L.add("TROMBONE", B)         # an octave down, a slide into the note
    brass_line(v, 0, 0, -9, 0.07, vel=16)
    brass_line(v, 1, 4, -14, 0.08, vel=12, level=-10)
    v.octave(-1).pitch_env([(-4, 0), (0, 0.07)], wide=False).vibrato(10, 5.0, delay=0.6)

    v = L.add("FRENCH HORN", B)      # round and distant
    brass_line(v, 0, 0, -18, 0.09, r=0.2, vel=12)
    mix(v, 1, M(ratio=0.5, level=-14, shape=swell(0.1, 0.2)), M(ratio=2.0, level=-18, shape=swell(0.12, 0.2)))
    v.vibrato(6, 4.8, delay=0.7).sub_ok = True

    v = L.add("SYNTH BRASS", B)      # analog brass: saws with a brightness sweep
    for l, c, lv in ((0, -8, 0), (1, 8, -10)):
        pm(v, l, M(ratio=1.0, level=-6, shape=dict(env=[(0, 0.08), (-10, 0.5), (None, 0.2)], sus=1), kf=DARKER, vel=(1, 14)),
           M("SAW2", ratio=1.0, cents=c, level=lv, shape=adsr(0.02, 0.4, -3, 0.2), kf=SOFTTOP))
    mix(v, 2, M("SAW3", ratio=0.5, level=-12, shape=adsr(0.02, 0.4, -3, 0.2)))
    v.sub_ok = True

    v = L.add("STAB BRASS", B)       # a short punch that falls to a low hold
    for l, c, lv in ((0, -5, 0), (1, 6, -10)):
        pm(v, l, M(ratio=1.0, level=-6, shape=adsr(0.02, 0.25, -14, 0.08), kf=DARKER, vel=(1, 20)),
           M(ratio=1.0, cents=c, level=lv, shape=adsr(0.01, 0.35, -10, 0.08), kf=SOFTTOP))
    v.pitch_env([(-1, 0), (0, 0.03)], wide=False)

    v = L.add("MUTE TRUMPT", B)      # a muted trumpet: thin, nasal, buzzy
    pm(v, 0, M(ratio=1.0, level=-6, shape=adsr(0.03, 0.2, -8, 0.08), kf=DARKER, vel=(1, 16)),
       M(ratio=3.0, shape=adsr(0.03, 0.2, -3, 0.08), kf=SOFTTOP))
    ring(v, 1, M(ratio=1.0, level=-6, shape=organ(0.03, 0.08)), M(ratio=1.0, level=-6, shape=adsr(0.03, 0.2, -3, 0.08)))
    v.vibrato(10, 5.8, delay=0.4)

    # ---- E: woodwinds and reeds -----------------------------------------------------------------------------------------
    B = "Woodwinds"
    v = L.add("FLUTE", B)            # a breathy sine with a chiff
    pm(v, 0, M(ratio=1.0, level=-26, shape=adsr(0.06, 0.3, -6, 0.1), kf=DARKER, vel=(1, 12)),
       M(ratio=1.0, shape=adsr(0.07, 0.3, -2, 0.12), kf=SOFTTOP, vel=(1, 6)))
    mix(v, 1, M("NOISE2", ratio=1.0, level=-22, shape=adsr(0.03, 0.15, -12, 0.1)), M("NOISE2", ratio=2.0, level=-30, shape=perc(0.08, 0.05)))
    v.vibrato(14, 5.0, delay=0.4)

    v = L.add("PAN PIPES", B)        # a pipe's puff of air, then a pure tone
    mix(v, 0, M(ratio=1.0, shape=adsr(0.05, 0.4, -4, 0.15), kf=SOFTTOP), M("NOISE2", ratio=1.0, level=-12, shape=perc(0.1, 0.08)))
    mix(v, 1, M("NOISE1", level=-28, shape=perc(0.05, 0.05)), M(ratio=2.0, level=-22, shape=adsr(0.05, 0.4, -6, 0.15)))
    v.vibrato(10, 4.6, delay=0.5)

    v = L.add("CLARINET", B)         # odd harmonics, woody
    pm(v, 0, M(ratio=2.0, level=-10, shape=adsr(0.05, 0.3, -2, 0.08), kf=DARKER, vel=(1, 14)),
       M(ratio=1.0, shape=adsr(0.04, 0.3, -2, 0.08), kf=SOFTTOP))
    mix(v, 1, M("NOISE2", ratio=1.0, level=-32, shape=perc(0.08, 0.05)))
    v.vibrato(6, 5.0, delay=0.6)

    v = L.add("OBOE", B)             # nasal and bright
    pm(v, 0, M(ratio=1.0, level=-5, shape=adsr(0.04, 0.3, -2, 0.08), kf=DARKER2, vel=(1, 12)),
       M(ratio=1.0, shape=adsr(0.04, 0.3, -2, 0.08), kf=SOFTTOP))
    ring(v, 1, M(ratio=4.0, level=-10, shape=adsr(0.04, 0.3, -2, 0.08), kf=DARKER2), M(ratio=1.0, level=-12, shape=adsr(0.04, 0.3, -2, 0.08)))
    v.vibrato(12, 5.4, delay=0.4)

    v = L.add("BASSOON", B)          # low and reedy
    pm(v, 0, M(ratio=2.0, level=-12, shape=adsr(0.05, 0.3, -2, 0.08), kf=DARKER), M(ratio=1.0, shape=adsr(0.05, 0.3, -2, 0.08)))
    pm(v, 1, M(ratio=1.0, level=-8, shape=adsr(0.05, 0.3, -4, 0.08), kf=DARKER), M(ratio=3.0, level=-14, shape=adsr(0.05, 0.3, -2, 0.08)))
    v.octave(-1).vibrato(6, 4.8, delay=0.6)

    v = L.add("SMOOTH SAX", B)       # a tenor's breathy growl, harder when played hard
    pm(v, 0, M(ratio=1.0, level=-9, shape=adsr(0.05, 0.4, -5, 0.1), kf=DARKER, vel=(2, 22)),
       M(ratio=1.0, shape=adsr(0.04, 0.4, -3, 0.1), kf=SOFTTOP, vel=(1, 8)))
    pm(v, 1, M(ratio=1.0, level=-12, shape=adsr(0.05, 0.4, -5, 0.1), kf=DARKER, vel=(2, 22)),
       M(ratio=2.0, cents=4, level=-10, shape=adsr(0.04, 0.4, -3, 0.1)))
    mix(v, 2, M("NOISE2", ratio=1.0, level=-26, shape=adsr(0.04, 0.3, -10, 0.1)))
    v.octave(-1).pitch_env([(-1, 0), (0, 0.06)], wide=False).vibrato(16, 5.2, delay=0.5)

    v = L.add("BLUES HARP", B)       # a harmonica: reedy, a little bent
    pm(v, 0, M(ratio=1.0, level=-7, shape=adsr(0.04, 0.3, -3, 0.08), kf=DARKER, vel=(1, 18)), M("SAW2", ratio=1.0, shape=adsr(0.03, 0.3, -2, 0.08), amp_sens=5))
    ring(v, 1, M(ratio=3.0, level=-10, shape=adsr(0.03, 0.3, -2, 0.08)), M(ratio=1.0, cents=6, level=-8, shape=adsr(0.03, 0.3, -2, 0.08)))
    v.pitch_env([(-2, 0), (0, 0.12)], wide=False).vibrato(12, 5.8, delay=0.5).tremolo(40, 5.8, delay=0.5)

    v = L.add("OCARINA", B)          # pure, hollow, breathy
    mix(v, 0, M(ratio=1.0, shape=adsr(0.06, 0.4, -3, 0.1)), M("NOISE2", ratio=1.0, level=-18, shape=adsr(0.04, 0.2, -10, 0.1)))
    mix(v, 1, M(ratio=3.0, level=-30, shape=adsr(0.06, 0.4, -3, 0.1)))
    v.vibrato(10, 4.8, delay=0.5)

    # ---- F: plucked strings ---------------------------------------------------------------------------------------------
    B = "Plucked"
    v = L.add("NYLON GTR", B)        # a classical guitar: soft pluck, warm body
    pm(v, 0, M(ratio=1.0, level=-10, shape=perc2(-12, 0.12, 3.0, 0.25), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, shape=perc2(-6, 0.3, 4.0, 0.25), kf=SOFTTOP, vel=(2, 10)))
    pm(v, 1, M(ratio=3.0, level=-24, shape=perc(0.3, 0.2), kf=DARKER),
       M(ratio=2.0, level=-14, shape=perc(1.6, 0.25), kf=SOFTTOP))
    mix(v, 2, M("NOISE1", level=-32, shape=blip(0.015)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("STEEL GTR", B)        # bright strings, a pick
    pm(v, 0, M(ratio=1.0, level=-5, shape=perc2(-14, 0.15, 2.5, 0.25), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, shape=perc2(-8, 0.25, 4.0, 0.25), kf=SOFTTOP, vel=(2, 10)))
    pm(v, 1, M(ratio=3.0, level=-14, shape=perc(0.25, 0.2), kf=DARKER2),
       M(ratio=1.0, cents=4, level=-8, shape=perc2(-8, 0.25, 3.5, 0.25), kf=SOFTTOP))
    mix(v, 2, M("NOISE1", level=-28, shape=blip(0.01)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("12 STRING", B)        # paired courses, an octave string beside each
    pm(v, 0, M(ratio=1.0, level=-6, shape=perc2(-14, 0.15, 2.5, 0.25), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, shape=perc2(-8, 0.25, 4.0, 0.25), kf=SOFTTOP))
    pm(v, 1, M(ratio=2.0, level=-10, shape=perc2(-14, 0.15, 2.0, 0.25), kf=DARKER),
       M(ratio=2.0, cents=6, level=-4, shape=perc2(-8, 0.2, 3.0, 0.25), kf=SOFTTOP))
    pm(v, 2, M(ratio=1.0, level=-14, shape=perc(0.3, 0.2)), M(ratio=1.0, cents=-5, level=-6, shape=perc2(-8, 0.25, 3.5, 0.25)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("ARCHTOP GTR", B)      # a hollow-body jazz guitar: mellow, round
    pm(v, 0, M(ratio=1.0, level=-18, shape=perc2(-8, 0.2, 3.0, 0.2), kf=DARKER, vel=(1, 16)),
       M(ratio=1.0, shape=perc2(-10, 0.4, 5.0, 0.2), kf=SOFTTOP, vel=(2, 10)))
    mix(v, 1, M(ratio=2.0, level=-18, shape=perc(1.5, 0.2)), M(ratio=3.0, level=-26, shape=perc(0.6, 0.2)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("CLEAN ELEC", B)       # an electric guitar, clean, with a little shimmer
    pm(v, 0, M(ratio=1.0, level=-10, shape=perc2(-10, 0.2, 5.0, 0.15), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, shape=dict(env=[(0, 0.002), (-8, 0.4), (-30, 6.0), (None, 0.15)], sus=2), kf=SOFTTOP))
    pm(v, 1, M(ratio=4.0, level=-22, shape=perc(0.2, 0.15)),
       M(ratio=1.0, cents=5, level=-11, shape=dict(env=[(0, 0.002), (-8, 0.4), (-30, 6.0), (None, 0.15)], sus=2)))
    v.vibrato(4, 4.0, multi=True).rate_kf(PLUCK_RATES)

    v = L.add("HARP", B)             # a concert harp: soft attack, long ring
    pm(v, 0, M(ratio=1.0, level=-20, shape=perc(0.6, 1.2), kf=DARKER, vel=(1, 16)),
       M(ratio=1.0, shape=perc2(-6, 0.3, 4.5, 1.2), kf=SOFTTOP, vel=(2, 12)))
    mix(v, 1, M(ratio=2.0, level=-16, shape=perc(2.0, 1.0)), M(ratio=1.0, cents=3, level=-8, shape=perc2(-6, 0.3, 4.0, 1.2)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("SITARISH", B)         # a buzzing bridge and a bend up into the note
    pm(v, 0, M(ratio=5.0, level=-8, shape=perc2(-6, 0.5, 4.0, 0.3), kf=DARKER),
       M(ratio=1.0, shape=perc2(-6, 0.5, 4.5, 0.3)))
    ring(v, 1, M(ratio=7.0, level=-14, shape=perc(2.0, 0.3)), M(ratio=1.0, level=-8, shape=perc(3.0, 0.3)))
    mix(v, 2, M(ratio=2.0, level=-14, shape=perc(3.0, 0.3)), M(ratio=4.0, level=-20, shape=perc(3.0, 0.3)))
    v.pitch_env([(-1, 0), (0, 0.2)], wide=False).rate_kf(PLUCK_RATES)

    v = L.add("BANJO", B)            # a bright snap, a fast fall
    pm(v, 0, M(ratio=3.0, level=-10, shape=perc(0.12, 0.1), kf=DARKER),
       M(ratio=1.0, shape=perc2(-10, 0.08, 1.2, 0.12), kf=SOFTTOP))
    pm(v, 1, M(ratio=1.0, level=-6, shape=perc(0.2, 0.1)), M("SAW3", ratio=1.0, cents=6, level=-6, shape=perc2(-10, 0.1, 1.0, 0.12)))
    mix(v, 2, M("NOISE1", level=-26, shape=blip(0.01)))
    v.rate_kf(PLUCK_RATES)

    # ---- G: mallets -----------------------------------------------------------------------------------------------------
    B = "Mallets"
    v = L.add("MARIMBA", B)          # a wooden bar: the fourth partial, a soft mallet
    mix(v, 0, M(ratio=1.0, shape=perc(0.9, 0.3), kf=SOFTTOP, vel=(1, 10)), M(ratio=4.0, level=-10, shape=perc(0.18, 0.2), kf=DARKER))
    pm(v, 1, M(ratio=10.0, level=-16, shape=blip(0.02)), M(ratio=1.0, level=-10, shape=perc(0.15, 0.2)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("VIBRAPHONE", B)       # metal bars and a turning fan
    mix(v, 0, M(ratio=1.0, shape=perc(3.5, 0.6), kf=SOFTTOP, vel=(1, 10)), M(ratio=4.0, level=-14, shape=perc(0.6, 0.4), kf=DARKER))
    pm(v, 1, M(ratio=1.0, level=-26, shape=perc(0.3, 0.3)), M(ratio=1.0, cents=2, level=-6, shape=perc(3.0, 0.6)))
    v.tremolo(60, 5.2)
    for m in range(4):
        v.d[165 + m] = (v.d[165 + m] & 0xF8) | 7
    v.rate_kf(PLUCK_RATES)

    v = L.add("XYLOPHONE", B)        # a hard, short, bright bar
    mix(v, 0, M(ratio=1.0, shape=perc(0.35, 0.15), kf=SOFTTOP), M(ratio=3.0, level=-8, shape=perc(0.15, 0.1)))
    pm(v, 1, M(ratio=7.0, level=-12, shape=blip(0.015)), M(ratio=1.0, level=-6, shape=perc(0.1, 0.1)))
    v.octave(1).rate_kf(PLUCK_RATES)

    v = L.add("GLOCKENSPIEL", B)     # small steel bars, two octaves up
    mix(v, 0, M(ratio=1.0, shape=perc(1.8, 0.4), kf=SOFTTOP), M(ratio=2.76, level=-12, shape=perc(0.6, 0.3)))
    mix(v, 1, M(ratio=5.4, level=-20, shape=perc(0.3, 0.2)))
    v.octave(2).rate_kf(PLUCK_RATES).pitched = False

    v = L.add("KALIMBA", B)          # a thumb piano: a metal tongue on a box
    pm(v, 0, M(ratio=1.0, level=-22, shape=perc(0.3, 0.3)), M(ratio=1.0, shape=perc(1.2, 0.3), kf=SOFTTOP))
    mix(v, 1, M(ratio=5.4, level=-16, shape=perc(0.12, 0.1)), M(ratio=1.0, cents=8, level=-12, shape=perc(0.8, 0.3)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("STEEL PAN", B)        # a steel drum: the note and its octave and twelfth, a little swell
    mix(v, 0, M(ratio=1.0, shape=dict(env=[(-6, 0.004), (0, 0.04), (None, 1.4), (None, 0.3)], sus=2), kf=SOFTTOP),
        M(ratio=2.0, level=-6, shape=perc(0.8, 0.3)))
    pm(v, 1, M(ratio=1.0, level=-18, shape=perc(0.3, 0.3)), M(ratio=3.0, level=-14, shape=perc(0.5, 0.3)))
    v.rate_kf(PLUCK_RATES)

    v = L.add("LOG DRUM", B)         # a hollow wooden slit drum: a knock that drops a little
    mix(v, 0, M(ratio=1.0, shape=perc(0.5, 0.2)), M(ratio=2.4, level=-16, shape=perc(0.1, 0.1)))
    mix(v, 1, M(ratio=1.0, cents=2, level=-1, shape=perc(0.45, 0.2)), M(ratio=3.9, level=-20, shape=perc(0.05, 0.1)))
    v.pitch_env([(1, 0), (0, 0.05)], wide=True).rate_kf(PLUCK_RATES)

    v = L.add("CELESTA", B)          # hammered plates in a box: sweet, an octave up
    pm(v, 0, M(ratio=4.0, level=-20, shape=perc(0.2, 0.2), kf=DARKER), M(ratio=1.0, shape=perc(1.6, 0.4), kf=SOFTTOP))
    mix(v, 1, M(ratio=2.0, level=-16, shape=perc(0.6, 0.3)))
    v.octave(1).rate_kf(PLUCK_RATES)

    # ---- H: bells --------------------------------------------------------------------------------------------------------
    B = "Bells"
    v = L.add("TUBULAR BEL", B)      # orchestral chimes
    pm(v, 0, M(ratio=3.5, level=-12, shape=perc(2.0, 1.0)), M(ratio=1.0, shape=perc(6.0, 1.2)))
    mix(v, 1, M(ratio=2.76, level=-12, shape=perc(3.5, 1.0)), M(ratio=5.4, level=-18, shape=perc(1.5, 0.8)))
    v.pitched = False

    v = L.add("TOWER BELL", B)       # a cast bell: hum, strike, minor third, fifth, octave, all fading at their pace
    parts = [(0.5, -4, 9.0), (1.0, 0, 6.0), (1.19, -4, 4.0), (1.5, -8, 3.0), (2.0, -6, 3.0), (2.52, -12, 2.0),
             (2.66, -14, 1.6), (3.01, -16, 1.2)]
    for i, (r, lv, dec) in enumerate(parts):
        v.line(i // 2, "MIX")
        v.module(i, ratio=r, level=lv, **perc(dec, 1.5, a=0.003))
    v.octave(-1).pitched = False

    v = L.add("HANDBELLS", B)        # tuned to the twelfth, struck softly
    pm(v, 0, M(ratio=1.0, level=-18, shape=perc(0.5, 0.6)), M(ratio=1.0, shape=perc(3.0, 0.8), kf=SOFTTOP))
    mix(v, 1, M(ratio=3.0, level=-10, shape=perc(1.6, 0.6)), M(ratio=1.0, cents=3, level=-8, shape=perc(2.5, 0.8)))
    v.pitched = True

    v = L.add("MUSIC BOX", B)        # a comb plucked by a drum
    pm(v, 0, M(ratio=4.2, level=-16, shape=perc(0.15, 0.2)), M(ratio=1.0, shape=perc(1.5, 0.5)))
    mix(v, 1, M(ratio=3.0, level=-20, shape=perc(0.4, 0.3)))
    v.octave(1).pitched = False

    v = L.add("CRYSTAL", B)          # glassy, inharmonic, a shimmer between two of them
    pm(v, 0, M(ratio=7.1, level=-14, shape=perc(1.5, 1.0)), M(ratio=1.0, shape=perc(4.0, 1.5)))
    pm(v, 1, M(ratio=3.17, level=-18, shape=perc(1.0, 1.0)), M(ratio=1.0, cents=7, level=-6, shape=perc(3.5, 1.5)))
    v.pitched = False

    v = L.add("TEMPLE GONG", B)      # a large gong: it blooms after the strike and sinks a little
    pm(v, 0, M(ratio=1.41, level=-10, shape=dict(env=[(-14, 0.05), (0, 0.6), (None, 6.0), (None, 2.0)], sus=2)),
       M(ratio=1.0, shape=perc(8.0, 2.0, a=0.02)))
    mix(v, 1, M(ratio=2.32, level=-12, shape=perc(4.0, 2.0)), M(ratio=0.5, level=-10, shape=perc(8.0, 2.0)))
    v.octave(-1).pitch_env([(0, 0), (-1, 3.0)], wide=False).pitched = False

    v = L.add("WINE GLASS", B)       # a rubbed glass rim: slow, pure, singing
    mix(v, 0, M(ratio=1.0, shape=swell(0.4, 0.8)), M(ratio=2.32, level=-22, shape=swell(0.6, 0.8)))
    mix(v, 1, M(ratio=1.0, cents=4, level=-11, shape=swell(0.5, 0.8)))
    v.octave(1).vibrato(6, 3.0, multi=True).pitched = False

    v = L.add("TINY BELLS", B)       # small, high, sparkling
    pm(v, 0, M(ratio=3.5, level=-10, shape=perc(0.4, 0.3)), M(ratio=1.0, shape=perc(1.2, 0.4)))
    pm(v, 1, M(ratio=1.4, level=-14, shape=perc(0.6, 0.3)), M(ratio=2.0, level=-10, shape=perc(0.8, 0.4)))
    v.octave(2).pitched = False

    # ======================================== MEMORY 2 ========================================================
    # ---- A: bass -------------------------------------------------------------------------------------------------------
    B = "Bass"
    v = L.add("FINGER BASS", B)      # round, a soft pluck
    pm(v, 0, M(ratio=1.0, level=-12, shape=perc2(-10, 0.1, 2.5, 0.08), kf=DARKER, vel=(1, 18)),
       M(ratio=1.0, shape=perc2(-4, 0.4, 5.0, 0.08), vel=(2, 10)))
    mix(v, 1, M(ratio=2.0, level=-16, shape=perc(1.0, 0.08)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    v = L.add("PICK BASS", B)        # brighter, a pick's click
    pm(v, 0, M(ratio=1.0, level=-6, shape=perc2(-12, 0.08, 2.0, 0.08), kf=DARKER, vel=(1, 20)),
       M(ratio=1.0, shape=perc2(-5, 0.3, 4.0, 0.08)))
    pm(v, 1, M(ratio=3.0, level=-14, shape=blip(0.03)), M(ratio=1.0, level=-6, shape=perc(0.5, 0.08)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    v = L.add("SLAP BASS", B)        # a thumb's thump and a popped string
    pm(v, 0, M(ratio=1.0, level=-4, shape=perc2(-14, 0.06, 1.5, 0.08), kf=DARKER, vel=(1, 24)),
       M(ratio=1.0, shape=perc2(-6, 0.25, 3.0, 0.08)))
    pm(v, 1, M(ratio=3.0, level=-6, shape=perc(0.08, 0.06), vel=(1, 26)), M(ratio=2.0, level=-8, shape=perc(0.2, 0.08), vel=(4, 20)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    v = L.add("FRETLESS", B)         # a sliding, singing bass
    pm(v, 0, M(ratio=1.0, level=-16, shape=adsr(0.02, 0.6, -24, 0.1), kf=DARKER, vel=(1, 14)),
       M(ratio=1.0, shape=perc2(-6, 0.6, 6.0, 0.12)))
    mix(v, 1, M(ratio=2.0, level=-18, shape=perc(2.0, 0.12)))
    v.octave(-1).pitch_env([(-1, 0), (0, 0.1)], wide=False).vibrato(10, 5.0, delay=0.6, multi=True)

    v = L.add("UPRIGHT BAS", B)      # a double bass, plucked: woody thump
    pm(v, 0, M(ratio=1.0, level=-14, shape=perc(0.25, 0.12), kf=DARKER, vel=(1, 16)),
       M(ratio=1.0, shape=perc2(-8, 0.2, 2.5, 0.15)))
    mix(v, 1, M("NOISE1", level=-30, shape=blip(0.02)), M(ratio=2.0, level=-18, shape=perc(0.4, 0.12)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    v = L.add("MUTED BASS", B)       # palm-muted: short and dark
    pm(v, 0, M(ratio=1.0, level=-16, shape=perc(0.1, 0.06)), M(ratio=1.0, shape=perc(1.0, 0.06)))
    mix(v, 1, M(ratio=1.0, cents=3, level=-11, shape=perc(0.9, 0.06)), M(ratio=2.0, level=-14, shape=perc(0.35, 0.06)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    v = L.add("ROUND BASS", B)       # deep and full: fundamental and a touch of octave
    mix(v, 0, M(ratio=1.0, shape=perc2(-3, 0.5, 6.0, 0.1)), M(ratio=2.0, level=-14, shape=perc(1.5, 0.1)))
    pm(v, 1, M(ratio=1.0, level=-20, shape=perc(0.15, 0.1)), M(ratio=1.0, level=-10, shape=perc(0.6, 0.1)))
    v.octave(-1)

    v = L.add("FUNKY BASS", B)       # punchy, bright, quick
    pm(v, 0, M(ratio=1.0, level=-6, shape=perc2(-8, 0.1, 1.4, 0.06), kf=DARKER, vel=(1, 22)),
       M("SAW1", ratio=1.0, shape=perc2(-6, 0.15, 2.5, 0.06)))
    pm(v, 1, M(ratio=2.0, level=-14, shape=perc(0.12, 0.06)), M(ratio=1.0, level=-6, shape=perc(0.8, 0.06)))
    v.octave(-1).rate_kf(PLUCK_RATES)

    # ---- B: synth bass ----------------------------------------------------------------------------------------------------
    B = "Synth Bass"
    v = L.add("SAW BASS", B)         # two saws and a sub
    mix(v, 0, M("SAW5", ratio=1.0, cents=-6, shape=adsr(0.005, 0.5, -4, 0.06)), M("SAW4", ratio=1.0, cents=6, level=-10, shape=adsr(0.005, 0.5, -4, 0.06)))
    mix(v, 1, M(ratio=0.5, level=-6, shape=adsr(0.005, 0.5, -2, 0.06)))
    v.octave(-1).sub_ok = True

    v = L.add("SQUARE BASS", B)      # hollow, woody synth
    pm(v, 0, M(ratio=2.0, level=-8, shape=adsr(0.005, 0.3, -4, 0.06)), M(ratio=1.0, shape=adsr(0.005, 0.4, -2, 0.06)))
    mix(v, 1, M(ratio=0.5, level=-10, shape=adsr(0.005, 0.4, -2, 0.06)))
    v.octave(-1).sub_ok = True

    v = L.add("SWEEP BASS", B)       # a brightness that snaps shut, harder with velocity
    pm(v, 0, M(ratio=1.0, level=-2, shape=adsr(0.003, 0.18, -26, 0.06), vel=(1, 24)), M(ratio=1.0, shape=adsr(0.003, 0.5, -3, 0.06)))
    pm(v, 1, M(ratio=2.0, level=-8, shape=adsr(0.003, 0.12, -30, 0.06), vel=(1, 24)), M("SAW1", ratio=1.0, cents=8, level=-6, shape=adsr(0.003, 0.5, -3, 0.06)))
    v.octave(-1)

    v = L.add("SUB BASS", B)         # nearly a pure sine, felt more than heard
    mix(v, 0, M(ratio=1.0, shape=adsr(0.008, 0.5, -2, 0.08)), M(ratio=2.0, level=-22, shape=adsr(0.008, 0.5, -2, 0.08)))
    pm(v, 1, M(ratio=1.0, level=-18, shape=perc(0.06, 0.05)), M(ratio=1.0, level=-14, shape=perc(0.1, 0.05)))
    v.octave(-1)

    v = L.add("GROWL BASS", B)       # metallic, aggressive
    pm(v, 0, M(ratio=1.0, level=-3, shape=adsr(0.005, 0.4, -6, 0.06), vel=(1, 14)), M(ratio=1.0, shape=adsr(0.004, 0.4, -2, 0.06)))
    pm(v, 1, M(ratio=3.0, level=-10, shape=adsr(0.005, 0.3, -10, 0.06)), M(ratio=1.0, cents=-7, level=-4, shape=adsr(0.004, 0.4, -2, 0.06)))
    v.octave(-1)

    v = L.add("ZAP BASS", B)         # a laser-like drop into each note
    pm(v, 0, M(ratio=1.0, level=-8, shape=adsr(0.003, 0.2, -16, 0.06)), M(ratio=1.0, shape=adsr(0.003, 0.5, -3, 0.06)))
    mix(v, 1, M(ratio=0.5, level=-8, shape=adsr(0.003, 0.5, -3, 0.06)))
    v.octave(-1).pitch_env([(12, 0), (0, 0.05)], wide=True).sub_ok = True

    v = L.add("OCTAVE BASS", B)      # two octaves plucked together
    pm(v, 0, M(ratio=1.0, level=-8, shape=perc(0.2, 0.06)), M(ratio=1.0, shape=perc2(-4, 0.4, 3.0, 0.06)))
    pm(v, 1, M(ratio=2.0, level=-10, shape=perc(0.15, 0.06)), M(ratio=2.0, level=-6, shape=perc2(-6, 0.3, 2.0, 0.06)))
    v.octave(-1)

    v = L.add("HOLLOW BASS", B)      # ring-modulated, a little vocal
    ring(v, 0, M(ratio=2.0, level=-6, shape=adsr(0.005, 0.4, -6, 0.06)), M(ratio=1.0, shape=adsr(0.005, 0.4, -2, 0.06)))
    pm(v, 1, M(ratio=1.0, level=-16, shape=adsr(0.005, 0.3, -12, 0.06)), M(ratio=1.0, level=-6, shape=adsr(0.005, 0.4, -2, 0.06)))
    v.octave(-1)

    # ---- C: leads --------------------------------------------------------------------------------------------------------
    B = "Leads"
    v = L.add("SAW LEAD", B)         # fat and bright
    mix(v, 0, M("SAW5", ratio=1.0, cents=-7, shape=adsr(0.01, 0.3, -2, 0.1)), M("SAW5", ratio=1.0, cents=7, level=-10, shape=adsr(0.01, 0.3, -2, 0.1)))
    mix(v, 1, M("SAW4", ratio=2.0, cents=3, level=-6, shape=adsr(0.01, 0.3, -2, 0.1)), M("SAW3", ratio=0.5, level=-14, shape=adsr(0.01, 0.3, -2, 0.1)))
    v.vibrato(14, 5.6, delay=0.4)

    v = L.add("SQUARE LEAD", B)      # hollow and soft-edged
    pm(v, 0, M(ratio=2.0, level=-7, shape=adsr(0.01, 0.3, -2, 0.1)), M(ratio=1.0, shape=adsr(0.01, 0.3, -2, 0.1)))
    pm(v, 1, M(ratio=2.0, level=-9, shape=adsr(0.01, 0.3, -2, 0.1)), M(ratio=1.0, cents=8, level=-11, shape=adsr(0.01, 0.3, -2, 0.1)))
    v.vibrato(14, 5.4, delay=0.4)

    v = L.add("SCREAMER", B)         # a piercing lead that grows edgier as it holds
    pm(v, 0, M(ratio=1.0, level=-10, shape=dict(env=[(-6, 0.01), (0, 1.2), (None, 0.1)], sus=1), kf=DARKER), M(ratio=1.0, shape=adsr(0.01, 0.3, -1, 0.1)))
    ring(v, 1, M(ratio=2.0, level=-8, shape=adsr(0.01, 0.3, -2, 0.1)), M(ratio=1.0, cents=6, level=-6, shape=adsr(0.01, 0.3, -2, 0.1)))
    v.vibrato(20, 6.0, delay=0.5)

    v = L.add("SINE LEAD", B)        # a soft whistle
    mix(v, 0, M(ratio=1.0, shape=adsr(0.03, 0.3, -1, 0.15)), M("NOISE2", ratio=1.0, level=-26, shape=adsr(0.02, 0.2, -12, 0.1)))
    mix(v, 1, M(ratio=2.0, level=-24, shape=adsr(0.03, 0.3, -1, 0.15)))
    v.vibrato(16, 5.2, delay=0.3)

    v = L.add("OVERDRIVE", B)        # a distorted guitar lead: stacked phase modulation
    pm(v, 0, M(ratio=1.0, level=-8, shape=adsr(0.005, 0.5, -4, 0.1)), M(ratio=1.0, level=-6, shape=adsr(0.005, 0.5, -4, 0.1)))
    v.line(0, "PHASE", ext=True)
    pm(v, 1, M(ratio=2.0, level=-12, shape=adsr(0.005, 0.5, -6, 0.1)), M("SAW3", ratio=1.0, shape=adsr(0.005, 0.5, -2, 0.12)))
    pm(v, 2, M(ratio=1.0, level=-10, shape=adsr(0.005, 0.5, -4, 0.1)), M(ratio=1.0, cents=-6, level=-6, shape=adsr(0.005, 0.5, -2, 0.12)))
    v.vibrato(12, 5.6, delay=0.6)

    v = L.add("8-BIT LEAD", B)       # a thin square from an old game, quick vibrato
    pm(v, 0, M(ratio=2.0, level=-4, shape=organ(0.002, 0.04)), M(ratio=1.0, shape=organ(0.002, 0.04)))
    v.octave(1).vibrato(18, 9.0, delay=0.25)

    v = L.add("BRASSY LEAD", B)      # a lead that blares
    for l, c, lv in ((0, -5, 0), (1, 5, -10)):
        pm(v, l, M(ratio=1.0, level=-6, shape=adsr(0.05, 0.4, -8, 0.1), vel=(1, 16)), M("SAW2", ratio=1.0, cents=c, level=lv, shape=adsr(0.02, 0.3, -2, 0.1)))
    v.pitch_env([(-1, 0), (0, 0.06)], wide=False).vibrato(14, 5.6, delay=0.5)

    v = L.add("WAH LEAD", B)         # a brightness that opens like a pedal
    pm(v, 0, M(ratio=1.0, level=-4, shape=dict(env=[(-30, 0.01), (0, 0.25), (-12, 0.4), (None, 0.1)], sus=2)), M("SAW1", ratio=1.0, shape=adsr(0.01, 0.3, -2, 0.1)))
    pm(v, 1, M(ratio=3.0, level=-10, shape=dict(env=[(-30, 0.01), (0, 0.3), (-14, 0.4), (None, 0.1)], sus=2)), M(ratio=1.0, cents=6, level=-6, shape=adsr(0.01, 0.3, -2, 0.1)))
    v.vibrato(12, 5.4, delay=0.5)

    # ---- D: pads -------------------------------------------------------------------------------------------------------
    B = "Pads"
    v = L.add("WARM PAD", B)
    mix(v, 0, M("SAW1", ratio=1.0, cents=-6, shape=swell(0.7, 1.6)), M("SINE", ratio=1.0, cents=5, level=-10, shape=swell(0.8, 1.8)))
    mix(v, 1, M("SAW1", ratio=2.0, cents=8, level=-12, shape=swell(0.9, 1.6)), M("SINE", ratio=2.0, cents=-4, level=-22, shape=swell(1.0, 1.8)))
    mix(v, 2, M("SINE", ratio=0.5, level=-8, shape=swell(0.9, 1.8)))
    v.vibrato(6, 4.0, multi=True).sub_ok = True

    v = L.add("ANALOG PAD", B)       # saws whose brightness slowly opens
    for l, c in ((0, -9), (1, 9)):
        pm(v, l, M(ratio=1.0, level=-6, shape=dict(env=[(-24, 0.3), (-6, 2.5), (None, 1.5)], sus=1), kf=DARKER),
           M("SAW2", ratio=1.0, cents=c, shape=swell(0.5, 1.5)))
    mix(v, 2, M("SAW1", ratio=2.0, cents=4, level=-12, shape=swell(0.8, 1.5)))
    v.vibrato(5, 3.6, multi=True)

    v = L.add("SILK PAD", B)         # smooth, an octave shimmer
    mix(v, 0, M(ratio=1.0, cents=-5, shape=swell(0.6, 1.5)), M("SAW1", ratio=1.0, cents=5, level=-10, shape=swell(0.7, 1.5)))
    mix(v, 1, M(ratio=2.0, cents=-3, level=-10, shape=swell(0.9, 1.6)), M(ratio=2.0, cents=9, level=-20, shape=swell(1.0, 1.6)))
    v.vibrato(6, 4.5, multi=True)

    v = L.add("SWEEP PAD", B)        # the brightness rises and falls by itself
    for l, c in ((0, -6), (1, 7)):
        pm(v, l, M(ratio=1.0, level=-2, shape=dict(env=[(-30, 0.2), (0, 1.8), (-20, 2.5), (-8, 2.5), (None, 1.5)], sus=3), kf=DARKER),
           M("SAW1", ratio=1.0, cents=c, shape=swell(0.6, 1.6)))
    v.vibrato(5, 4.0, multi=True)

    v = L.add("HOLLOW PAD", B)       # odd harmonics, distant
    for l, c, lv in ((0, -6, 0), (1, 6, -11)):
        pm(v, l, M(ratio=2.0, level=-12, shape=swell(0.8, 1.5)), M(ratio=1.0, cents=c, level=lv, shape=swell(0.8, 1.6)))
    v.vibrato(6, 4.2, multi=True)

    v = L.add("NIGHT PAD", B)        # dark and deep
    mix(v, 0, M(ratio=1.0, cents=-4, shape=swell(1.0, 2.0)), M(ratio=0.5, level=-4, shape=swell(1.2, 2.2)))
    pm(v, 1, M(ratio=1.0, level=-22, shape=swell(1.5, 2.0)), M(ratio=1.0, cents=6, level=-4, shape=swell(1.2, 2.0)))
    v.vibrato(4, 3.5, multi=True).sub_ok = True

    v = L.add("MOVING PAD", B)       # slowly beating and breathing
    mix(v, 0, M("SAW1", ratio=1.0, cents=-14, shape=swell(0.6, 1.6), amp_sens=7), M("SAW1", ratio=1.0, cents=13, shape=swell(0.6, 1.6)))
    pm(v, 1, M(ratio=3.0, level=-20, shape=swell(1.0, 1.6), amp_sens=7), M(ratio=1.0, cents=2, level=-4, shape=swell(0.8, 1.6)))
    v.tremolo(55, 0.6, multi=True).vibrato(6, 0.4, wave="TRI")

    v = L.add("BOWED PAD", B)        # strings and voices blended, long
    mix(v, 0, M("SAW2", ratio=1.0, cents=-7, shape=swell(0.5, 1.8)), M("SAW2", ratio=1.0, cents=7, level=-11, shape=swell(0.5, 1.8)))
    mix(v, 1, M(ratio=2.0, shape=swell(0.9, 2.0), level=-10), M("NOISE2", ratio=3.0, level=-26, shape=swell(0.9, 1.6)))
    v.vibrato(9, 5.0, delay=0.8, multi=True)

    # ---- E: ethereal ------------------------------------------------------------------------------------------------------
    B = "Ethereal"
    v = L.add("STARDUST", B)         # a glittering strike over a slow glow
    pm(v, 0, M(ratio=3.5, level=-12, shape=perc(1.0, 1.5)), M(ratio=2.0, level=-6, shape=perc(2.5, 2.0)))
    mix(v, 1, M(ratio=1.0, shape=swell(1.2, 2.5)), M(ratio=1.0, cents=9, level=-11, shape=swell(1.5, 2.5)))
    v.vibrato(5, 3.0, multi=True).pitched = False

    v = L.add("AURORA", B)           # a slow, shifting curtain of high partials
    mix(v, 0, M(ratio=1.0, shape=swell(2.0, 3.0)), M(ratio=3.0, cents=6, level=-16, shape=swell(3.0, 3.0), amp_sens=7))
    mix(v, 1, M(ratio=2.0, cents=-6, level=-10, shape=swell(2.5, 3.0), amp_sens=7), M(ratio=5.0, cents=4, level=-22, shape=swell(3.5, 3.0), amp_sens=7))
    v.tremolo(99, 0.3, multi=True).vibrato(5, 0.25)

    v = L.add("GLASS PAD", B)        # a crystalline sustained tone
    pm(v, 0, M(ratio=3.5, level=-20, shape=swell(0.6, 2.0)), M(ratio=1.0, shape=swell(0.4, 2.0)))
    pm(v, 1, M(ratio=7.0, level=-24, shape=swell(0.8, 2.0)), M(ratio=1.0, cents=8, level=-4, shape=swell(0.5, 2.0)))
    v.vibrato(5, 4.0, multi=True).pitched = False

    v = L.add("HALO", B)             # a soft ring of voices around the note
    mix(v, 0, M(ratio=1.0, shape=swell(1.0, 2.5)), M("NOISE2", ratio=2.0, level=-24, shape=swell(1.2, 2.5)))
    mix(v, 1, M(ratio=2.0, cents=7, level=-9, shape=swell(1.4, 2.5)), M(ratio=3.0, cents=-5, level=-16, shape=swell(1.6, 2.5)))
    v.vibrato(8, 4.6, delay=1.0, multi=True)

    v = L.add("SHIMMER", B)          # fast beating high octaves on a calm base
    mix(v, 0, M(ratio=1.0, shape=swell(0.8, 2.5)), M(ratio=4.0, cents=-12, level=-18, shape=swell(1.5, 2.5)))
    mix(v, 1, M(ratio=4.0, cents=12, level=-18, shape=swell(1.5, 2.5)), M(ratio=2.0, cents=3, level=-10, shape=swell(1.0, 2.5)))
    v.vibrato(4, 3.0, multi=True)

    v = L.add("NEBULA", B)           # dark, inharmonic, drifting
    pm(v, 0, M(ratio=1.41, level=-16, shape=swell(2.0, 3.0), amp_sens=7), M(ratio=1.0, shape=swell(1.5, 3.0)))
    mix(v, 1, M(ratio=0.5, cents=5, level=-6, shape=swell(2.0, 3.0)), M("NOISE2", ratio=1.0, level=-24, shape=swell(2.5, 3.0)))
    v.tremolo(99, 0.2, multi=True).vibrato(8, 0.15).pitched = False

    v = L.add("MORNING MIST", B)     # airy and pale
    mix(v, 0, M("NOISE2", ratio=1.0, level=-6, shape=swell(1.0, 2.0)), M(ratio=1.0, level=-4, shape=swell(1.4, 2.0)))
    mix(v, 1, M("NOISE2", ratio=2.0, level=-14, shape=swell(1.2, 2.0)), M(ratio=2.0, cents=5, level=-14, shape=swell(1.6, 2.0)))
    v.vibrato(6, 3.5, multi=True).pitched = False

    v = L.add("CELESTIAL", B)        # bells and a choir far away
    pm(v, 0, M(ratio=2.0, level=-16, shape=perc(1.5, 2.0)), M(ratio=1.0, shape=perc(3.5, 2.5)))
    mix(v, 1, M(ratio=1.0, level=-11, shape=swell(1.5, 3.0)), M(ratio=2.0, cents=-6, level=-10, shape=swell(1.8, 3.0)))
    v.vibrato(7, 4.4, delay=1.2, multi=True)

    # ---- F: choir and voices ----------------------------------------------------------------------------------------------
    B = "Choir"
    def voices(v, harmonics, a=0.35, r=0.8, breath=-24, detune=(-6, 7)):
        """a choir: the fundamental and formant harmonics [(ratio, dB)] in two detuned groups, with breath."""
        pm(v, 0, M(ratio=1.0, level=-22, shape=swell(a, r)), M(ratio=1.0, cents=detune[0], shape=swell(a, r)))
        mix(v, 1, M(ratio=1.0, cents=detune[1], level=-11, shape=swell(a * 1.2, r)),
            M("NOISE2", ratio=harmonics[0][0], level=breath, shape=swell(a, r)))
        for i, (h, lv) in enumerate(harmonics[:4]):
            v.line(2 + i // 2, "MIX")
            v.module(4 + i, ratio=h, cents=detune[i % 2] / 2, level=lv, kf=[(48, 0), (72, -6), (96, -14)], **swell(a * 1.1, r))
    v = L.add("AAH CHOIR", B)        # open vowel: the formants of "ah"
    voices(v, [(3.0, -8), (4.0, -10), (2.0, -9), (9.0, -22)])
    v.vibrato(10, 5.0, delay=0.4, multi=True)

    v = L.add("OOH CHOIR", B)        # rounded vowel: little above the octave
    voices(v, [(2.0, -10), (3.0, -18), (1.0, -6), (5.0, -30)], breath=-28)
    v.vibrato(9, 4.8, delay=0.4, multi=True)

    v = L.add("MALE CHOIR", B)       # an octave down, darker
    voices(v, [(2.0, -6), (3.0, -9), (5.0, -16), (7.0, -22)])
    v.octave(-1).vibrato(9, 4.6, delay=0.5, multi=True)

    v = L.add("HIGH VOICES", B)      # sopranos, light
    voices(v, [(2.0, -12), (3.0, -20), (1.0, -4), (4.0, -26)], a=0.3, breath=-26)
    v.octave(1).vibrato(12, 5.4, delay=0.4, multi=True)

    v = L.add("VOCAL PAD", B)        # a synthetic choir, slow and wide
    voices(v, [(3.0, -10), (2.0, -8), (5.0, -20), (4.0, -14)], a=0.9, r=1.6, detune=(-7, 8))
    v.vibrato(6, 4.0, multi=True)

    v = L.add("WHISPERS", B)         # breath alone, at the note's pitch
    mix(v, 0, M("NOISE2", ratio=1.0, shape=swell(0.5, 1.0), amp_sens=4), M("NOISE2", ratio=2.0, level=-6, shape=swell(0.6, 1.0)))
    mix(v, 1, M("NOISE2", ratio=3.0, level=-10, shape=swell(0.7, 1.0), amp_sens=4), M(ratio=1.0, level=-24, shape=swell(0.6, 1.0)))
    v.tremolo(80, 1.2, multi=True).pitched = False

    v = L.add("DOO VOICE", B)        # a short sung syllable
    pm(v, 0, M(ratio=1.0, level=-18, shape=adsr(0.02, 0.4, -8, 0.15)), M(ratio=1.0, shape=adsr(0.02, 0.5, -6, 0.15)))
    mix(v, 1, M(ratio=2.0, level=-12, shape=adsr(0.02, 0.4, -8, 0.15)), M("NOISE2", ratio=1.0, level=-26, shape=perc(0.05, 0.05)))
    v.pitch_env([(-1, 0), (0, 0.05)], wide=False).vibrato(10, 5.2, delay=0.4)

    v = L.add("HUMMING", B)          # closed lips: mostly the fundamental
    mix(v, 0, M(ratio=1.0, shape=swell(0.25, 0.4)), M(ratio=2.0, level=-16, shape=swell(0.3, 0.4)))
    pm(v, 1, M(ratio=1.0, level=-26, shape=swell(0.3, 0.4)), M(ratio=1.0, cents=5, level=-11, shape=swell(0.3, 0.4)))
    v.vibrato(8, 5.0, delay=0.5)

    # ---- G: percussion (each key plays the drum: most of them at a fixed pitch) -----------------------------------------
    B = "Percussion"
    v = L.add("KICK DRUM", B, pitched=False)
    mix(v, 0, M(ratio=0.25, shape=perc(0.35, 0.3)), M("NOISE1", level=-18, shape=blip(0.006)))
    pm(v, 1, M(ratio=0.25, level=-14, shape=blip(0.03)), M(ratio=0.25, level=-6, shape=perc(0.15, 0.2)))
    v.pitch_env([(24, 0), (0, 0.05)], wide=True)

    v = L.add("SNARE DRUM", B, pitched=False)
    pm(v, 0, M("NOISE1", level=-2, shape=perc(0.18, 0.18)), M(hz=3800, shape=perc(0.2, 0.2)))
    mix(v, 1, M(hz=190, level=-4, shape=perc(0.12, 0.1)), M(hz=330, level=-10, shape=perc(0.06, 0.05)))
    mix(v, 2, M("NOISE1", level=-10, shape=perc(0.12, 0.12)))

    v = L.add("CLOSED HAT", B, pitched=False)
    pm(v, 0, M("NOISE1", shape=perc(0.06, 0.05)), M(hz=8500, shape=perc(0.06, 0.05)))
    pm(v, 1, M("NOISE1", shape=perc(0.04, 0.04)), M(hz=11000, level=-4, shape=perc(0.04, 0.04)))
    pm(v, 2, M("NOISE1", shape=perc(0.05, 0.05)), M(hz=6800, level=-2, shape=perc(0.05, 0.05)))
    pm(v, 3, M("NOISE1", shape=perc(0.035, 0.04)), M(hz=9600, level=-3, shape=perc(0.035, 0.04)))

    v = L.add("OPEN HAT", B, pitched=False)
    pm(v, 0, M("NOISE1", shape=perc(0.7, 0.4)), M(hz=8500, shape=perc(0.7, 0.4)))
    pm(v, 1, M("NOISE1", shape=perc(0.5, 0.3)), M(hz=11000, level=-4, shape=perc(0.5, 0.3)))

    v = L.add("TOM TOM", B, pitched=False)   # tuned by the key
    mix(v, 0, M(ratio=0.5, shape=perc(0.5, 0.3)), M("NOISE1", level=-22, shape=perc(0.06, 0.05)))
    pm(v, 1, M(ratio=0.5, level=-16, shape=blip(0.04)), M(ratio=0.5, level=-8, shape=perc(0.2, 0.2)))
    v.pitch_env([(5, 0), (0, 0.25)], wide=True)

    v = L.add("CONGA", B, pitched=False)
    pm(v, 0, M(ratio=1.6, level=-14, shape=blip(0.02)), M(ratio=0.5, shape=perc(0.3, 0.2)))
    mix(v, 1, M("NOISE1", level=-24, shape=blip(0.012)), M(ratio=0.5, cents=3, shape=perc(0.25, 0.2)))
    pm(v, 2, M(ratio=1.6, level=-18, shape=blip(0.02)), M(ratio=0.5, cents=-2, level=-2, shape=perc(0.3, 0.2)))
    v.pitch_env([(2, 0), (0, 0.06)], wide=True)

    v = L.add("HAND CLAP", B, pitched=False)  # a few hands, not quite together
    burst = dict(env=[(0, 0.001), (None, 0.012), (-3, 0.001), (None, 0.012), (-2, 0.001), (None, 0.25), (None, 0.2)], sus=5)
    pm(v, 0, M("NOISE1", shape=burst), M(hz=1300, shape=burst))
    pm(v, 1, M("NOISE1", shape=burst), M(hz=2200, level=-4, shape=burst))
    pm(v, 2, M("NOISE1", shape=burst), M(hz=1700, level=-2, shape=burst))

    v = L.add("WOOD BLOCK", B, pitched=False)
    mix(v, 0, M(ratio=2.0, shape=perc(0.08, 0.06)), M(ratio=5.5, level=-14, shape=perc(0.03, 0.03)))
    mix(v, 1, M(ratio=2.0, cents=4, shape=perc(0.1, 0.06)), M(ratio=3.1, level=-12, shape=perc(0.04, 0.03)))

    # ---- H: effects ------------------------------------------------------------------------------------------------------
    B = "Effects"
    v = L.add("WIND", B, pitched=False)       # gusts at the key's pitch: low keys a gale, high a whistle
    mix(v, 0, M("NOISE2", ratio=1.0, shape=swell(1.5, 2.0), amp_sens=7), M("NOISE2", ratio=1.5, level=-4, shape=swell(2.0, 2.0)))
    mix(v, 1, M("NOISE2", ratio=2.2, level=-8, shape=swell(2.5, 2.0), amp_sens=7))
    v.tremolo(99, 0.25, multi=True).vibrato(60, 0.2, multi=True)

    v = L.add("SURF", B, pitched=False)       # a wave arriving and drawing back
    pm(v, 0, M("NOISE1", shape=dict(env=[(0, 1.5), (-20, 3.0), (None, 2.0)], sus=1)),
       M(hz=1500, shape=dict(env=[(0, 1.6), (-18, 3.0), (None, 2.0)], sus=1)))
    mix(v, 1, M("NOISE1", level=-8, shape=dict(env=[(0, 1.8), (-24, 3.0), (None, 2.0)], sus=1)))

    v = L.add("LASER", B, pitched=False)
    pm(v, 0, M(ratio=1.0, level=-8, shape=perc(0.3, 0.1)), M(ratio=2.0, shape=perc(0.35, 0.1)))
    pm(v, 1, M(ratio=1.0, level=-12, shape=perc(0.3, 0.1)), M(ratio=2.0, cents=5, shape=perc(0.35, 0.1)))
    mix(v, 2, M(ratio=1.0, shape=perc(0.3, 0.1)), M(ratio=3.0, level=-6, shape=perc(0.25, 0.1)))
    v.pitch_env([(48, 0), (0, 0.25)], wide=True)

    v = L.add("TWO TONE", B, pitched=False)   # a siren
    pm(v, 0, M(ratio=1.0, level=-14, shape=organ(0.05, 0.2)), M("SAW2", ratio=1.0, shape=organ(0.05, 0.2)))
    mix(v, 1, M("SAW1", ratio=2.0, level=-6, shape=organ(0.05, 0.2)), M(ratio=1.0, shape=organ(0.05, 0.2)))
    v.octave(1).vibrato(200, 0.9, wave="SQUARE")

    v = L.add("UFO", B, pitched=False)        # a warbling hover
    pm(v, 0, M(ratio=1.5, level=-10, shape=swell(0.3, 0.6)), M(ratio=1.0, shape=swell(0.3, 0.6)))
    mix(v, 1, M(ratio=2.01, level=-10, shape=swell(0.3, 0.6)))
    v.vibrato(200, 7.0).octave(1)

    v = L.add("DROPLETS", B, pitched=False)   # water drops: a quick rising blip
    mix(v, 0, M(ratio=1.0, shape=perc(0.1, 0.08)), M(ratio=2.0, level=-12, shape=perc(0.06, 0.05)))
    mix(v, 1, M(ratio=1.0, cents=3, shape=perc(0.12, 0.08)))
    v.octave(1).pitch_env([(-12, 0), (0, 0.04)], wide=True)

    v = L.add("THUNDER", B, pitched=False)    # a crack and a long rumble
    pm(v, 0, M("NOISE1", shape=dict(env=[(0, 0.01), (-10, 0.3), (-16, 1.0), (None, 5.0), (None, 2.0)], sus=3)),
       M(hz=90, shape=dict(env=[(0, 0.05), (-6, 0.8), (None, 5.5), (None, 2.0)], sus=2)))
    mix(v, 1, M("NOISE1", level=-6, shape=perc(0.4, 0.3)))

    v = L.add("HEARTBEAT", B, pitched=False)  # lub-dub
    beat = dict(env=[(0, 0.004), (None, 0.12), (-4, 0.004), (None, 0.2)], sus=None)
    mix(v, 0, M(ratio=0.25, shape=beat), M(ratio=0.5, level=-12, shape=beat))
    mix(v, 1, M(ratio=0.25, cents=2, shape=beat), M(ratio=0.75, level=-16, shape=beat))
    v.pitch_env([(3, 0), (0, 0.06)], wide=True)

    assert len(L.voices) == 128, len(L.voices)
    return L.voices


# ---- level, checks, files ----------------------------------------------------------------------------------------------
TARGET = {"Pads": -25.0, "Ethereal": -25.5, "Choir": -25.0, "Percussion": -23.0, "Effects": -24.0, "Bells": -24.0}
DEFAULT_TARGET = -24.0                           # the loudest 100 ms at C4, velocity 100 (typical VZ voices: -25..-21)
MOVES = {"TINE EP", "REED EP", "ROCK ORGAN", "GOSPEL ORGN", "THEATRE ORG", "TREMOLO STR", "VIBRAPHONE", "BLUES HARP",
         "MOVING PAD", "SWEEP PAD", "AURORA", "NEBULA", "WHISPERS", "WIND", "SURF", "TWO TONE", "UFO", "SCREAMER",
         "WAH LEAD", "ANALOG PAD"}          # a level that moves on purpose (tremolo, a rotor, a sweep)


def level(v, measure):
    """Set the heard modules' ENV DEPTH so the voice is as loud as the others (its timbre stays: the modulators keep
    their levels)."""
    want = v.target or TARGET.get(v.bank, DEFAULT_TARGET)
    heard = sorted(v.heard())
    for _ in range(4):
        a = measure.analyse(v.d)
        err = want - a["rms"]
        if abs(err) < 0.5:
            break
        units = int(round(err / 0.75))
        if a["held"] > -40:              # a held sound: not past full depth, so its balance (and any beating) stays
            units = min(units, min(v.depth(m) for m in heard))
        if not units:
            break
        for m in heard:
            v.set_depth(m, v.depth(m) - units)
    return measure.analyse(v.d), want


def checks(v, a, want, measure):
    out = []
    maxed = any(v.depth(m) == 0 for m in v.heard())         # its main module as loud as it goes: a short hit, with
    short = maxed and a["held"] < -40 and (a["rms"] > want - 3 or a["peak"] > -14)   # its peak where the others' are
    if abs(a["rms"] - want) > 1.5 and not short:
        out.append("level %.1f dB (want %.1f)" % (a["rms"], want))
    if v.pitched and not v.sub_ok and (a["harm"] < 0.5 or a["sub"] > 0.2):
        out.append("pitch: on the note's harmonics %.2f, an octave down %.2f" % (a["harm"], a["sub"]))
    if a["wobble"] > 8 and bytes(v.d[322:334]).decode().strip() not in MOVES:
        out.append("the level swings %.0f dB while held (detuned modules cancelling?)" % a["wobble"])
    if a["end"] > -50:
        out.append("still sounding 3 s after the key up (%.0f dB)" % a["end"])
    peak = measure.chord_peak(v.d)
    if peak > -0.3:
        out.append("a six-note chord reaches full scale (%.1f dB)" % peak)
    lo, hi = measure.key_balance(v.d)
    if v.bank not in ("Percussion", "Effects") and (abs(lo) > 12 or abs(hi) > 12):
        out.append("C2 %+.0f dB, C6 %+.0f dB against C4" % (lo, hi))
    return out, peak, lo, hi


def demo(voices, path, measure):
    """A WAV of a bank: each voice plays a chord and a short phrase."""
    import numpy as np
    import wave
    parts = []
    for v in voices:
        if v.bank == "Percussion":
            ev = [(i * 0.25, 60, 110 - 20 * (i % 2)) for i in range(6)] + [(i * 0.25 + 0.2, 60, 0) for i in range(6)]
            t = 2.0
        else:
            low = -12 if v.bank in ("Bass", "Synth Bass") else 0
            chord = [(0, 60 + low, 100), (0, 64 + low, 96), (0, 67 + low, 92), (1.4, 60 + low, 0), (1.4, 64 + low, 0),
                     (1.4, 67 + low, 0)]
            mel = [60, 62, 64, 67, 72]
            ev = chord + [(2.2 + 0.3 * i, n + low, 100) for i, n in enumerate(mel)] + \
                 [(2.2 + 0.3 * i + 0.27, n + low, 0) for i, n in enumerate(mel[:-1])] + [(4.2, mel[-1] + low, 0)]
            t = 5.6
        ev.sort()
        parts.append(measure.render(v.d, t, ev))
        parts.append(np.zeros(int(0.3 * measure.FS)))
    x = np.concatenate(parts)
    pcm = (np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(measure.FS)
        w.writeframes(pcm.tobytes())


def main():
    import measure
    voices = build()
    names = [bytes(v.d[322:334]).decode() for v in voices]
    assert len(set(names)) == 128, "two voices share a name"
    wavdir = os.path.join(ROOT, "build", "voices")
    os.makedirs(wavdir, exist_ok=True)
    problems = 0
    for k, v in enumerate(voices):
        a, want = level(v, measure)
        bad, peak, lo, hi = checks(v, a, want, measure)
        slot = "%d:%s-%d" % (k // 64 + 1, "ABCDEFGH"[k % 64 // 8], k % 8 + 1)
        print("%-6s %-11s %s chord %5.1f C2 %+4.0f C6 %+4.0f" % (slot, v.bank, measure.row(names[k], a), peak, lo, hi))
        for b in bad:
            print("       ! " + b)
        problems += len(bad)
    for i in range(2):
        mem = voices[64 * i: 64 * i + 64]
        path = os.path.join(ROOT, "assets", "banks", "VZ-riban-%d.syx" % (i + 1))
        open(path, "wb").write(memory_syx([v.d for v in mem]))
        print("->", os.path.relpath(path, ROOT))
        for b in range(8):
            bank = mem[8 * b: 8 * b + 8]
            demo(bank, os.path.join(wavdir, "%d%s-%s.wav" % (i + 1, "ABCDEFGH"[b], bank[0].bank.replace(" ", "-").replace("&", "and"))), measure)
    print("-> build/voices/*.wav (a demo of each bank)")
    print("%d problems" % problems)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
