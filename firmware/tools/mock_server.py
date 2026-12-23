#!/usr/bin/env python3
"""Local stand-in for the frame's config-mode HTTP API, to work on the web UI without the device.

usage: python3 mock_server.py [PORT] [PHOTO_DIR]      (MOCK_FIRST=1 to act as a frame on its first start)
PHOTO_DIR defaults to a scratch folder, seeded with a copy of ../../export/photo_??.bmp if you
keep test photos there (git-ignored; originals are never touched).
"""
import json, os, re, shutil, sys, tempfile, time, glob
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs, unquote

HERE = os.path.dirname(os.path.abspath(__file__))
WWW = os.path.join(HERE, '..', 'main', 'www', 'index.html')
PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
if len(sys.argv) > 2:
    PHOTOS = sys.argv[2]
else:
    PHOTOS = os.path.join(tempfile.gettempdir(), 'photopainter-mock')
    if not os.path.isdir(PHOTOS):
        os.makedirs(PHOTOS)
        for f in sorted(glob.glob(os.path.join(HERE, '..', '..', 'export', 'photo_??.bmp'))):
            shutil.copy(f, PHOTOS)
THUMBS = os.path.join(PHOTOS, '.thumbs')
os.makedirs(THUMBS, exist_ok=True)
NAME_OK = re.compile(r'^[\w-]{1,48}\.bmp$', re.I)
ORDER = os.path.join(PHOTOS, 'album_ordre.txt')
STATE = {'current': 'photo_03.bmp', 'interval': 10, 'night': False, 'from': 22, 'to': 7, 'time': 0,
         'lang': 'fr', 'setup': os.environ.get('MOCK_FIRST') != '1'}   # MOCK_FIRST=1: first start after installing


def ordered():
    names = sorted(f for f in os.listdir(PHOTOS) if NAME_OK.match(f))
    saved = open(ORDER).read().split() if os.path.exists(ORDER) else []
    head = [n for n in saved if n in names]
    return head + [n for n in names if n not in head]


def bmp_size(path):
    with open(path, 'rb') as f:
        h = f.read(26)
    return int.from_bytes(h[18:22], 'little', signed=True), abs(int.from_bytes(h[22:26], 'little', signed=True))


class H(BaseHTTPRequestHandler):
    def _send(self, code, body=b'', ctype='text/plain; charset=utf-8'):
        if isinstance(body, str):
            body = body.encode()
        self.send_response(code)
        self.send_header('Content-Type', ctype)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _settings(self):
        st = {k: STATE[k] for k in ('interval', 'night', 'from', 'to', 'lang', 'setup')}
        st['time'] = int(time.time()) if STATE['time'] else 0
        st['timeOk'] = bool(STATE['time'])
        return st

    def _name(self, q):
        n = unquote(q.get('name', [''])[0])
        return n if NAME_OK.match(n) else None

    def do_GET(self):
        u = urlparse(self.path)
        if u.path in ('/', '/index.html'):
            return self._send(200, open(WWW, 'rb').read(), 'text/html; charset=utf-8')
        if u.path == '/api/list':
            ph = []
            for f in ordered():
                if True:
                    w, h = bmp_size(os.path.join(PHOTOS, f))
                    ph.append({'name': f, 'w': w, 'h': h, 'size': os.path.getsize(os.path.join(PHOTOS, f))})
            st = shutil.disk_usage(PHOTOS)
            return self._send(200, json.dumps({'photos': ph, 'free': min(st.free, 14 << 30), 'total': 15 << 30, 'current': STATE['current']}), 'application/json')
        if u.path == '/api/settings':
            return self._send(200, json.dumps(self._settings()), 'application/json')
        m = re.match(r'^/(photos|thumbs)/(.+)$', u.path)
        if m:
            name = unquote(m.group(2))
            path = os.path.join(PHOTOS if m.group(1) == 'photos' else THUMBS, os.path.basename(name))
            if os.path.isfile(path):
                time.sleep(0.15)  # roughly the frame's SD + Wi-Fi latency
                return self._send(200, open(path, 'rb').read(), 'image/bmp' if path.endswith('.bmp') else 'image/jpeg')
            return self._send(404, 'introuvable')
        self._send(404, 'introuvable')

    def do_POST(self):
        u = urlparse(self.path)
        q = parse_qs(u.query)
        body = self.rfile.read(int(self.headers.get('Content-Length') or 0))
        if u.path in ('/api/upload', '/api/thumb', '/api/delete'):
            name = self._name(q)
            if not name:
                return self._send(400, 'nom de fichier invalide')
            if u.path == '/api/upload':
                if body[:2] != b'BM':
                    return self._send(400, "ce n'est pas un BMP")
                time.sleep(len(body) / 600_000)  # ~600 kB/s like the hotspot
                open(os.path.join(PHOTOS, name), 'wb').write(body)
            elif u.path == '/api/thumb':
                open(os.path.join(THUMBS, name + '.jpg'), 'wb').write(body)
            else:
                for p in (os.path.join(PHOTOS, name), os.path.join(THUMBS, name + '.jpg')):
                    if os.path.exists(p):
                        os.remove(p)
            return self._send(200, 'ok')
        if u.path == '/api/settings':
            # like the firmware: any subset of the parameters, the others keep their value
            iv = int(q.get('interval', [STATE['interval']])[0])
            lang = q.get('lang', [STATE['lang']])[0]
            if iv not in (10, 30, 60, 180, 1440) or lang not in ('fr', 'en'):
                return self._send(400, 'réglage refusé')
            STATE.update(interval=iv, lang=lang, night=q.get('night', ['1' if STATE['night'] else '0'])[0] == '1',
                         **{'from': int(q.get('from', [STATE['from']])[0]), 'to': int(q.get('to', [STATE['to']])[0])})
            if 'setup' in q:
                STATE['setup'] = q['setup'][0] == '1'
            return self._send(200, json.dumps(self._settings()), 'application/json')
        if u.path == '/api/time':
            STATE['time'] = int(q.get('t', ['0'])[0])
            return self._send(200, 'ok')
        if u.path == '/api/shuffle':
            import random
            names = ordered(); random.shuffle(names)
            open(ORDER, 'w').write('\n'.join(names) + '\n')
            if names: STATE['current'] = names[0]
            return self._send(200, 'ok')
        if u.path == '/api/exit':
            return self._send(200, 'ok')
        self._send(404, 'introuvable')


if __name__ == '__main__':
    print(f'http://127.0.0.1:{PORT}/  photos: {PHOTOS}', flush=True)
    ThreadingHTTPServer(('127.0.0.1', PORT), H).serve_forever()
