#!/usr/bin/env python3
"""Parse Casio VZ-1/VZ-10M SysEx dumps (nibblized, F0 44 03 00 7n 74 ...)."""
import sys

def split_msgs(d):
    out, i = [], 0
    while True:
        i = d.find(0xF0, i)
        if i < 0: return out
        j = d.index(0xF7, i)
        out.append(d[i:j+1]); i = j + 1

def denib(b):
    return bytes((b[k] << 4) | b[k+1] for k in range(0, len(b) - 1, 2))

def parse_bank(path):
    """Returns (voices[64] of 336 bytes, ops[64] of 100 bytes, checks)."""
    for m in split_msgs(open(path, 'rb').read()):
        if len(m) > 1000 and m[5] == 0x74:
            body = m[6:-1]
            voices, ops, pos, bad = [], [], 0, 0
            for n, size in [(64, 336)] + [(64, 100)]:
                for _ in range(n):
                    raw = body[pos:pos+2*size]; cs = body[pos+2*size]
                    data = denib(raw)
                    if ((sum(data) + cs) & 0x7F) != 0: bad += 1
                    (voices if size == 336 else ops).append(data)
                    pos += 2*size + 1
            return voices, ops, bad
    return None

if __name__ == '__main__':
    v, o, bad = parse_bank(sys.argv[1])
    print('bad checksums', bad)
    for i in range(int(sys.argv[2]) if len(sys.argv) > 2 else 2):
        print(i, v[i][-12:], o[i][-12:])
        print(v[i].hex(' '))
