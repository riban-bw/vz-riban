# SPDX-License-Identifier: GPL-3.0-only
"""Make VZ-1 voices in musical units: frequency ratios, dB, seconds, cents, Hz.

The bytes are the VZ-1's 336-byte voice (docs/VZ1-DATA.md), with the meanings the firmware's engine gives them
(firmware/src/vz_engine.h, tools/gen_vz_tables.py):

  level      a module's level and its envelope's levels are attenuations of 0.75 dB a unit; an envelope moves
             linearly in dB (display 99 = 0 dB, 1 = -73.5 dB, 0 = off)
  rate       internal rate r sweeps the whole level range (127 units) in 40 * 2^(-r / 8.64) s
  PHASE      M1 modulates M2's phase: a full-scale M1 moves it +-2 cycles (so -20 dB ~ index 1.3 rad)
  RING       M2 + M1 x M2;  MIX  M1 + M2;  EXT PHASE  a line is not heard but is the phase of the next line's M2
  release    a key up starts the step after the SUSTAIN step; without one, the envelope just runs on
  vibrato    internal depth 127 = +-2 semitones; rate 0.05 .. 30 Hz; delay 0 .. 6 s

Each value is rounded to one the VZ-1's own panel can set (rates and LFO values: display 0..99).
"""
import math

VOICE_LEN = 336
WAVES = {"SINE": 0, "SAW1": 1, "SAW2": 2, "SAW3": 3, "SAW4": 4, "SAW5": 5, "NOISE1": 6, "NOISE2": 7}
MODES = {"MIX": 0, "PHASE": 1, "RING": 2}
LFO = {"TRI": 0, "SAWUP": 1, "SAWDN": 2, "SQUARE": 3}
A4 = 442.0                                     # the VZ-1's A


def rate_out(i):                               # internal 0..127 -> display 0..99 (the firmware's, vz_ui.h)
    return 99 if i >= 127 else (i * 99 + 63) // 127


def rate_in(d):
    return 127 if d >= 99 else (d * 127 + 49) // 99


def panel(i):                                  # an internal value the panel can set
    return rate_in(rate_out(max(0, min(127, int(round(i))))))


def env_rate(units, seconds):                  # the rate that moves `units` level units in `seconds`
    if units <= 0:
        return 127
    full = max(1e-4, seconds) * 127.0 / units  # seconds for the whole range
    return panel(8.64 * math.log2(40.0 / full))


def att_units(db):                             # dB (<= 0) -> attenuation units 0..127
    return max(0, min(127, int(round(-db / 0.75))))


def dca_level(db):                             # dB (<= 0, or None: off) -> internal envelope level 0, 29..127
    if db is None:
        return 0
    return max(29, 127 - att_units(db))


class Voice:
    def __init__(self, name, base):
        self.d = bytearray(base)
        assert len(self.d) == VOICE_LEN
        self.d[322:334] = name.upper().ljust(12)[:12].encode("ascii")
        self.carriers = set()                  # the modules heard directly (measure.py balances their level)
        self.d[0] &= 0xF8
        for m in range(8):
            self.d[175 + m] = 0x80 | 0x7F      # every module off until set
            self.d[304 + m] = 0
            self.d[165 + m] &= 0x8F            # END step 0, AMP SENS 0
            self.d[165 + m] &= 0xF8
            self.kf(m, [(0, 0), (127, 0)])
        self.d[174] = 0                        # TOTAL LEVEL 99
        self.octave(0)
        self.pitch_env([(0, 0)], depth=0)
        self.pitch_kf([(0, 63), (127, 63)])
        self.rate_kf([(0, 0), (127, 0)])
        self.d[312] = 0
        self.d[313] = 0
        self.vibrato(0, 5.0)
        self.tremolo(0, 4.0)
        for l in range(4):
            self.line(l, "MIX")

    # ---- structure
    def line(self, l, mode, ext=False):
        self.d[1 + l] = (self.d[1 + l] & 0x3F) | (MODES[mode] << 6)
        if l < 3:
            self.d[0] = (self.d[0] & ~(1 << l)) | (int(ext) << l)
        return self

    def mode(self, l):
        return [k for k, x in MODES.items() if x == self.d[1 + l] >> 6][0]

    def ext(self, l):
        return l < 3 and bool(self.d[0] >> l & 1)

    def module(self, m, wave="SINE", ratio=1.0, cents=0.0, hz=None, level=0.0, env=None, sus=None, kf=None,
               vel=(1, 0), amp_sens=0):
        """A module: its wave; its pitch as a ratio to the note (and cents), or a fixed frequency in Hz; its level
        in dB (ENV DEPTH); its envelope [(dB or None, seconds), ...] from silence, with the SUSTAIN step `sus`
        (index; the steps after it are the release); key follow [(MIDI note, dB), ...]; velocity (curve 1..8,
        sensitivity 0..31); AMP SENS (tremolo) 0..7."""
        d = self.d
        w = WAVES[wave]
        b = 1 + m // 2
        d[b] = (d[b] & ~(7 << 3)) | (w << 3) if m & 1 else (d[b] & ~7) | w
        if hz is not None:                     # fixed: note 0 = MIDI 5; x1/16 four octaves lower
            n = 69 + 12 * math.log2(hz / A4) - 5
            x16 = n < 0
            if x16:
                n += 48
            q = max(0, min(127 * 64 + 63, int(round(n * 64))))
            d[5 + 2 * m] = ((q % 64) << 2) | 2 | int(x16)
            d[6 + 2 * m] = 0x80 | (q // 64)
        else:
            semis = 12 * math.log2(ratio) + cents / 100.0
            q = int(round(abs(semis) * 64))
            q = min(q, 127 * 64 + 63)
            d[5 + 2 * m] = (q % 64) << 2
            d[6 + 2 * m] = (0x80 if semis >= 0 else 0) | (q // 64)
        a = att_units(level)
        d[175 + m] = min(a, 126)               # on (bit 7 clear); 127 would be depth 0
        self.envelope(m, env or [(0, 0.002)], sus)
        self.kf(m, kf or [(0, 0), (127, 0)])
        c, s = vel
        d[304 + m] = ((c - 1) << 5) | s
        d[165 + m] = (d[165 + m] & 0xF8) | amp_sens
        return self

    def envelope(self, e, steps, sus=None):
        """e 0..7: a module's DCA envelope. steps: [(dB or None, seconds)], at most 8, from silence."""
        assert 1 <= len(steps) <= 8, steps
        d, prev = self.d, 0
        for s in range(8):
            db, t = steps[min(s, len(steps) - 1)]
            lvl = dca_level(db)
            # a release (a step after SUSTAIN) starts wherever the note is: its time is for a fall from 0 dB
            span = 127 - lvl if sus is not None and s > sus else abs(lvl - prev)
            r = env_rate(span, t) if s < len(steps) else 127
            d[21 + 18 * s + e] = r
            d[30 + 18 * s + e] = (lvl if s < len(steps) else dca_level(steps[-1][0])) | (0x80 if s == sus else 0)
            if s < len(steps):
                prev = lvl
        d[165 + e] = (d[165 + e] & 0x8F) | ((len(steps) - 1) << 4)
        return self

    def vel_rate(self, e, steps):              # these steps of envelope e (8: pitch) follow RATE VELOCITY
        for s in steps:
            self.d[21 + 18 * s + e] |= 0x80
        return self

    def kf(self, m, points):                   # a module's level key follow: [(MIDI note, dB <= 0)], up to 6
        pts = sorted(points)[:6]
        pts += [pts[-1]] * (6 - len(pts))
        for i, (k, db) in enumerate(pts):
            self.d[184 + 12 * m + 2 * i] = k
            self.d[185 + 12 * m + 2 * i] = att_units(db)
        return self

    def pitch_env(self, steps, depth=63, wide=True, sus=None):
        """The DCO envelope: [(semitones, seconds)] (WIDE and depth 63: a level step is a semitone; NARROW: a
        quarter); its first level is where a note starts."""
        d = self.d
        per = (1.0 if wide else 0.25) * max(depth, 1) / 63.0
        prev = None
        for s in range(8):
            st, t = steps[min(s, len(steps) - 1)]
            lvl = max(-63, min(63, int(round(st / per))))
            r = 127 if prev is None or s >= len(steps) else env_rate(abs(lvl - prev), t)
            d[21 + 18 * s + 8] = r
            d[30 + 18 * s + 8] = (lvl + 64) | (0x80 if s == sus else 0)
            if s < len(steps):
                prev = lvl
        d[173] = (d[173] & 0x8F) | ((len(steps) - 1) << 4)
        d[183] = (0x80 if wide else 0) | (63 - depth)
        return self

    def pitch_kf(self, points):                # [(MIDI note, 0..63)]: how much of the pitch envelope at each key
        pts = sorted(points)[:6]
        pts += [pts[-1]] * (6 - len(pts))
        for i, (k, lv) in enumerate(pts):
            self.d[280 + 2 * i] = k
            self.d[281 + 2 * i] = 63 - lv
        return self

    def pitch_vel(self, curve, sens):
        self.d[312] = ((curve - 1) << 5) | sens
        return self

    def rate_kf(self, points):                 # [(MIDI note, internal rate added)]: faster envelopes up the keys
        pts = sorted(points)[:6]
        pts += [pts[-1]] * (6 - len(pts))
        for i, (k, r) in enumerate(pts):
            self.d[292 + 2 * i] = k
            self.d[293 + 2 * i] = panel(r)
        return self

    def rate_vel(self, curve, sens):
        self.d[313] = ((curve - 1) << 5) | sens
        return self

    def octave(self, o):
        self.d[314] = (self.d[314] & 0x1F) | (0x80 if o >= 0 else 0) | (abs(o) << 5)
        return self

    @staticmethod
    def _lfo(cents_or_depth, hz, delay):
        rate = panel(127 * math.log(max(hz, 0.05) / 0.05) / math.log(600))
        dly = panel(127 * math.sqrt(max(delay, 0) / 6.0)) if delay > 0 else 0
        return rate, dly

    def vibrato(self, cents, hz, delay=0.0, wave="TRI", multi=False):
        rate, dly = self._lfo(cents, hz, delay)
        depth = panel(cents / 200.0 * 127) if cents > 0 else 0
        self.d[314] = (self.d[314] & 0xE0) | (int(multi) << 3) | LFO[wave]
        self.d[315], self.d[316], self.d[317] = depth, rate, dly
        return self

    def tremolo(self, depth, hz, delay=0.0, wave="TRI", multi=False):
        """depth 0..99 as the panel shows it; each module's AMP SENS sets how much it moves."""
        rate, dly = self._lfo(depth, hz, delay)
        self.d[318] = (self.d[318] & 0xF0) | (int(multi) << 3) | LFO[wave]
        self.d[319], self.d[320], self.d[321] = rate_in(depth), rate, dly
        return self

    def total(self, db):
        self.d[174] = att_units(db)
        return self

    def carrier(self, *ms):
        self.carriers.update(ms)
        return self

    # ---- reading back (for measure.py)
    def heard(self):
        """The modules whose output is heard directly: both of a MIX line, M2 of PHASE and RING (M1 there only
        modulates), none of a line that is the EXT PHASE of the next."""
        out = set()
        for l in range(4):
            if self.ext(l):
                continue
            a, b = 2 * l, 2 * l + 1
            on = [not (self.d[175 + m] & 0x80) for m in (a, b)]
            if self.mode(l) == "MIX":
                out.update(m for m, o in zip((a, b), on) if o)
            elif on[1]:
                out.add(b)
        return out

    def depth(self, m):
        return self.d[175 + m] & 0x7F

    def set_depth(self, m, att):
        self.d[175 + m] = (self.d[175 + m] & 0x80) | max(0, min(126, att))


# ---- System Exclusive: a memory of 64 voices (MENU 3-02 SAVE / VOICE), as Casio's format and the firmware take it
def _nib(data):
    out = []
    for b in data:
        out += [b >> 4, b & 15]
    out.append((128 - (sum(data) & 0x7F)) & 0x7F)
    return out


def memory_syx(voices, ch=0):
    assert len(voices) == 64
    head = [0xF0, 0x44, 0x03, 0x00, 0x70 | ch]
    body = []
    for v in voices:
        body += _nib(bytes(v))
    return bytes(head + [0x70, 0x00, 0xF7] + head + [0x74] + body + [0xF7] + head + [0x71, 0xF7])


def voice_syx(v, ch=0):
    return bytes([0xF0, 0x44, 0x03, 0x00, 0x70 | ch, 0x00, 0x40] + _nib(bytes(v)) + [0xF7])
