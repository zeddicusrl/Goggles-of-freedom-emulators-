"""The other half of the pretend video chip (src/vdec.c): H.264 or H.265 comes out of the goggles through a port, this computer's ffmpeg decodes it, the pictures go back. SPDX: MIT"""
import collections, mmap, os, shutil, struct, subprocess, threading, time
HEAD = struct.Struct('<4sIIIQII'); MAGIC = b'G3VC'
def ffmpeg():
    h = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ffmpeg.exe'); return shutil.which('ffmpeg') or (h if os.path.isfile(h) else None)
class Chip:
    """reads one connection until it closes. Three threads beside it while a video runs: one feeds ffmpeg, one takes its pictures, one sends them.
    So the goggles can always hand over new video, as with the real chip, even while they are slow to fetch pictures. Then the older waiting picture is left out (self.skipped)"""
    PLACES, PLACE = 4, 4 << 20
    def __init__(self, sock, disk=None):
        """disk: the file that the goggles see as the disk PICTURES; with it a picture costs them one read instead of hundreds"""
        self.m = None
        if disk:
            with open(disk, 'r+b') as f: self.m = memoryview(mmap.mmap(f.fileno(), self.PLACES * self.PLACE))
        self.s = sock; self.p = None; self.lock = threading.Lock(); self.pictures = self.skipped = self.most = 0; threading.Thread(target=self.run, daemon=True).start()
    def get(self, n):
        b = bytearray(n); v = memoryview(b); at = 0
        while at < n:
            k = self.s.recv_into(v[at:], min(1 << 20, n - at))
            if not k: raise OSError('closed')
            at += k
        return b
    def put(self, kind, w=0, h=0, pts=0, b=b''):
        with self.lock: self.s.sendall(HEAD.pack(MAGIC, kind, w, h, pts, len(b), 0) + b)
    def end(self):
        p, self.p = self.p, None
        if p:
            with p.cv: p.over = True; p.cv.notify_all()
            p.kill(); p.wait(); [t.join(5) for t in p.ts]
    def begin(self, w, h, codec, disk=False):
        self.end()
        if not (0 < w <= 4096 and 0 < h <= 2160 and w % 2 == h % 2 == 0): self.put(5, b=b'a picture size that this video chip does not know'); return
        ff = ffmpeg()
        if not ff: t = 'The mod wants to show video. That needs ffmpeg on this computer.'; print('\n[video] ' + t, flush=True); self.put(5, b=t.encode()); return
        f = 'hevc' if codec == 1 else 'h264'; aud = b'\0\0\0\1\x46\1\x50' if codec == 1 else b'\0\0\0\1\x09\xf0'      # "a new picture begins": so that the one before is not held back
        p = subprocess.Popen([ff, '-hide_banner', '-loglevel', 'error', '-probesize', '32', '-analyzeduration', '0', '-flags', 'low_delay', '-threads', '1', '-f', f, '-i', '-', '-an', '-fps_mode', 'passthrough', '-vf', f'scale={w}:{h},format=nv12', '-threads', '1', '-f', 'rawvideo', '-'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, bufsize=0)
        # the second -threads 1 matters: without it ffmpeg keeps each finished picture until the next one comes
        n = w * h * 3 // 2; p.cv = threading.Condition(); p.over = p.there = False; p.todo = collections.deque(); p.held = 0; p.pts = collections.deque(); p.done = collections.deque(); p.disk = bool(disk and self.m and n <= self.PLACE); p.free = list(range(4)) if p.disk else [bytearray(HEAD.size + n) for _ in range(4)]      # done: at most 2 pictures wait, one is being sent, one is being filled
        def feed():
            while True:
                with p.cv:
                    while not p.todo and not p.over: p.cv.wait()
                    if p.over: return
                    b, pts = p.todo.popleft(); p.held -= len(b); p.pts.append((pts, time.time())); p.cv.notify_all()
                try: [self.all(p, x) for x in (b, aud)]
                except (OSError, ValueError):
                    if p.over: return
                    try: self.put(5, b=b'ffmpeg ended')
                    except OSError: pass
                    return
        def pictures():
            b = p.free.pop()
            while True:
                v = self.m[b * self.PLACE:b * self.PLACE + n] if p.disk else memoryview(b)[HEAD.size:]; at = 0
                while at < n:
                    k = p.stdout.readinto(v[at:])
                    if not k: return
                    at += k
                with p.cv:
                    while len(p.pts) > 1 and time.time() - p.pts[0][1] > 1: p.pts.popleft()      # pieces that gave no picture
                    pts = p.pts.popleft()[0] if p.pts else 0; self.pictures += 1; head = HEAD.pack(MAGIC, 6 if p.disk else 4, w, h, pts, n, b if p.disk else 0)
                    if not p.disk: b[:HEAD.size] = head
                    if len(p.done) > 1: p.free.append(p.done.popleft()[0]); self.skipped += 1
                    p.done.append((b, head)); b = p.free.pop(); p.cv.notify_all()
        def send():
            while True:
                with p.cv:
                    while (not p.done or p.there) and not p.over: p.cv.wait()
                    if p.over: return
                    b, head = p.done.popleft(); p.there = p.disk
                try:
                    with self.lock: self.s.sendall(head if p.disk else b)
                except OSError: return
                if not p.disk:
                    with p.cv: p.free.append(b)
        p.ts = [threading.Thread(target=f, daemon=True) for f in (feed, pictures, send)]; self.p = p; [t.start() for t in p.ts]
        print(f'\n[video] A mod shows {"H.265" if codec == 1 else "H.264"} video, {w} x {h}. This computer decodes it in the place of the goggles\' video chip.', flush=True)
    @staticmethod
    def all(p, b):
        v = memoryview(b)
        while v: v = v[p.stdin.write(v):]
    def run(self):
        try:
            while True:
                m, kind, w, h, pts, n, codec = HEAD.unpack(self.get(HEAD.size))
                if m != MAGIC or n > 1 << 24: return
                b = self.get(n); p = self.p
                if kind == 1: self.begin(w, h, codec, pts == 1)
                elif kind == 7:
                    if p and p.disk and codec < 4:
                        with p.cv: p.free.append(codec); p.there = False; p.cv.notify_all()
                elif kind == 2 and p:
                    with p.cv:
                        while p.held > 1 << 25 and not p.over and p.poll() is None: p.cv.wait(.5)      # 32 MB behind: only then the goggles have to wait
                        p.todo.append((b, pts)); p.held += n; self.most = max(self.most, len(p.todo)); p.cv.notify_all()
                elif kind == 3: self.end(); self.put(3)
        except OSError: pass
        finally:
            self.end()
            if self.m:                                          # let go of the file: Windows deletes none that is in use
                m, self.m = self.m, None
                try: o = m.obj; m.release(); o.close()
                except BufferError: pass
