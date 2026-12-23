#!/usr/bin/env python3
"""Illustrations for the project page: Pexels photos (free licence, credited on the page)
cropped to the frame's 800x480 and dithered to its six inks by ../../convert.py, so the page
shows what the e-paper really looks like.

usage: python3 docs/tools/make_images.py PHOTO_DIR [--bmp OUT_DIR]
  PHOTO_DIR holds the original Pexels downloads named below (they are not kept in the repo).
  --bmp also writes ready-to-send BMPs, e.g. to feed firmware/tools/mock_server.py.
Writes docs/img/<name>.png (six inks) and docs/img/<name>-original.jpg (the crop before dithering).
"""
import os, shutil, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, ROOT)
import convert  # noqa: E402

# name, Pexels file, vertical crop position (0 = top, 1 = bottom), photographer
PHOTOS = [
    ('balloons', 'pexels-francesco-ungaro-2325446.jpg', 0.45, 'Francesco Ungaro'),
    ('oysters', 'pexels-mike-art-visual-creator-photography-and-video-2159421235-36590977.jpg', 0.62, 'Mike Art Visual Creator'),
    ('winter', 'pexels-byramblc-35690487.jpg', 0.5, 'byramblc'),
    ('guitar', 'pexels-kutlay-uyar-153699421-11263928.jpg', 0.27, 'Kutlay Uyar'),
]

if __name__ == '__main__':
    src_dir = sys.argv[1]
    bmp_dir = sys.argv[sys.argv.index('--bmp') + 1] if '--bmp' in sys.argv else None
    out = os.path.join(ROOT, 'docs', 'img')
    os.makedirs(out, exist_ok=True)
    for name, fname, focus, _ in PHOTOS:
        im = convert.prepare(os.path.join(src_dir, fname), landscape=True, focus=focus)
        im.save(os.path.join(out, f'{name}-original.jpg'), quality=84, optimize=True)
        idx = convert.dither(im)
        convert.preview(os.path.join(out, f'{name}.png'), idx, *im.size)
        if bmp_dir:
            os.makedirs(bmp_dir, exist_ok=True)
            convert.write_bmp(os.path.join(bmp_dir, f'{name}.bmp'), idx, *im.size)
        print(name)
