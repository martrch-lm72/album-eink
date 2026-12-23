#!/usr/bin/env python3
"""Online demo of the frame's own page: the real firmware page (firmware/main/www/index.html)
with demo_mock.js in front of it, a pretend frame that answers its requests inside the browser.

usage: python3 docs/tools/make_demo.py      (writes docs/demo/index.html; run again after editing the page)
"""
import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))

if __name__ == '__main__':
    page = open(os.path.join(ROOT, 'firmware', 'main', 'www', 'index.html'), encoding='utf-8').read()
    mock = open(os.path.join(ROOT, 'docs', 'tools', 'demo_mock.js'), encoding='utf-8').read()
    assert '</head>' in page
    page = page.replace('</head>', '<meta name="robots" content="noindex">\n<script>\n' + mock + '</script>\n</head>', 1)
    out = os.path.join(ROOT, 'docs', 'demo')
    os.makedirs(out, exist_ok=True)
    open(os.path.join(out, 'index.html'), 'w', encoding='utf-8').write(page)
    print('docs/demo/index.html', len(page) // 1024, 'kB')
