"""Live video for the emulator: takes a picture that this computer already has and shows it in the goggles, where DJI's live view would be.
Sources (settings.txt, or typed in the black window after the word live):
  open58          the picture Open58 shows (analog or HDZero, from a TP-Link or other USB adapter), taken from its link for OBS on this computer
  window NAME     a window with NAME in its title, for example an app that shows an HDMI capture device
  screen          the whole main screen
  camera NAME     a capture device by its name; needs ffmpeg
  file PATH       a video, over and over; needs ffmpeg
  receiver PORT   local MPEG-TS video from a real receiver (UDP, default 5600)
  signal          the raw analog signal, decoded by the goggles' own Analog mod instead of the PC, in slow motion (livesignal.py)
Only reads: nothing is transmitted, and nothing leaves this computer. SPDX: MIT"""
import base64, ctypes, json, os, re, shutil, socket, struct, subprocess, sys, threading, time, urllib.request
WINDOWS = os.name == 'nt'; MAC = sys.platform == 'darwin' or bool(os.environ.get('G3_AS_MAC'))
class Stop(Exception): pass
class Trouble(Exception): """said to the user as it is; tried again later"""

def rgb(b, r=0, g=1, bl=2, step=4):
    """three bytes a dot, red first, out of four"""
    o = bytearray(len(b) // step * 3); o[0::3] = b[r::step]; o[1::3] = b[g::step]; o[2::3] = b[bl::step]; return o
def fit(w, h, shape=None):
    """how large it is shown on the 1920 x 1080 screen"""
    s = shape or w / h; return (1920, max(2, round(1920 / s))) if s >= 16 / 9 else (max(2, round(1080 * s)), 1080)

# ---- Open58: the read-only link it has for OBS ----
def find_open58():
    for p in range(8080, 8100):
        try:
            with socket.create_connection(('127.0.0.1', p), .25): pass
            with urllib.request.build_opener(urllib.request.ProxyHandler({})).open(f'http://127.0.0.1:{p}/api/info', timeout=2) as r:
                if json.loads(r.read(4096)).get('host') in ('open58-host', 'kepyur-host'): return p
        except (OSError, ValueError, AttributeError): pass
class Web:
    """as much of a WebSocket as Open58 needs"""
    def __init__(self, port, path):
        self.s = socket.create_connection(('127.0.0.1', port), 5); self.b = bytearray()
        self.s.sendall(f'GET {path} HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {base64.b64encode(os.urandom(16)).decode()}\r\nSec-WebSocket-Version: 13\r\n\r\n'.encode())
        while b'\r\n\r\n' not in self.b: self._more()
        h, _, rest = bytes(self.b).partition(b'\r\n\r\n'); self.b = bytearray(rest)
        if b' 101 ' not in h.split(b'\r\n')[0]: raise OSError('Open58 did not accept the connection')
        self.s.settimeout(1)
    def _more(self):
        d = self.s.recv(1 << 20)
        if not d: raise OSError('closed')
        self.b += d
    def _take(self, n):
        while len(self.b) < n: self._more()
        r = bytes(self.b[:n]); del self.b[:n]; return r
    def send(self, d, op=1): self.s.sendall(bytes([0x80 | op, 0x80 | len(d)]) + bytes(4) + d)          # masked with zeros; short ones only
    def recv(self):
        """(text or None, bytes or None); raises socket.timeout when nothing came"""
        while len(self.b) < 2: self._more()
        self.s.settimeout(5)
        try:
            out = b''; kind = 0
            while True:
                a, n = self._take(2); fin, op, n = a & 128, a & 15, n & 127
                if n == 126: n = struct.unpack('>H', self._take(2))[0]
                elif n == 127: n = struct.unpack('>Q', self._take(8))[0]
                if n > 64 << 20: raise OSError('not a picture')
                d = self._take(n)
                if op == 8: raise OSError('closed')
                if op == 9: self.send(d[:100], 10); continue
                if op == 10: continue
                kind = op or kind; out += d
                if fin: return (out.decode('utf-8', 'replace'), None) if kind == 1 else (None, out)
        finally: self.s.settimeout(1)
    def close(self): self.s.close()
def label(st):
    w = st.get('watch') or {}; hd = str(w.get('kind', '')).lower().startswith('h'); ch = ' '.join(x for x in (str(w.get('name') or ''), f'{w["mhz"]:g} MHz' if isinstance(w.get('mhz'), (int, float)) else '') if x)
    return f'Live from Open58: {"HDZero" if hd else "analog"}{", " + ch if ch else ""} (decoded on the PC)'
def open58(live):
    port = find_open58()
    if not port: raise Trouble('Open58 is not running on this computer. Start ' + ('Open58' if MAC else 'Open58-Web.bat') + ' and watch a channel there; the picture then comes by itself.')
    live.say('Found Open58. Watch a channel there; its picture appears in the goggles.')
    try: w = Web(port, '/ws/view')
    except OSError as x: raise Trouble(f'Open58 did not hand over its picture ({x}). Is it version 0.1.0 or newer?')
    shape, last, pic, size, seen = 4 / 3, '', None, None, 0
    try:
        while True:
            live.check()
            try: t, b = w.recv()
            except socket.timeout:
                if time.time() - seen > 3: live.none()
                continue
            if t is not None:
                try: m = json.loads(t)
                except ValueError: continue
                if m.get('ev') == 'waiting': live.none()
                st = m.get('st') if m.get('ev') == 'status' else None
                if isinstance(st, dict) and st.get('watch'):
                    live.has_signal(st['watch'].get('locked') is not False)
                    hd = str(st['watch'].get('kind', '')).lower().startswith('h'); shape = (16 / 9 if st.get('aspect') == '16:9' else 4 / 3 if st.get('aspect') == '4:3' else shape) if hd else 4 / 3
                    if label(st) != last: last = label(st); live.text(last)
                if time.time() - seen > 3: live.none()
                continue
            if len(b) < 20: continue
            k, W, H = b[:4], *struct.unpack_from('<HH', b, 4)
            if k == b'KPFR' and len(b) == 16 + W * H * 4: pic = None; seen = time.time(); live.show(W, H, rgb(memoryview(b)[16:]), fit(W, H, shape))
            elif k == b'KPST':                                        # its "low latency": strips; as a screen would, keep the lines that did not come
                y0, y1 = struct.unpack_from('<HH', b, 8)
                if y0 < y1 <= H and len(b) == 20 + W * (y1 - y0) * 4:
                    if pic is None or size != (W, H): pic, size = bytearray(W * H * 3), (W, H)
                    pic[y0 * W * 3:y1 * W * 3] = rgb(memoryview(b)[20:]); 
                    if y1 == H or time.time() - seen > .05: seen = time.time(); live.show(W, H, bytes(pic), fit(W, H, shape))
            w.send(b'ack')
    except (OSError, struct.error) as x: raise Trouble('Open58 was closed.') from x
    finally: w.close()

# ---- a window or the screen of Windows ----
def grab(live, name):
    """name None: the whole main screen"""
    if MAC: return macscreen(live, name)
    if not WINDOWS: return x11(live, name)
    from ctypes import wintypes as T
    u, g = ctypes.WinDLL('user32', use_last_error=True), ctypes.WinDLL('gdi32'); P = ctypes.c_void_p
    for f, r, a in ((u.GetDC, P, [P]), (u.GetWindowDC, P, [P]), (u.ReleaseDC, ctypes.c_int, [P, P]), (u.PrintWindow, T.BOOL, [P, P, T.UINT]), (u.GetClientRect, T.BOOL, [P, P]), (u.GetWindowRect, T.BOOL, [P, P]), (u.ClientToScreen, T.BOOL, [P, P]), (u.IsWindow, T.BOOL, [P]), (u.IsIconic, T.BOOL, [P]), (u.IsWindowVisible, T.BOOL, [P]), (u.GetWindowTextW, ctypes.c_int, [P, T.LPWSTR, ctypes.c_int]), (u.GetSystemMetrics, ctypes.c_int, [ctypes.c_int]),
                    (g.CreateCompatibleDC, P, [P]), (g.CreateCompatibleBitmap, P, [P, ctypes.c_int, ctypes.c_int]), (g.CreateDIBSection, P, [P, P, T.UINT, P, P, T.DWORD]), (g.SelectObject, P, [P, P]), (g.DeleteObject, T.BOOL, [P]), (g.DeleteDC, T.BOOL, [P]), (g.SetStretchBltMode, ctypes.c_int, [P, ctypes.c_int]), (g.SetBrushOrgEx, T.BOOL, [P, ctypes.c_int, ctypes.c_int, P]), (g.StretchBlt, T.BOOL, [P] + [ctypes.c_int] * 4 + [P] + [ctypes.c_int] * 4 + [T.DWORD])): f.restype, f.argtypes = r, a
    try: u.SetThreadDpiAwarenessContext.restype = P; u.SetThreadDpiAwarenessContext.argtypes = [P]; u.SetThreadDpiAwarenessContext(P(-4 & (1 << 64) - 1))     # real dots, whatever the zoom of Windows
    except AttributeError: pass
    def own_dots(h):
        """Windows enlarges programs that don't know its zoom (150 % and so on), but PrintWindow draws them in their own, smaller size: that size for each dot of the screen"""
        try:
            s = ctypes.WinDLL('shcore'); u.MonitorFromWindow.restype = P; u.MonitorFromWindow.argtypes = [P, T.DWORD]; u.GetDpiForWindow.restype = T.UINT; u.GetDpiForWindow.argtypes = [P]; s.GetDpiForMonitor.restype = ctypes.c_long; s.GetDpiForMonitor.argtypes = [P, ctypes.c_int, P, P]
            x, y = T.UINT(), T.UINT(); own = u.GetDpiForWindow(h)
            return own / x.value if own and s.GetDpiForMonitor(u.MonitorFromWindow(h, 2), 0, ctypes.byref(x), ctypes.byref(y)) == 0 and x.value else 1
        except (AttributeError, OSError): return 1
    hwnd, title = None, 'the screen'
    if name is not None:
        found = []; EP = ctypes.WINFUNCTYPE(T.BOOL, P, P); u.EnumWindows.argtypes = [EP, P]
        def each(h, _):
            t = ctypes.create_unicode_buffer(300)
            if u.IsWindowVisible(h) and u.GetWindowTextW(h, t, 300) and name.lower() in t.value.lower() and ' emulator - Update ' not in t.value: found.append((h, t.value))
            return True
        u.EnumWindows(EP(each), None)
        if not found: raise Trouble(f'No open window has "{name}" in its title.')
        hwnd, title = found[0]
    live.text(f'Live from this computer: {title[:60]}'); live.say(f'Showing {title}.')
    sdc = u.GetDC(None); dc = g.CreateCompatibleDC(sdc); wdc = g.CreateCompatibleDC(sdc); made, bmp, bits, whole, wsize, printing = None, None, None, None, None, hwnd is not None; black = 0
    class RECT(ctypes.Structure): _fields_ = [(n, ctypes.c_long) for n in 'ltrb']
    class PT(ctypes.Structure): _fields_ = [('x', ctypes.c_long), ('y', ctypes.c_long)]
    try:
        while True:
            live.check(); t0 = time.time(); r, o, wr = RECT(), PT(), RECT()
            if hwnd is not None:
                if not u.IsWindow(hwnd): raise Trouble(f'The window "{title}" was closed.')
                if u.IsIconic(hwnd): live.none(); live.say(f'The window "{title}" is minimised, so it has no picture.'); live.wait(1); continue
                u.GetClientRect(hwnd, ctypes.byref(r)); u.ClientToScreen(hwnd, ctypes.byref(o)); u.GetWindowRect(hwnd, ctypes.byref(wr)); W, H = r.r, r.b
            else: W, H = u.GetSystemMetrics(0), u.GetSystemMetrics(1)
            if W < 16 or H < 16: live.wait(.5); continue
            k = min(1, 1280 / W, 720 / H); w, h = max(2, int(W * k)), max(2, int(H * k))
            if made != (w, h):
                bi = struct.pack('<IiiHHIIiiII', 40, w, -h, 1, 32, 0, 0, 0, 0, 0, 0); bits = P(); n = g.CreateDIBSection(dc, bi, 0, ctypes.byref(bits), None, 0)
                if not n: raise Trouble('Windows gave no memory for the picture.')
                g.SelectObject(dc, n); bmp and g.DeleteObject(bmp); bmp, made = n, (w, h); g.SetStretchBltMode(dc, 4); g.SetBrushOrgEx(dc, 0, 0, None)
            if printing:                                             # the window itself, also behind others
                size = (wr.r - wr.l, wr.b - wr.t)
                if wsize != size: n = g.CreateCompatibleBitmap(sdc, *size); g.SelectObject(wdc, n); whole and g.DeleteObject(whole); whole, wsize = n, size
                z = own_dots(hwnd); ok = u.PrintWindow(hwnd, wdc, 2); g.StretchBlt(dc, 0, 0, w, h, wdc, *(round(v * z) for v in (o.x - wr.l, o.y - wr.t, W, H)), 0xCC0020)
            else: ok = g.StretchBlt(dc, 0, 0, w, h, sdc, o.x, o.y, W, H, 0xCC0020)
            b = ctypes.string_at(bits, w * h * 4)
            if printing:
                black = black + 1 if not ok or not any(b[0::4 * 97]) and not any(b[1::4 * 97]) else 0
                if black >= 5: printing = False; live.say('That window can only be copied from the screen: keep it visible, with nothing on top of it.'); continue
            live.show(w, h, rgb(b, 2, 1, 0), fit(w, h)); live.wait(max(.001, 1 / 30 - (time.time() - t0)))
    finally:
        g.DeleteDC(dc); g.DeleteDC(wdc); bmp and g.DeleteObject(bmp); whole and g.DeleteObject(whole); u.ReleaseDC(None, sdc)
def macscreen(live, name):
    if name is not None: raise Trouble('Showing one window does not work on a Mac yet. Use  live screen  for the whole screen, or  live open58.')
    c = [x for x in cameras(True) if x[1].lower().startswith('capture screen')]
    if shutil.which('ffmpeg') and not c: raise Trouble('ffmpeg finds no screen on this Mac.')
    live.say('If nothing comes: System Settings, Privacy & Security, Screen Recording: allow Terminal, then start Terminal again.')
    video(live, ['-f', 'avfoundation', '-capture_cursor', '1', '-framerate', '30', '-i', f'{c[0][0] if c else 0}:none'], 'Live from this computer: the screen')
def x11(live, name):
    if name is None: a = ['-f', 'x11grab', '-framerate', '30', '-i', os.environ.get('DISPLAY', ':0')]
    else:
        r = subprocess.run(['xwininfo', '-root', '-tree'], capture_output=True, text=True) if shutil.which('xwininfo') else None
        if not r: raise Trouble('Needs xwininfo (sudo apt install x11-utils) to find a window.')
        ids = [l.split()[0] for l in r.stdout.splitlines() if '"' in l and name.lower() in l.split('"')[1].lower() and ' emulator - Update ' not in l]
        if not ids: raise Trouble(f'No open window has "{name}" in its title.')
        a = ['-f', 'x11grab', '-framerate', '30', '-window_id', ids[0], '-i', os.environ.get('DISPLAY', ':0')]
    video(live, a, f'Live from this computer: {name or "the screen"}')

# ---- everything ffmpeg can open ----
def video(live, args, what, feed=None, fast=False, source_rate=False, size=None):
    ff = shutil.which('ffmpeg') or next((p for p in (os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ffmpeg.exe'),) if os.path.isfile(p)), None)
    if not ff: raise Trouble('This needs ffmpeg. ' + ('In a new black window:  winget install Gyan.FFmpeg   then start the emulator again.' if WINDOWS else 'In a new Terminal window:  brew install ffmpeg   then start the emulator again.' if MAC else 'sudo apt install ffmpeg'))
    W, H = size or ((960, 540) if fast or source_rate else (1280, 720))
    f = f'scale=w={W}:h={H}:force_original_aspect_ratio=decrease,setsar=1,pad={W}:{H}:(ow-iw)/2:(oh-ih)/2'
    if fast:
        f = 'fps=30,' + f
    elif not feed and not source_rate:
        f += ',fps=30'
    p = subprocess.Popen([ff, '-hide_banner', '-loglevel', 'error', *([] if feed else ['-nostdin']), *args, '-an', '-vf', f, *(['-fps_mode', 'passthrough'] if source_rate else []), '-threads', '1', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.PIPE if feed else subprocess.DEVNULL)
    if feed: threading.Thread(target=feed, args=(p,), daemon=True).start()
    err = []; threading.Thread(target=lambda: err.extend(p.stderr.read().decode(errors='replace').splitlines()[-3:]), daemon=True).start(); live.child = p; live.text(what); n = W * H * 3; any_ = False
    try:
        while True:
            live.check(); b = p.stdout.read(n)
            if len(b) < n: time.sleep(.3); live.check(); raise Trouble('The picture stopped.' if any_ else 'ffmpeg could not open that: ' + re.sub(r'\[[^\]]* @ 0x\w+\] ', '', ' / '.join(err))[:300])
            if not any_: any_ = True; live.say('The picture is coming.')
            live.show(W, H, b, (1920, 1080))
    finally: live.child = None; p.kill(); p.wait()
def cameras(numbers=False):
    if MAC:
        ff = shutil.which('ffmpeg')
        if not ff: return []
        t = subprocess.run([ff, '-hide_banner', '-f', 'avfoundation', '-list_devices', 'true', '-i', ''], capture_output=True).stderr.decode(errors='replace').split('audio devices')[0]
        c = re.findall(r'\] \[(\d+)\] (.+)', t); return c if numbers else [n for _, n in c]
    if WINDOWS:
        ff = shutil.which('ffmpeg')
        if not ff: return []
        return re.findall(r'"([^"@]+)" \(video\)', subprocess.run([ff, '-hide_banner', '-list_devices', 'true', '-f', 'dshow', '-i', 'x'], capture_output=True).stderr.decode(errors='replace'))
    return ['/dev/' + v for v in sorted(os.listdir('/dev')) if v.startswith('video')]
def camera(live, name):
    if WINDOWS:
        c = cameras(); m = [x for x in c if name and name.lower() in x.lower()]
        if shutil.which('ffmpeg') and not m: raise Trouble(f'No capture device called "{name}". There is: ' + (', '.join(c) or 'none'))
        a = ['-f', 'dshow', '-rtbufsize', '64M', '-i', 'video=' + (m[0] if m else name)]
    elif MAC:
        c = cameras(True); m = [x for x in c if name.lower() in x[1].lower()]
        if shutil.which('ffmpeg') and not m: raise Trouble(f'No capture device called "{name}". There is: ' + (', '.join(x[1] for x in c) or 'none'))
        a = ['-f', 'avfoundation', '-framerate', '30', '-i', f'{m[0][0] if m else 0}:none']
    else: a = ['-f', 'v4l2', '-i', name or '/dev/video0']
    video(live, a, f'Live from the capture device {name}'[:120])
def file(live, path, source_rate=False):
    path = path.strip('"')
    if not os.path.isfile(path): raise Trouble(f'There is no file {path}')
    video(live, ['-re', '-stream_loop', '-1', '-i', path], 'A video file, not live: ' + os.path.basename(path)[:80], source_rate=source_rate)
def receiver(live, rest):
    port = rest or '5600'
    if not re.fullmatch('[0-9]{1,5}', port) or not 1024 <= int(port) <= 65535:
        raise Trouble('Use live receiver PORT with a UDP port from 1024 to 65535.')
    url = f'udp://127.0.0.1:{int(port)}?localaddr=127.0.0.1&fifo_size=4096&overrun_nonfatal=1&timeout=5000000'
    video(live, ['-flags', 'low_delay', '-protocol_whitelist', 'udp', '-f', 'mpegts', '-probesize', '262144',
                 '-analyzeduration', '200000', '-i', url], f'Receiver on local UDP {port}', **live.RECEIVER)

def signal(live, rest):
    import livesignal; livesignal.run(live, rest)
def iq(live, rest):
    import hostdecode
    hostdecode.stream(live, rest)

def digital(name):
    def play(live, rest):
        import livedigital
        return getattr(livedigital, name)(live, rest)
    return play

def on_pc(name):
    """avatar-pc, ascent-pc: decoded by this computer. The names without -pc keep testing the decoder in the goggles."""
    def play(live, rest):
        import hostdecode
        tool = 'kooka-core' if name == 'avatar' else 'ascent-rx'
        if not (hostdecode.BIN / tool).is_file():
            raise Trouble(f'Build the native receiver first, see native/README.md. Or use live {name}, which decodes in the goggles.')
        return hostdecode.replay(live, name, rest)
    return play

def flight(live, rest):
    try:
        from native.flight import source
    except ModuleNotFoundError as x:
        if x.name not in ('native', 'native.flight'): raise
        raise Trouble('live flight is only in the Goggles 2 and Goggles 3 emulators.')
    source(live, rest)


SOURCES = {'flight': flight, 'iq': iq, 'receiver': receiver, 'open58': lambda l, r: open58(l), 'window': grab, 'screen': lambda l, r: grab(l, None), 'camera': camera, 'file': file, 'file-rate': lambda l, r: file(l, r, True), 'signal': signal, **{n: digital(n) for n in ('hdzero', 'avatar', 'ascent', 'openipc', 'moonlight', 'radio')}, **{n + '-pc': on_pc(n) for n in ('avatar', 'ascent')}}
class Live:
    """One source at a time. The goggles see a pretend disk (served to QEMU as NBD, on this computer only): reading its beginning waits for the next message, and they
    read it again when they are done with the one before. So a picture never waits in a queue; the newest one goes out."""
    SIZE = 16 << 20
    STALE_SECONDS = .5
    RECEIVER = {'fast': True}
    view = None                 # obsview.View: gets the same pictures for OBS
    asked = 0                   # when the goggles last asked for a picture
    mark = None
    streaming = False
    last_picture = None
    replaced = 0
    def __init__(self, emu, tell=lambda t: print(f'[live] {t}', flush=True)):
        self.emu, self.tell, self.what, self.child, self.said = emu, tell, '', None, None; self.cv = threading.Condition(); self.queue = {}; self.shown = 0; self.times = []; self.thread = None; self.dead = False; self.n = 0; self.now = (0, 0, 0, 0, 0, b''); self.lock = threading.Lock()
        self.s = socket.socket(); self.s.bind(('127.0.0.1', 0)); self.s.listen(2); emu.live = self.s.getsockname()[1]; threading.Thread(target=self._serve, daemon=True).start()
    # -- for the sources
    def check(self):
        if self.dead or threading.current_thread() is not self.thread: raise Stop
    def wait(self, s): time.sleep(s); self.check()
    def say(self, t):
        if t != self.said: self.said = t; self.tell(t)
    def has_signal(self, yes):
        """the receiver says whether it has a signal; analog pictures go on as snow without one"""
        if self.view: self.view.has_signal(yes)
    def show(self, w, h, b, size, origin=None):
        if self.view: self.view.show(w, h, b, size)
        with self.cv:
            if self.streaming:
                self.last_picture = time.monotonic()
                if 'picture' in self.queue:
                    self.replaced += 1
            if self.mark is not None:
                b = self.mark(w, h, b, size) if origin is None else self.mark(w,h,b,size,origin)
            self.queue['picture'] = (1, w, h, *size, b)
            self.cv.notify_all()

    def none(self):
        if self.view: self.view.none()
        with self.cv:
            self.queue.pop('picture', None)
            self.last_picture = None
            self.times = []
            if self.shown:
                self.shown = 0
                self.put('off', (2, 0, 0, 0, 0, b''))

    def _picture_timeout(self):
        # A blocked decoder cannot clear its own image. The disk reader
        # continues requesting headers, even when no samples arrive.
        if self.last_picture is None:
            return .5
        left = self.STALE_SECONDS - (time.monotonic() - self.last_picture)
        if left <= 0:
            self.none()
            return 0
        return min(left, .5)

    def text(self, t):
        if self.view: self.view.text(t)
        self.put('text', (3, 0, 0, 0, 0, t.encode('ascii', 'replace')[:190]))
    def put(self, k, m):
        with self.cv: self.queue[k] = m; self.cv.notify_all()
    def raw(self, b):
        """a piece of a recording for a mod's decoder: waits until it was taken"""
        with self.cv:
            self.queue['raw'] = (4, 0, 0, 0, 0, b); self.cv.notify_all()
            while 'raw' in self.queue: self.cv.wait(.5); self.check()
    # -- to the goggles
    def _serve(self):
        while not self.dead:
            try: c, _ = self.s.accept(); c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            except OSError: return
            threading.Thread(target=self._talk, args=(c,), daemon=True).start()
    def _next(self):
        """the next message, or after half a second that there is none"""
        self.asked = time.monotonic()
        with self.cv:
            if self.now[0] == 4 and self.queue.get('raw') is self.now: del self.queue['raw']; self.cv.notify_all()       # taken
            timeout = self._picture_timeout()
            if not self.queue and timeout:
                self.cv.wait(timeout)
                self._picture_timeout()
            k = next((k for k in ('off', 'text', 'raw', 'picture') if k in self.queue), None); m = self.now = (0, 0, 0, 0, 0, b'') if not k else self.queue[k] if k == 'raw' else self.queue.pop(k)
            if k == 'picture':
                self.shown += 1
                self.times = (self.times + [time.monotonic()])[-60:]
        self.n = self.n % 0xffffffff + 1

        return (struct.pack('<8I', 0x564c3347, *m[:5], len(m[5]), self.n) + (m[5] if m[0] == 3 else b'')).ljust(4096, b'\0')
    def _talk(self, c):
        def get(n):
            b = b''
            while len(b) < n:
                d = c.recv(n - len(b))
                if not d: raise OSError('closed')
                b += d
            return b
        try:
            c.sendall(b'NBDMAGICIHAVEOPT' + struct.pack('>H', 3)); get(4)
            while True:
                _, o, n = struct.unpack('>8sII', get(16)); get(n); rep = lambda t, b=b'': c.sendall(struct.pack('>QIII', 0x3e889045565a9, o, t, len(b)) + b)
                if o in (6, 7): rep(3, struct.pack('>HQH', 0, self.SIZE, 1 | 2)); rep(1)                      # read only
                elif o == 2: rep(1); return
                else: rep(0x80000001); continue
                if o == 7: break
            while True:
                _, _, ty, h, at, n = struct.unpack('>IHHQQI', get(28))
                if ty == 2: return
                if ty == 1: get(n)
                if ty != 0: c.sendall(struct.pack('>IIQ', 0x67446698, 22 if ty != 3 else 0, h)); continue
                if at == 0 and n == 4096: d = self._next()
                elif at >= 1 << 20: d = memoryview(self.now[5])[at - (1 << 20):at - (1 << 20) + n]
                else: d = b''
                c.sendall(struct.pack('>IIQ', 0x67446698, 0, h)); c.sendall(d); len(d) < n and c.sendall(bytes(n - len(d)))
        except (OSError, struct.error): pass
        finally: c.close()
    def rate(self):
        cutoff = time.monotonic() - 5
        t = [x for x in self.times if x > cutoff]
        return (len(t) - 1) / (t[-1] - t[0]) if len(t) > 2 and t[-1] > t[0] else 0

    def status(self):
        with self.cv:
            result = f'live = {self.what or "off"}'
            if self.streaming:
                if self.last_picture is None:
                    return result + ', waiting for picture'
                age = time.monotonic() - self.last_picture
                if age >= self.STALE_SECONDS:
                    return result + ', stalled'
                result += f', last decoded {age * 1000:.0f} ms ago, {self.replaced} replaced before read'
            if self.what and not self.what.startswith(('signal', 'hdzero')):
                result += f', {self.rate():.0f} pictures a second'
            return result

    # -- for the user
    def start(self, line):
        """open58 | window NAME | ... | off"""
        name, _, rest = line.strip().partition(' '); name = name.lower(); rest = rest.strip(); self.stop()
        if name in ('', 'off', 'no'): self.what = ''; return
        if name not in SOURCES: self.tell(f'"{name}" is not a source. There is: flight udp PORT, flight replay FILE, open58, window NAME, screen, camera NAME, file PATH, file-rate PATH, receiver PORT, iq MODE PORT, signal, hdzero, avatar, ascent, avatar-pc, ascent-pc, openipc, moonlight, radio FILE, off'); return
        if name in ('window', 'file', 'file-rate') and not rest: self.tell(f'live {name} needs a name after it.'); return
        self.what = line.strip(); self.said = None
        self.streaming = name in ("iq", "receiver") or (name == "flight" and rest.startswith(("fpv ", "fpv-raw ")))
        self.replaced = 0
        def run():
            while True:
                try: self.check(); SOURCES[name](self, rest)
                except Stop: return
                except Trouble as x: self.none(); self.say(str(x))
                except Exception as x: self.none(); self.say(f'{name}: {type(x).__name__}: {x}')
                try: self.none(); [self.wait(.5) for _ in range(6)]
                except Stop: return
        self.thread = threading.Thread(target=run, daemon=True); self.thread.start()
    def stop(self):
        t, self.thread = self.thread, None; c = self.child; c and c.kill()
        with self.cv: self.cv.notify_all()
        if t and t is not threading.current_thread(): t.join(6)
        self.none()
        self.streaming = False
        self.what = ""
    def close(self): self.stop(); self.dead = True; self.s.close()
