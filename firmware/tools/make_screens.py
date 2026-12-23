#!/usr/bin/env python3
"""Draw the frame's own e-paper screens (config-mode explanation, empty album)
and pack them in the panel's native format, run-length encoded, ready to embed in the firmware.

Panel format: 800x480, 4 bits per pixel (two pixels per byte, left pixel in the
high nibble), colour indices 0 black, 1 white, 2 yellow, 3 red, 5 blue, 6 green,
and the panel is mounted upside down (the Waveshare code draws with a 180° turn).

usage: python3 make_screens.py      (writes ../main/assets/*.rle and out/*.png previews)
"""
import os
import re
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, '..', 'main', 'assets')
PREVIEW = os.path.join(HERE, 'out')
W, H = 800, 480

def _config(key):
    src = open(os.path.join(HERE, '..', 'main', 'album_config.h'), encoding='utf-8').read()
    return re.search(r'#define\s+' + key + r'\s+"([^"]*)"', src).group(1)


SSID = _config('ALBUM_WIFI_SSID')
PASSWORD = _config('ALBUM_WIFI_PASSWORD')
ADDRESS = '192.168.4.1'

BLACK, WHITE, YELLOW, RED, BLUE, GREEN = (0, 0, 0), (255, 255, 255), (255, 255, 0), (255, 0, 0), (0, 0, 255), (0, 255, 0)
INDEX = {BLACK: 0, WHITE: 1, YELLOW: 2, RED: 3, BLUE: 5, GREEN: 6}

# Bricolage Grotesque (SIL OFL), the project's typeface; Pillow reads the variable woff2 directly.
FONT = os.path.join(HERE, '..', '..', 'docs', 'fonts', 'bricolage-grotesque-latin.woff2')


def font(size, weight=400):
    f = ImageFont.truetype(FONT, size)
    f.set_variation_by_axes([weight])
    return f


def dots(d, cx, cy, r, step=12, dot=3, colour=RED):
    """A halftone dot field fading out from its centre, like the riso cover of the project page."""
    for y in range(cy - r, cy + r + 1, step):
        for x in range(cx - r, cx + r + 1, step):
            k = 1 - ((x - cx) ** 2 + (y - cy) ** 2) ** .5 / r
            if k > 0:
                s = max(1, round(dot * min(1, k * 1.6)))
                d.ellipse((x - s, y - s, x + s, y + s), fill=colour)


def dashed_box(d, x0, y0, x1, y1, dash=10, gap=7, width=3):
    """The dashed cut-out line of a coupon."""
    for x in range(x0, x1, dash + gap):
        d.line((x, y0, min(x + dash, x1), y0), fill=BLACK, width=width)
        d.line((x, y1, min(x + dash, x1), y1), fill=BLACK, width=width)
    for y in range(y0, y1, dash + gap):
        d.line((x0, y, x0, min(y + dash, y1)), fill=BLACK, width=width)
        d.line((x1, y, x1, min(y + dash, y1)), fill=BLACK, width=width)


def page(title):
    """Yellow cover stock, the name printed in blue over a misregistered red pull."""
    im = Image.new('RGB', (W, H), YELLOW)
    d = ImageDraw.Draw(im)
    dots(d, 760, 40, 150)
    big = font(58, 700)
    d.text((40 + 4, 20 + 3), SSID, font=big, fill=RED)
    d.text((40, 20), SSID, font=big, fill=BLUE)
    d.text((42, 92), title, font=font(30, 700), fill=BLACK)
    return im, d


def footer(d, line1, line2):
    d.rectangle((0, 398, W, H), fill=BLACK)
    d.text((40, 410), line1, font=font(25, 700), fill=YELLOW)
    d.text((40, 442), line2, font=font(21), fill=WHITE)


TEXT = {
    'fr': {
        'config_title': 'Ajouter ou retirer des photos',
        'steps': [
            ('Connectez-vous au Wi-Fi', '« {ssid} »   mot de passe : {pw}'),
            ("Ouvrez l'album", "La page s'ouvre seule, sinon allez sur {addr}"),
            ('Ajoutez ou retirez des photos', 'depuis un ordinateur ou un téléphone'),
        ],
        'config_foot': ('Pour terminer : appuyez 2 secondes sur BOOT,',
                        'ou sur « Terminer » dans la page. Le diaporama reprend ensuite.'),
        'empty_title': "L'album est vide",
        'empty_lines': ('Aucune photo trouvée sur la carte SD.',
                        'Appuyez 5 secondes sur le bouton BOOT pour ouvrir',
                        "l'album en Wi-Fi et ajouter des photos."),
        'empty_foot': ('Vérifiez aussi que la carte SD est bien insérée.',
                       'Le cadre se rendort ensuite pour économiser la batterie.'),
    },
    'en': {
        'config_title': 'Add or remove photos',
        'steps': [
            ('Join the Wi-Fi', '“{ssid}”   password: {pw}'),
            ('Open the album', 'The page opens by itself, otherwise go to {addr}'),
            ('Add or remove photos', 'from a computer or a phone'),
        ],
        'config_foot': ('To finish: hold BOOT for 2 seconds,',
                        'or press “Finish” on the page. The slideshow then resumes.'),
        'empty_title': 'The album is empty',
        'empty_lines': ('No photo found on the SD card.',
                        'Hold the BOOT button for 5 seconds to open',
                        'the album over Wi-Fi and add photos.'),
        'empty_foot': ('Also check that the SD card is inserted.',
                       'The frame then goes back to sleep to save the battery.'),
    },
}


def steps_box(d, steps, y0=146, y1=378):
    x0, x1 = 32, 768
    d.rectangle((x0, y0, x1, y1), fill=WHITE)
    dashed_box(d, x0, y0, x1, y1)
    y = y0 + 16
    for n, (head, sub) in enumerate(steps, 1):
        d.text((x0 + 28, y - 6), str(n), font=font(52, 700), fill=RED)
        d.text((x0 + 84, y - 2), head, font=font(27, 700), fill=BLACK)
        d.text((x0 + 84, y + 33), sub, font=font(21), fill=BLACK)
        y += 72


def fill(text):
    return text.format(ssid=SSID, pw=PASSWORD, addr=ADDRESS)


def config_screen(lang):
    T = TEXT[lang]
    im, d = page(T['config_title'])
    steps_box(d, [(h, fill(s)) for h, s in T['steps']])
    footer(d, *T['config_foot'])
    return im


def empty_screen(lang):
    T = TEXT[lang]
    im, d = page(T['empty_title'])
    x0, y0, x1, y1 = 32, 156, 768, 340
    d.rectangle((x0, y0, x1, y1), fill=WHITE)
    dashed_box(d, x0, y0, x1, y1)
    a, b, c = T['empty_lines']
    d.text((x0 + 30, y0 + 26), a, font=font(29, 700), fill=BLACK)
    d.text((x0 + 30, y0 + 80), b, font=font(23), fill=BLACK)
    d.text((x0 + 30, y0 + 114), c, font=font(23), fill=BLACK)
    footer(d, *T['empty_foot'])
    return im


def welcome_screen():
    """First start after installing: bilingual, the language is chosen on the page."""
    im, d = page('Bienvenue  ·  Welcome')
    steps_box(d, [
        ('Wi-Fi « {ssid} »'.format(ssid=SSID), fill('mot de passe / password : {pw}')),
        ("Ouvrez l'album  ·  Open the album", fill('{addr}  (souvent automatique / usually automatic)')),
        ('Langue, rythme  ·  Language, pace', 'puis vos photos  ·  then your photos'),
    ])
    footer(d, 'Passer / Skip : BOOT 2 s', 'Le diaporama démarre ensuite  ·  The slideshow starts afterwards.')
    return im


def rle(data):
    """(count, byte) pairs, count 1-255: flat screens shrink from 192 kB to a few kB."""
    out, i = bytearray(), 0
    while i < len(data):
        j = i
        while j < len(data) and j - i < 255 and data[j] == data[i]:
            j += 1
        out += bytes((j - i, data[i]))
        i = j
    return bytes(out)


def pack(im):
    """Snap every pixel to the 6 panel colours (no dithering: flat text and shapes), turn 180°, pack 4 bpp."""
    pal = list(INDEX)
    px = im.convert('RGB').rotate(180).load()
    out = bytearray(W * H // 2)
    for y in range(H):
        for x in range(0, W, 2):
            a, b = (min(pal, key=lambda c: sum((p - q) ** 2 for p, q in zip(px[x + i, y], c))) for i in (0, 1))
            out[y * W // 2 + x // 2] = INDEX[a] << 4 | INDEX[b]
    return bytes(out)


if __name__ == '__main__':
    os.makedirs(ASSETS, exist_ok=True)
    os.makedirs(PREVIEW, exist_ok=True)
    for f in os.listdir(ASSETS):
        if f.startswith('screen_') and f.endswith('.bin'):
            os.remove(os.path.join(ASSETS, f))
    screens = [('screen_welcome', welcome_screen)]
    for lang in TEXT:
        screens += [(f'screen_config_{lang}', lambda l=lang: config_screen(l)),
                    (f'screen_empty_{lang}', lambda l=lang: empty_screen(l))]
    for name, fn in screens:
        im = fn()
        im.save(os.path.join(PREVIEW, name + '.png'))
        data = rle(pack(im))
        open(os.path.join(ASSETS, name + '.rle'), 'wb').write(data)
        print(name, len(data), 'bytes')
