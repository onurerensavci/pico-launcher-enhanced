#!/usr/bin/env python3
"""Draws the PicoTools edition's own themes into _pico/themes.

Each is pixel art at half the screen's size, doubled, with a panel on the top
screen for the banner text. The cells and the app bar's band are Raspberry's,
which are neutral enough for any picture. Run from the repository root.
"""
import json, os, random, shutil, struct
from PIL import Image, ImageDraw

ROOT = '_pico/themes'
SHARED = ['bannerListCell.bin', 'bannerListCellPltt.bin', 'bannerListCellSelected.bin',
          'bannerListCellSelectedPltt.bin', 'gridcell.bin', 'gridcellPltt.bin',
          'gridcellSelected.bin', 'gridcellSelectedPltt.bin', 'scrim.bin', 'scrimPltt.bin']

SKULL = ["....XXXXXXXX....", "..XXXXXXXXXXXX..", ".XXXXXXXXXXXXXX.", ".XXXXXXXXXXXXXX.",
         "XXXXXXXXXXXXXXXX", "XXX...XXXX...XXX", "XX.....XX.....XX", "XX.....XX.....XX",
         "XXX...XXXX...XXX", "XXXXXXX..XXXXXXX", ".XXXXXX..XXXXXX.", "..XXXXXXXXXXXX..",
         "..XX.XX..XX.XX..", "..XX.XX..XX.XX..", "...XXXXXXXXXX...", "....XXXXXXXX...."]


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def gradient(size, top, bottom, bands=None):
    im = Image.new('RGB', size)
    w, h = size
    for y in range(h):
        t = y / (h - 1)
        if bands:
            t = round(t * bands) / bands
        ImageDraw.Draw(im).line([(0, y), (w, y)], fill=lerp(top, bottom, t))
    return im


def stamp(im, pattern, x, y, scale, color, alpha=1.0):
    px = im.load()
    for r, row in enumerate(pattern):
        for c, ch in enumerate(row):
            if ch != 'X':
                continue
            for dy in range(scale):
                for dx in range(scale):
                    xx, yy = x + c * scale + dx, y + r * scale + dy
                    if 0 <= xx < im.width and 0 <= yy < im.height:
                        px[xx, yy] = lerp(px[xx, yy], color, alpha)


def panel(im, color, alpha, edge):
    """The banner text's panel, in full resolution so its corners stay fine."""
    px = im.load()
    x0, y0, x1, y1 = 10, 118, 245, 186
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            corner = (x - x0 < 3 or x1 - x < 3) and (y - y0 < 3 or y1 - y < 3)
            if corner and (min(x - x0, x1 - x) + min(y - y0, y1 - y)) < 2:
                continue
            border = x in (x0, x1) or y in (y0, y1)
            px[x, y] = lerp(px[x, y], edge if border else color, 0.9 if border else alpha)


def to_bin(im):
    out = bytearray()
    for r, g, b in im.get_flattened_data():
        out += struct.pack('<H', 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))
    return bytes(out)


def icon(pattern_im):
    im = pattern_im.resize((32, 32), Image.NEAREST).quantize(15)
    pal = (im.getpalette() + [0] * 45)[:45]
    # colour 0 is transparent in a launcher icon, so the picture starts at 1
    out = Image.new('P', (32, 32))
    out.putpalette([255, 0, 255] + pal)
    out.putdata([p + 1 for p in im.get_flattened_data()])
    return out


def save_icon(im, path):
    data = bytes(im.get_flattened_data())
    pal = (im.getpalette() + [0] * 48)[:48]
    rows = b''
    for y in range(31, -1, -1):
        row = data[y * 32:(y + 1) * 32]
        rows += bytes((row[i] << 4) | row[i + 1] for i in range(0, 32, 2))
    palette = b''.join(bytes((pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3], 0)) for i in range(16))
    header = struct.pack('<2sIHHI', b'BM', 118 + len(rows), 0, 0, 118)
    info = struct.pack('<IiiHHIIiiII', 40, 32, 32, 1, 4, 0, len(rows), 0, 0, 0, 0)
    open(path, 'wb').write(header + info + palette + rows)


def write(folder, name, description, top, bottom, primary, dark, text, back):
    path = os.path.join(ROOT, folder)
    os.makedirs(path, exist_ok=True)
    for f in SHARED:
        shutil.copy(os.path.join(ROOT, 'raspberry', f), os.path.join(path, f))
    open(os.path.join(path, 'topbg.bin'), 'wb').write(to_bin(top))
    open(os.path.join(path, 'preview.bin'), 'wb').write(to_bin(top))
    open(os.path.join(path, 'bottombg.bin'), 'wb').write(to_bin(bottom))
    save_icon(icon(bottom.crop((64, 32, 192, 160))), os.path.join(path, 'icon.bmp'))
    blend = {'r': 200, 'g': 200, 'b': 200}
    # what the text's soft edges fade into: the panel under it
    under = {'r': back[0], 'g': back[1], 'b': back[2]}
    color = {'r': text[0], 'g': text[1], 'b': text[2]}

    def line(x, y, width):
        return {'position': {'x': x, 'y': y}, 'width': width, 'textColor': color, 'blendColor': under}
    theme = {
        'type': 'custom', 'name': name, 'description': description, 'author': 'onurerensavci',
        'primaryColor': {'r': primary[0], 'g': primary[1], 'b': primary[2]}, 'darkTheme': dark,
        'topIcon': {'position': {'x': 24, 'y': 132}, 'blendColor': blend},
        'topBannerTextLine0': line(70, 126, 168), 'topBannerTextLine1': line(70, 141, 168),
        'topBannerTextLine2': line(70, 155, 168), 'topFileNameText': line(18, 170, 220),
        'topCover': {'position': {'x': 75, 'y': 12}},
        'gridIcon': {'blendColor': blend}, 'bannerListIcon': {'blendColor': blend},
        'bannerListTextLine0': {'textColor': {'r': 30, 'g': 30, 'b': 30}},
        'bannerListTextLine1': {'textColor': {'r': 30, 'g': 30, 'b': 30}},
        'bannerListTextLine2': {'textColor': {'r': 30, 'g': 30, 'b': 30}},
    }
    json.dump(theme, open(os.path.join(path, 'theme.json'), 'w'), indent=4)


def double(im):
    return im.resize((256, 192), Image.NEAREST)


def skull_night():
    rnd = random.Random(7)

    def sky(seed_shift):
        im = gradient((128, 96), (10, 12, 34), (34, 20, 64), bands=12)
        px = im.load()
        for _ in range(70):
            x, y = rnd.randrange(128), rnd.randrange(96)
            px[x, y] = rnd.choice([(230, 230, 255), (150, 160, 220), (255, 220, 160)])
        return im
    top = sky(0)
    for i, (x, y) in enumerate([(6, 8), (104, 14), (20, 60), (96, 62)]):
        stamp(top, SKULL, x, y, 1, (120, 110, 190), 0.35)
    bottom = sky(1)
    stamp(bottom, SKULL, 32, 20, 4, (70, 60, 130), 0.5)
    top, bottom = double(top), double(bottom)
    panel(top, (8, 8, 24), 0.62, (120, 110, 190))
    write('skull-night', 'Skull Night', 'A pixel skull under a banded night sky.',
          top, bottom, (150, 140, 255), True, (236, 234, 255), (14, 12, 34))


def synth_grid():
    def horizon(im, y0):
        d = ImageDraw.Draw(im)
        d.rectangle([0, y0, 127, 95], fill=(18, 6, 40))
        for i in range(-12, 13):
            d.line([(64 + i * 4, y0), (64 + i * 26, 95)], fill=(220, 60, 200))
        y, step = y0, 2.0
        while y < 96:
            d.line([(0, int(y)), (127, int(y))], fill=(220, 60, 200))
            y += step
            step *= 1.45
    top = gradient((128, 96), (24, 8, 60), (250, 110, 90), bands=10)
    d = ImageDraw.Draw(top)
    d.ellipse([40, 22, 88, 70], fill=(255, 214, 90))
    for y in range(44, 70, 5):
        d.line([(40, y), (88, y)], fill=lerp((24, 8, 60), (250, 110, 90), y / 95), width=1 + (y - 44) // 10)
    horizon(top, 62)
    bottom = Image.new('RGB', (128, 96), (18, 6, 40))
    d = ImageDraw.Draw(bottom)
    for i in range(-16, 17):
        d.line([(64 + i * 9, 0), (64 + i * 22, 95)], fill=(150, 40, 150))
    y, step = 0.0, 6.0
    while y < 96:
        d.line([(0, int(y)), (127, int(y))], fill=(150, 40, 150))
        y += step
        step *= 1.25
    top, bottom = double(top), double(bottom)
    panel(top, (14, 4, 34), 0.7, (255, 120, 220))
    write('synth-grid', 'Synth Grid', 'A banded sunset over a neon grid.',
          top, bottom, (255, 120, 220), True, (255, 240, 250), (24, 8, 44))


def mint_paper():
    def paper(dots):
        im = gradient((128, 96), (226, 244, 234), (200, 232, 222), bands=6)
        px = im.load()
        for y in range(2, 96, 6):
            for x in range(2 + (y // 6 % 2) * 3, 128, 6):
                px[x, y] = dots
        return im
    top = paper((150, 205, 185))
    stamp(top, SKULL, 104, 6, 1, (110, 180, 160), 0.7)
    bottom = paper((165, 212, 195))
    d = ImageDraw.Draw(bottom)
    for i in range(-96, 128, 24):
        d.line([(i, 95), (i + 96, 0)], fill=(188, 226, 212))
    top, bottom = double(top), double(bottom)
    panel(top, (255, 255, 255), 0.72, (120, 190, 170))
    write('mint-paper', 'Mint Paper', 'Dotted mint paper, light and quiet.',
          top, bottom, (40, 150, 120), False, (24, 48, 42), (240, 250, 245))


if __name__ == '__main__':
    skull_night()
    synth_grid()
    mint_paper()
