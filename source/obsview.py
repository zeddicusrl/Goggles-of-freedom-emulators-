"""Goggles View for OBS: hands the picture of live.py's sources to OBS on this computer, with a clear warning when the signal is lost.
By itself:        python3 obsview.py [test | open58 | receiver PORT | camera NAME | window NAME | screen | file PATH]
In an emulator:   obs = yes in settings.txt; OBS then gets the picture that goes into the goggles.
OBS shows obs/goggles-view.html (picture and warning) or obs/warning-only.html (only the warning, to lie on top of any other source).
For the bench and for recording, NOT FOR FLYING. Only reads; nothing leaves this computer. SPDX: MIT"""
import base64, hashlib, http.server, json, os, socket, struct, sys, threading, time, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__)); PORT = 5780; HERE in sys.path or sys.path.insert(0, HERE)
import live
LOST = .5              # no new picture for so long: lost
SAME = 2.0             # exactly the same picture for so long: said too. A receiver or capture device may repeat its last one
STUCK = 2.0            # the goggles did not ask for a picture for so long
IN_GOGGLES = ('signal', 'hdzero', 'avatar', 'ascent', 'openipc', 'radio')       # decoded inside the goggles: the computer never sees that picture
FILES = {'/': ('goggles-view.html', 'text/html'), '/goggles-view.html': ('goggles-view.html', 'text/html'), '/warning': ('warning-only.html', 'text/html'), '/warning-only.html': ('warning-only.html', 'text/html'), '/view.js': ('view.js', 'text/javascript'), '/view.css': ('view.css', 'text/css')}

class View:
    def __init__(self, port=PORT, goggles=None):
        self.goggles = goggles; self.cv = threading.Condition(); self.label = ''; self.n = 0; self.frame = None; self.at = None; self.changed = 0; self.gone = True; self.unlocked = None; self.times = []
        view = self
        class H(http.server.BaseHTTPRequestHandler):
            protocol_version = 'HTTP/1.1'; timeout = 10
            def log_message(self, *a): pass
            def do_GET(self): view._get(self)
        class S(http.server.ThreadingHTTPServer):
            daemon_threads = True; allow_reuse_address = os.name != 'nt'       # on Windows it would let two programs have the port
            def handle_error(self, *a): pass
        self.server = S(('127.0.0.1', port), H); self.port = self.server.server_address[1]; threading.Thread(target=self.server.serve_forever, daemon=True).start()
    # -- from the source
    def show(self, w, h, b, size):
        now = time.monotonic()
        with self.cv:
            if not self.frame or self.frame[:2] != (w, h) or self.frame[3] != b: self.changed = now
            self.n += 1; self.frame = (w, h, size, b); self.at = now; self.gone = False; self.times = (self.times + [now])[-60:]; self.cv.notify_all()
    def none(self):
        with self.cv: self.gone = True; self.unlocked = None; self.times = []; self.cv.notify_all()
    def has_signal(self, yes):
        with self.cv: self.unlocked = None if yes else self.unlocked or time.monotonic()
    def text(self, t): self.label = t
    def close(self): self.server.shutdown(); self.server.server_close()
    # -- how it is
    def state(self):
        """ok | same | lost | waiting (no picture came yet) | unseen (decoded in the goggles) | stuck (the goggles stopped)"""
        with self.cv:
            now = time.monotonic(); age = None if self.at is None else now - self.at; g = self.goggles; what = g.what if g else ''
            if g and g.asked and now - g.asked > STUCK: s, since = 'stuck', now - g.asked
            elif what.split(' ')[0].lower() in IN_GOGGLES: s, since = 'unseen', 0
            elif age is None: s, since = 'waiting', 0
            elif self.gone or age > LOST: s, since = 'lost', age
            elif self.unlocked and now - self.unlocked > LOST: s, since = 'lost', now - self.unlocked
            elif now - self.changed > SAME: s, since = 'same', now - self.changed
            else: s, since = 'ok', 0
            t = [x for x in self.times if x > now - 3]; fps = (len(t) - 1) / (t[-1] - t[0]) if len(t) > 2 and t[-1] > t[0] else 0
            return {'state': s, 'since': round(since, 2), 'label': self.label, 'fps': round(fps, 1), 'picture': self.n}
    # -- to OBS
    def _get(self, h):
        """only for pages of ours: another web page in a browser on this computer must not get the picture"""
        host = h.headers.get('Host', ''); origin = h.headers.get('Origin'); own = (f'127.0.0.1:{self.port}', f'localhost:{self.port}'); p = urllib.parse.urlsplit(h.path).path
        if host not in own or origin not in (None, 'http://absolute', *('http://' + o for o in own)): return self._answer(h, 403, b'no', 'text/plain')     # http://absolute: what OBS calls a local file
        if p == '/ws': return self._ws(h)
        if p == '/state': return self._answer(h, 200, json.dumps(self.state()).encode(), 'application/json')
        if p not in FILES: return self._answer(h, 404, b'not here', 'text/plain')
        with open(os.path.join(HERE, 'obs', FILES[p][0]), 'rb') as f: self._answer(h, 200, f.read(), FILES[p][1] + '; charset=utf-8')
    def _answer(self, h, code, b, kind):
        h.send_response(code); h.send_header('Content-Type', kind); h.send_header('Content-Length', str(len(b))); h.send_header('Cache-Control', 'no-store'); h.end_headers(); h.wfile.write(b)
    def _ws(self, h):
        key = h.headers.get('Sec-WebSocket-Key')
        if not key: return self._answer(h, 400, b'a WebSocket only', 'text/plain')
        h.send_response(101); h.send_header('Upgrade', 'websocket'); h.send_header('Connection', 'Upgrade'); h.send_header('Sec-WebSocket-Accept', base64.b64encode(hashlib.sha1((key + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest()).decode()); h.end_headers(); h.wfile.flush(); h.close_connection = True
        s = h.connection; s.settimeout(None); s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1); c = {'ready': True, 'pictures': True, 'dead': False}
        def read():
            try:
                while True:
                    a, n = h.rfile.read(2); n &= 127
                    if n > 125 or a & 15 == 8: break
                    m = h.rfile.read(4); d = bytes(x ^ m[i & 3] for i, x in enumerate(h.rfile.read(n)))
                    with self.cv:
                        if d == b'ack': c['ready'] = True
                        elif d == b'state only': c['pictures'] = False
                        self.cv.notify_all()
            except (OSError, ValueError): pass
            with self.cv: c['dead'] = True; self.cv.notify_all()
        threading.Thread(target=read, daemon=True).start()
        def send(op, *parts):
            n = sum(len(p) for p in parts); s.sendall(bytes([0x80 | op]) + (bytes([n]) if n < 126 else struct.pack('>BH', 126, n) if n < 65536 else struct.pack('>BQ', 127, n)))
            for p in parts: s.sendall(p)
        seen = self.n; told = 0
        try:
            while not c['dead']:
                with self.cv:
                    fresh = lambda: c['dead'] or c['ready'] and c['pictures'] and self.n != seen and not self.gone
                    self.cv.wait_for(fresh, max(0, told + .1 - time.monotonic())); f = self.frame if fresh() and not c['dead'] else None
                    if f: seen = self.n; c['ready'] = False; age = time.monotonic() - self.at
                if time.monotonic() - told >= .1: told = time.monotonic(); send(1, json.dumps(self.state()).encode())
                if f and time.monotonic() - self.at < LOST: w, hh, size, b = f; send(2, struct.pack('<4s4HI', b'OGV1', w, hh, *size, round(age * 1000)), b)
                elif f: c['ready'] = True
        except OSError: pass
        finally:
            try: s.shutdown(socket.SHUT_RDWR)
            except OSError: pass

def test(a, rest):
    """a made-up picture that goes away for 5 of every 15 seconds, to try OBS without a drone"""
    w, h = 320, 180; rows = [bytes(c for x in range(w * 2) for c in ((x * 4 & 255, y, 160) if (x // 20) % 2 else (30, 60 + y // 2, x & 255))) for y in range(h)]; i = 0; a.text('a made-up test picture')
    while True:
        a.check(); time.sleep(.033); i += 1; t = time.monotonic() % 15
        if t < 10: k = i * 2 % w * 3; a.show(w, h, b''.join(r[k:k + w * 3] for r in rows), (1920, 1080))
live.SOURCES['test'] = test

class Alone(live.Live):
    """live.py's sources without goggles"""
    RECEIVER = {'source_rate': True, 'size': (1280, 720)}
    def __init__(self, view, tell=lambda t: print('[view] ' + t.replace('in the goggles', 'in OBS'), flush=True)):
        self.view, self.tell, self.what, self.child, self.said, self.thread, self.dead = view, tell, '', None, None, None, False; self.cv = threading.Condition()
    def show(self, w, h, b, size, origin=None): self.view.show(w, h, b, size)
    def none(self): self.view.none()
    def text(self, t): self.view.text(t)
    def put(self, k, m): pass
    def status(self): x = self.view.state(); return f'{self.what or "off"}: {x["state"]}, {x["fps"]:.0f} pictures a second'
    def close(self): self.stop(); self.dead = True
    def start(self, line):
        n = line.strip().split(' ')[0].lower()
        if n in IN_GOGGLES or n.endswith('-pc') or n in ('iq', 'flight'): self.tell(f'{n} works only in the emulator. Here: test, open58, receiver PORT, camera NAME, window NAME, screen, file PATH, off'); return
        super().start(line)

def settings(path):
    try: return {k.strip().lower(): v.strip() for k, v in (l.split('=', 1) for l in open(path, encoding='utf-8-sig') if '=' in l and not l.lstrip().startswith('#'))}
    except OSError: return {}
def main():
    line = ' '.join(sys.argv[1:]) or settings(os.path.join(HERE, 'settings.txt')).get('live', 'open58')
    try: v = View()
    except OSError as x: raise SystemExit(f'Port {PORT} is taken ({x}). Is Goggles View running already, or an emulator with obs = yes?')
    a = Alone(v); print(f'Goggles View for OBS. NOT FOR FLYING.\n  In OBS: Sources, +, Browser, tick "Local file", choose:\n  {os.path.join(HERE, "obs", "goggles-view.html")}\n  Width 1920, height 1080. To look without OBS: http://127.0.0.1:{v.port}/\n  Type another source here (test, open58, receiver 5600, camera NAME, window NAME, screen, file PATH), status, or off to end.\n'); a.start(line)
    try:
        for l in sys.stdin:
            l = l.strip()
            if l == 'off': break
            if l == 'status': print(a.status())
            elif l: a.start(l)
    except KeyboardInterrupt: pass
    a.close(); v.close()
if __name__ == '__main__': main()
