# SPDX-License-Identifier: GPL-3.0-only
"""Play VZ-1 voices through the firmware's engine (render.c) and measure them: loudness, attack, decay, sustain,
release, brightness, and for pitched voices whether the sound is on the note (its energy on the note's harmonics,
not between them or an octave down).

  python3 tools/voices/measure.py BANK.syx [...]     a table for each memory's voices (Casio's, for comparison)
"""
import os
import subprocess
import sys
import tempfile

import numpy as np

FS = 44100
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BIN = os.path.join(ROOT, "build", "host", "vz_voice_render")
A4 = 442.0


def build():
    src = os.path.join(ROOT, "tools", "voices", "render.c")
    if not os.path.exists(BIN) or os.path.getmtime(BIN) < os.path.getmtime(src):
        os.makedirs(os.path.dirname(BIN), exist_ok=True)
        subprocess.check_call(["cc", "-O2", "-Wno-unused-function", "-I" + os.path.join(ROOT, "firmware", "src"),
                               "-I" + os.path.join(ROOT, "firmware", "gen"), "-o", BIN, src])


def render(voice, seconds, events):
    """events: [(t, note, vel)], vel 0 = key up. -> mono float array."""
    build()
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(bytes(voice))
        path = f.name
    try:
        raw = subprocess.check_output([BIN, path, str(seconds)] + ["%g,%d,%d" % e for e in events])
    finally:
        os.unlink(path)
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)


def db(x):
    return 20 * np.log10(np.maximum(x, 1e-9))


def frames_rms(x, ms=10):
    n = int(FS * ms / 1000)
    k = len(x) // n
    return np.sqrt(np.mean(x[:k * n].reshape(k, n) ** 2, axis=1)), ms / 1000.0


def octave_of(voice):
    o = (voice[314] >> 5) & 3
    return o if voice[314] & 0x80 else -o


def spectrum_check(x, f0):
    """Of a window's energy (above 30 Hz): the share on the harmonics of f0 (+-25 cents), the share on the odd
    harmonics of f0/2 (an octave down), the centroid in harmonics of f0."""
    w = x * np.hanning(len(x))
    sp = np.abs(np.fft.rfft(w, 1 << 18)) ** 2
    fr = np.fft.rfftfreq(1 << 18, 1 / FS)
    keep = (fr > 30) & (fr < 16000)
    sp, fr = sp[keep], fr[keep]
    tot = sp.sum() + 1e-30
    def share(base, hs):
        m = np.zeros_like(fr, bool)
        for h in hs:
            c = base * h
            if c > 16000:
                break
            m |= np.abs(1200 * np.log2(fr / c)) < 25
        return sp[m].sum() / tot
    harm = share(f0, range(1, 40))
    sub = share(f0 / 2, range(1, 80, 2))
    cent = (sp * fr).sum() / tot / f0
    return harm, sub, cent


def analyse(voice, note=60, vel=100, hold=2.5, tail=3.0):
    x = render(voice, hold + tail, [(0, note, vel), (hold, note, 0)])
    r, dt = frames_rms(x)
    rdb = db(r)
    top = rdb.max()
    i_top = int(rdb.argmax())
    kup = int(hold / dt)
    pw = np.convolve(r ** 2, np.ones(10) / 10, mode="valid")           # 100 ms: about how loud it seems
    res = {"peak": db(np.abs(x).max()), "rms": 10 * np.log10(max(pw.max(), 1e-18))}
    p50 = 10 * np.log10(np.maximum(np.convolve(r ** 2, np.ones(5) / 5, mode="same"), 1e-18))
    held = p50[int(1.2 / dt): kup - 4]          # while held: the swing (beating, LFOs), in 50 ms (whole cycles or near)
    if held.max() > top - 30 and len(held) > 60:
        k = 25                                                          # around a 0.5 s average: the envelope's
        dev = held[k:-k] - np.convolve(held, np.ones(2 * k + 1) / (2 * k + 1), mode="same")[k:-k]   # own shape is not it
        res["wobble"] = dev.max() - dev.min()
    else:
        res["wobble"] = 0.0
    res["attack"] = (np.argmax(rdb >= top - 3)) * dt                     # to within 3 dB of the loudest
    res["at1s"] = rdb[int(1.0 / dt)] - top                               # the level a second in
    res["held"] = rdb[kup - 2] - top                                    # just before the key up
    after = rdb[kup:]
    gone = np.argmax(after < rdb[kup - 2] - 40) if (after < rdb[kup - 2] - 40).any() else len(after)
    res["release"] = gone * dt                                           # to 40 dB below where it was
    res["end"] = rdb[-3] - top                                           # what is left at the end
    f0 = A4 * 2 ** ((note + 12 * octave_of(voice) - 69) / 12)
    a = max(i_top, int(0.05 / dt))
    seg = x[int(a * dt * FS): int(a * dt * FS) + 16384]
    if len(seg) < 4096 or np.abs(seg).max() < 1e-5:
        seg = x[:16384]
    res["harm"], res["sub"], res["bright"] = spectrum_check(seg, f0)
    return res


def chord_peak(voice, notes=(48, 55, 60, 64, 67, 72), vel=127):
    x = render(voice, 4.0, [(0, n, vel) for n in notes])
    return db(np.abs(x).max())


def key_balance(voice, lo=36, hi=84):
    """Loudness at a low and a high key, relative to C4."""
    out = []
    for n in (lo, 60, hi):
        x = render(voice, 1.2, [(0, n, 100), (1.0, n, 0)])
        r, _ = frames_rms(x)
        out.append(db(r).max())
    return out[0] - out[1], out[2] - out[1]


def parse_memory(path):
    data = open(path, "rb").read()
    i = data.find(bytes([0x44, 0x03, 0x00]))
    voices = []
    for m in data.split(b"\xf7"):
        j = m.find(b"\xf0")
        if j < 0:
            continue
        m = m[j:]
        if len(m) > 1000 and m[5] == 0x74:
            body = m[6:]
            for k in range(64):
                nib = body[k * 673: k * 673 + 672]
                voices.append(bytes((nib[2 * q] << 4) | nib[2 * q + 1] for q in range(336)))
    return voices


FMT = "%-12s rms %6.1f peak %6.1f att %5.2fs 1s %6.1f held %6.1f wob %4.1f rel %5.2fs end %6.1f harm %4.2f sub %4.2f bright %5.1f"


def row(name, a):
    return FMT % (name, a["rms"], a["peak"], a["attack"], a["at1s"], a["held"], a["wobble"], a["release"], a["end"], a["harm"],
                  a["sub"], a["bright"])


if __name__ == "__main__":
    for path in sys.argv[1:]:
        vs = parse_memory(path)
        print("==", path, len(vs), "voices")
        rms = []
        for v in vs:
            a = analyse(v)
            rms.append(a["rms"])
            print(row(v[322:334].decode("ascii", "replace"), a))
        print("rms: median %.1f, quartiles %.1f %.1f" % (np.median(rms), np.percentile(rms, 25), np.percentile(rms, 75)))
