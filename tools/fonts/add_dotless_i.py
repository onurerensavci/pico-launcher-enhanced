#!/usr/bin/env python3
"""Adds U+0131 (dotless i, as in Turkish names) to the launcher's nft2 fonts.

The glyph is the font's own 'i' cut at the x-height, where 'n' starts: its data
starts that many rows later, it is that much shorter and sits that much lower. Run from the repository root; a font that has it is left alone.
"""
import struct, sys, glob

def find(data, cm, ch):
    off = cm
    while True:
        count, start = struct.unpack_from('<HH', data, off)
        if count == 0:
            return None, off
        if start <= ch < start + count:
            return struct.unpack_from('<H', data, off + 4 + 2 * (ch - start))[0], off
        off += 4 + 2 * count

def patch(path):
    d = bytearray(open(path, 'rb').read())
    sig, gi, cm, gd, asc, desc, cnt = struct.unpack_from('<IIIIBBH', d, 0)
    has, _ = find(d, cm, 0x131)
    if has is not None:
        return False
    i, end = find(d, cm, ord('i'))
    word, sl, sr, h, st = struct.unpack_from('<IbbBb', d, gi + 8 * i)
    off, w = word & 0xFFFFFF, word >> 24
    stride = (w + 1) >> 1
    n, _ = find(d, cm, ord('n'))
    n_top = struct.unpack_from('<IbbBb', d, gi + 8 * n)[4]
    r = n_top - st
    if r <= 0 or r >= h:
        raise SystemExit(f'{path}: i and n do not line up')
    glyph = struct.pack('<IbbBb', ((off + r * stride) & 0xFFFFFF) | (w << 24), sl, sr, h - r, st + r)
    entry = struct.pack('<HHH', 1, 0x131, cnt)
    glyph_info = d[gi:gi + 8 * cnt] + glyph
    char_map = d[cm:end] + entry + d[end:gd]
    new_gi = 0x14
    new_cm = new_gi + len(glyph_info)
    new_gd = new_cm + len(char_map)
    new_gd = (new_gd + 3) & ~3
    char_map += b'\0' * (new_gd - new_cm - len(char_map))
    out = struct.pack('<IIIIBBH', sig, new_gi, new_cm, new_gd, asc, desc, cnt + 1) + glyph_info + char_map + d[gd:]
    open(path, 'wb').write(out)
    return True

if __name__ == '__main__':
    for p in sys.argv[1:] or glob.glob('arm9/data/*.nft2'):
        print(p, 'patched' if patch(p) else 'already has it')
