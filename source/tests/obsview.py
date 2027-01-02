"""Goggles View without OBS:  python3 tests/obsview.py   (about 15 s, no dependencies; with ffmpeg on PATH also real H.264 and H.265 over UDP)"""
import json, os, shutil, socket, subprocess, sys, time, urllib.error, urllib.request
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import live, obsview
v = obsview.View(port=0); bad = []
def check(what, ok): print('ok  ' if ok else 'BAD ', what, flush=True); ok or bad.append(what)
def state(): return v.state()['state']
def until(s, limit=3):
    t = time.monotonic()
    while time.monotonic() - t < limit:
        if state() == s: return time.monotonic() - t
        time.sleep(.005)
    return None
def feed(sec, same=False, n=[0]):
    t = time.monotonic()
    while time.monotonic() - t < sec: n[0] += not same; v.show(64, 48, bytes([n[0] & 255]) * (64 * 48 * 3), (1440, 1080)); time.sleep(.03)
check('before the first picture: waiting', state() == 'waiting')
feed(.3); check('pictures: ok', state() == 'ok')
t = until('lost'); check(f'no new ones: lost after {t or 9:.2f} s', t and .4 < t < .7)
feed(.2); check('back again: ok at once', state() == 'ok')
v.none(); check('the source says there is none: lost at once', state() == 'lost')
feed(.1); v.has_signal(False); feed(.3); check('short fade: still ok', state() == 'ok'); feed(.4); check('pictures without lock (snow): lost', state() == 'lost'); v.has_signal(True); feed(.05); check('lock again: ok', state() == 'ok')
feed(2.2, same=True); check('the same picture over and over: said', state() == 'same'); feed(.1)
# another page in a browser must not get the picture
def get(path='/state', **h):
    try: return urllib.request.build_opener(urllib.request.ProxyHandler({})).open(urllib.request.Request(f'http://127.0.0.1:{v.port}{path}', headers={k.replace('_', '-'): x for k, x in h.items()}), timeout=3).status
    except urllib.error.HTTPError as x: return x.code
check('own page: yes', get() == 200 and get(Origin='http://absolute') == 200 and get('/') == 200 and get('/view.js') == 200)
check('other web pages: no', get(Origin='https://example.com') == 403 and get(Origin='null') == 403 and get(Host='evil.example:5780') == 403 and get('/../live.py') == 404)
# the picture's way: header and dots arrive as they were; without "ack" no second picture is sent
w = live.Web(v.port, '/ws'); got = []; feed(.1)
def pictures(sec):
    n = 0; t = time.monotonic()
    while time.monotonic() - t < sec:
        try: a, b = w.recv()
        except socket.timeout: break
        if b: n += 1; got.append(b)
    return n
import threading
run = lambda: threading.Thread(target=feed, args=(1,), daemon=True).start()
run(); a = pictures(.5); check('one picture until it was drawn', a == 1 and len(got[0]) == 16 + 64 * 48 * 3 and got[0][:4] == b'OGV1'); w.send(b'ack'); check('then the next', pictures(.3) == 1); w.close(); time.sleep(.6)
# the goggles stopped
class G: what = 'open58'; asked = time.monotonic() - 3
v.goggles = G; check('the goggles stopped asking: said', state() == 'stuck'); G.asked = 0; G.what = 'signal 5732'; check('decoded in the goggles: no false warning', state() == 'unseen'); v.goggles = None
ff = shutil.which('ffmpeg')
for codec, x in (('libx264', ['-tune', 'zerolatency']), ('libx265', ['-tune', 'zerolatency', '-x265-params', 'log-level=none:keyint=30'])) if ff else ():
    a = obsview.Alone(v, tell=lambda t: None); a.start('receiver 5791'); time.sleep(.3); n = v.n
    p = subprocess.Popen([ff, '-loglevel', 'error', '-re', '-f', 'lavfi', '-i', 'testsrc2=size=1280x720:rate=60', '-c:v', codec, '-preset', 'ultrafast', '-g', '30', *x, '-pix_fmt', 'yuv420p', '-f', 'mpegts', 'udp://127.0.0.1:5791?pkt_size=1316'], stdin=subprocess.DEVNULL)
    ok = until('ok', 8); time.sleep(3); s = v.state(); check(f'{codec} over UDP: picture, {s["fps"]:.0f} a second', ok is not None and s['state'] == 'ok' and v.frame[:2] == (1280, 720) and s['fps'] > 15)
    p.kill(); p.wait(); t = until('lost'); check(f'{codec}: sender stopped, lost after {t or 9:.2f} s', t and t < 1.5); a.close()
v.close(); print('ALL GOOD' if not bad else f'{len(bad)} BAD'); sys.exit(bool(bad))
