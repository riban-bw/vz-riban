#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Post-build step (make presets): the 128 VZ-riban voices as LV2 presets in the bundle, 16 banks of 8.

- Voices: assets/banks/VZ-riban-1.syx, VZ-riban-2.syx (memory dumps); bank styles: tools/voices/library.py.
- Each preset holds the `voice` state (the 336 bytes as hex) and the voice controls' values (vz_voice.hpp get():
  the same conversions, so the host's knobs show the voice). Not `bend`: that is the player's.
- zynthian sorts banks and presets by label: banks "1A Pianos & EPs" .. "2H Effects", presets "A-1 IPD GRAND" ..
- DPF rewrites manifest.ttl on every build: this runs after it, and is idempotent.

usage: gen_presets.py bin/vz_riban.lv2
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
URI = "urn:riban:vz-riban"
MARK = "# --- presets (added by tools/gen_presets.py) ---"
MEMORIES = ("VZ-riban-1.syx", "VZ-riban-2.syx")


def read_memory(path):
    """The 64 voices (336 bytes each) of a VZ-1 memory dump."""
    d = open(path, "rb").read()
    for i in range(len(d) - 6):
        if d[i] == 0xF0 and d[i + 1] == 0x44 and d[i + 5] == 0x74:
            voices = []
            for k in range(64):
                at = i + 6 + k * 673
                voices.append(bytes(d[at + 2 * q] << 4 | d[at + 2 * q + 1] for q in range(336)))
            return voices
    sys.exit(f"{path}: no voice data (74) in it")


def styles():
    sys.dont_write_bytecode = True               # (no __pycache__ in tools/voices)
    sys.path.insert(0, os.path.join(ROOT, "tools", "voices"))
    import library  # noqa: E402
    vs = library.build()
    return [vs[b * 8].bank for b in range(16)]


# ---- the controls' values, as vz_voice.hpp get()
def rate_out(i):
    return 99 if i >= 127 else (i * 99 + 63) // 127


def controls(v):
    c = {}
    c["level"] = max(0, 99 - v[174])
    o = (v[314] >> 5) & 3
    c["octave"] = o if v[314] & 0x80 else -o
    c["pitch_depth"] = 63 - (v[183] & 0x3F)
    for l, s in enumerate("abcd"):
        mode = v[1 + l] >> 6
        c[f"line_{s}"] = 0 if mode > 2 else mode
    for k, s in enumerate(("ab", "bc", "cd")):
        c[f"ext_{s}"] = (v[0] >> k) & 1
    for m in range(8):
        b = v[175 + m]
        c[f"m{m + 1}_level"] = 0 if b & 0x80 or b > 99 else 99 - (b & 0x7F)
        c[f"m{m + 1}_wave"] = (v[1 + m // 2] >> (3 if m & 1 else 0)) & 7
        fixed = v[5 + 2 * m] & 0x02
        n = v[6 + 2 * m] & 0x7F
        coarse = n if v[6 + 2 * m] & 0x80 else -n
        c[f"m{m + 1}_coarse"] = 0 if fixed else max(-59, min(59, coarse))
        c[f"m{m + 1}_fine"] = 0 if fixed else v[5 + 2 * m] >> 2
    for name, at in (("vib", 314), ("trem", 318)):
        c[f"{name}_wave"] = v[at] & 3
        c[f"{name}_depth"] = rate_out(v[at + 1] & 0x7F)
        c[f"{name}_rate"] = rate_out(v[at + 2] & 0x7F)
        c[f"{name}_delay"] = rate_out(v[at + 3] & 0x7F)
    return c


def ttl_string(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    bundle = sys.argv[1]
    names = styles()
    manifest = [MARK, "@prefix pset: <http://lv2plug.in/ns/ext/presets#> .", ""]
    presets = ["@prefix lv2:   <http://lv2plug.in/ns/lv2core#> .",
               "@prefix pset:  <http://lv2plug.in/ns/ext/presets#> .",
               "@prefix rdfs:  <http://www.w3.org/2000/01/rdf-schema#> .",
               "@prefix state: <http://lv2plug.in/ns/ext/state#> .", ""]
    count = 0
    for mem, fname in enumerate(MEMORIES):
        voices = read_memory(os.path.join(ROOT, "assets", "banks", fname))
        for b in range(8):
            bank_id = f"{mem + 1}{'ABCDEFGH'[b]}"
            bank = f"<{URI}#bank-{bank_id}>"
            manifest += [bank, "    a pset:Bank ;", f"    lv2:appliesTo <{URI}> ;",
                         f"    rdfs:label {ttl_string(bank_id + ' ' + names[mem * 8 + b])} .", ""]
            for n in range(8):
                v = voices[b * 8 + n]
                label = f"{'ABCDEFGH'[b]}-{n + 1} " + "".join(chr(x) if 32 <= x < 127 else " " for x in v[322:334]).strip()
                preset = f"<{URI}#preset-{bank_id}{n + 1}>"
                manifest += [preset, "    a pset:Preset ;", f"    lv2:appliesTo <{URI}> ;",
                             "    rdfs:seeAlso <presets.ttl> .", ""]
                ports = ",\n".join(f"        [ lv2:symbol \"{s}\" ; pset:value {val} ]" for s, val in controls(v).items())
                presets += [preset, "    a pset:Preset ;", f"    lv2:appliesTo <{URI}> ;",
                            f"    pset:bank {bank} ;", f"    rdfs:label {ttl_string(label)} ;",
                            "    lv2:port\n" + ports + " ;",
                            f"    state:state [ <{URI}#voice> \"{v.hex()}\" ] .", ""]
                count += 1

    path = os.path.join(bundle, "manifest.ttl")
    text = open(path).read()
    if MARK in text:
        text = text[:text.index(MARK)].rstrip() + "\n"
    open(path, "w").write(text + "\n" + "\n".join(manifest))
    open(os.path.join(bundle, "presets.ttl"), "w").write("\n".join(presets))
    print(f"{count} presets in 16 banks added to {bundle}")


if __name__ == "__main__":
    main()
