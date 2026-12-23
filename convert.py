#!/usr/bin/env python3
"""Batch version of index.html: crop to 800x480 (or 480x800), adjust, dither to the
Spectra E6 palette and write 24-bit BMPs with pure palette colours.

usage: python3 convert.py [--paysage] [--start N] OUT_DIR IMAGE[@focus] [IMAGE ...]
"""
import sys, os, struct
from PIL import Image, ImageEnhance, ImageFilter, ImageOps

PURE = [(0, 0, 0), (255, 255, 255), (255, 255, 0), (255, 0, 0), (0, 0, 255), (0, 255, 0)]
MEASURED = [(28, 28, 30), (230, 230, 222), (232, 210, 40), (170, 30, 28), (40, 74, 158), (48, 100, 62)]

# same defaults as the web page
BRIGHT, CONTRAST, GAMMA, SAT, SHARP, STRENGTH = 0, 10, 1.0, 30, 0.3, 0.9
FOCUS_Y = 0.4  # vertical crop position (0 = top, 0.5 = centre): keeps faces in frame


def lut():
    b, C = BRIGHT * 1.28, CONTRAST * 2.55
    f = (259 * (C + 255)) / (255 * (259 - C))
    out = []
    for v in range(256):
        x = 255 * (v / 255) ** (1 / GAMMA)
        x = f * (x + b - 128) + 128
        out.append(int(round(min(255, max(0, x)))))
    return out


def prepare(path, landscape=False, focus=None):
    im = ImageOps.exif_transpose(Image.open(path)).convert('RGB')
    w, h = im.size
    W, H = (480, 800) if h > w and not landscape else (800, 480)
    s = max(W / w, H / h)
    cw, ch = W / s, H / s
    if focus is None:  # portrait photo cut to landscape: aim higher to keep faces
        focus = 0.3 if h > w and landscape else FOCUS_Y
    x0, y0 = (w - cw) / 2, (h - ch) * focus
    im = im.resize((W, H), Image.LANCZOS, box=(x0, y0, x0 + cw, y0 + ch))
    im = im.point(lut() * 3)
    im = ImageEnhance.Color(im).enhance(1 + SAT / 100)
    if SHARP > 0:
        a = SHARP
        im = im.filter(ImageFilter.Kernel((3, 3), [0, -a, 0, -a, 1 + 4 * a, -a, 0, -a, 0], scale=1))
    return im


def dither(im):
    W, H = im.size
    buf = [float(v) for px in im.getdata() for v in px]
    idx = bytearray(W * H)
    K = [(1, 0, 7 / 16), (-1, 1, 3 / 16), (0, 1, 5 / 16), (1, 1, 1 / 16)]
    pal = MEASURED
    for y in range(H):
        rev = y & 1
        xs = range(W - 1, -1, -1) if rev else range(W)
        for x in xs:
            j = (y * W + x) * 3
            r = min(255.0, max(0.0, buf[j])); g = min(255.0, max(0.0, buf[j + 1])); b = min(255.0, max(0.0, buf[j + 2]))
            best, bd = 0, 1e18
            for i, (pr, pg, pb) in enumerate(pal):
                dr, dg, db = r - pr, g - pg, b - pb
                rm = (r + pr) / 2
                d = (2 + rm / 256) * dr * dr + 4 * dg * dg + (2 + (255 - rm) / 256) * db * db
                if d < bd:
                    bd, best = d, i
            idx[y * W + x] = best
            pr, pg, pb = pal[best]
            er, eg, eb = (r - pr) * STRENGTH, (g - pg) * STRENGTH, (b - pb) * STRENGTH
            for dx, dy, wgt in K:
                xx = x - dx if rev else x + dx
                yy = y + dy
                if 0 <= xx < W and yy < H:
                    t = (yy * W + xx) * 3
                    buf[t] += er * wgt; buf[t + 1] += eg * wgt; buf[t + 2] += eb * wgt
    return idx


def write_bmp(path, idx, W, H):
    row = (W * 3 + 3) // 4 * 4
    data = bytearray(row * H)
    for y in range(H):
        o = (H - 1 - y) * row
        for x in range(W):
            r, g, b = PURE[idx[y * W + x]]
            p = o + x * 3
            data[p], data[p + 1], data[p + 2] = b, g, r
    hdr = b'BM' + struct.pack('<IHHI', 54 + len(data), 0, 0, 54)
    hdr += struct.pack('<IiiHHIIiiII', 40, W, H, 1, 24, 0, len(data), 2835, 2835, 0, 0)
    with open(path, 'wb') as f:
        f.write(hdr + data)


def preview(path, idx, W, H):
    im = Image.new('RGB', (W, H))
    im.putdata([MEASURED[i] for i in idx])
    im.save(path)


if __name__ == '__main__':
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('out')
    ap.add_argument('images', nargs='+', help='image, or image@focus (0=top .. 1=bottom) to move the crop')
    ap.add_argument('--paysage', action='store_true', help='force 800x480 even for portrait photos')
    ap.add_argument('--start', type=int, default=1, help='first photo number')
    a = ap.parse_args()
    out = a.out
    os.makedirs(out, exist_ok=True)
    for n, arg in enumerate(a.images, a.start):
        src, _, f = arg.partition('@')
        im = prepare(src, a.paysage, float(f) if f else None)
        idx = dither(im)
        base = os.path.join(out, f'photo_{n:02d}')
        write_bmp(base + '.bmp', idx, *im.size)
        preview(base + '_apercu.png', idx, *im.size)
        print(base + '.bmp', im.size)
