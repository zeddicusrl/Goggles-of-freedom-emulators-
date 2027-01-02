"""The pretend USB cable: the emulator's goggles as a USB device, by USB/IP (the protocol of the Linux kernel, Documentation/usb/usbip_protocol.rst). SPDX-License-Identifier: MIT
The emulator is the side that HAS the device (a USB/IP server, for this computer only). Whoever wants to see it "plugs it in" with a USB/IP client: on Linux the kernel's
own one (modules usbip-core and vhci-hcd), on Windows https://github.com/vadimgrn/usbip-win2. Nothing here touches a real USB port.
  python3 usbcable.py plug [HOST[:PORT]]      plugs it in and keeps it plugged when the goggles change their USB mode (Linux: as root; Windows: needs usbip-win2)
In here: no DJI software. The answers on DJI's own interface are ours, made from what Tinkerglass's public source expects to read (host/core/src/duml.ts and usb.ts)."""
import os, queue, shutil, socket, struct, subprocess, sys, threading, time
BUS, VID, PID, PID_G2_ADB = '1-1', 0x2ca3, 0x0020, 0x0021      # Goggles 2/Integra root ADB (uvc,bulk,adb)
CRC8 = [0] * 256; CRC16 = [0] * 256
for _i in range(256):
    _a = _b = _i
    for _ in range(8): _a = _a >> 1 ^ 0x8c if _a & 1 else _a >> 1; _b = _b >> 1 ^ 0x8408 if _b & 1 else _b >> 1
    CRC8[_i], CRC16[_i] = _a, _b
def duml(body):
    n = len(body) + 6; h = bytes([0x55, n & 255, n >> 8 & 3 | 4]); c = 0x77
    for b in h: c = CRC8[c ^ b]
    f = h + bytes([c]) + body; c = 0x3692
    for b in f: c = CRC16[(c ^ b) & 255] ^ c >> 8
    return f + struct.pack('<H', c)

# ---- what the computer is told about the device ----
def iface(n, sub, proto, name, out=0, in_=0, cls=255):
    return dict(n=n, cls=cls, sub=sub, proto=proto, name=name, out=out, in_=in_)
DUML = iface(4, 0x43, 1, 'BULK Interface', 4, 5)
def empty(a, b): return [iface(n, 0x43, 1, 'BULK Interface') for n in range(a, b)]      # only hold the numbers: programs want them without gaps. The goggles' network, SD card and serial port are not pretended
ADB_GUID, LINK_GUID, DUML_GUID = '{F72FE0D4-CBCB-407D-8814-9ED673D0DD6B}', '{FB3E79DB-1002-4C4B-8308-ED6AE1D27E4A}', '{5C2A9A5E-3D0B-4C0C-9B0E-6B1F3C1E7A44}'
# bcdDevice: numbers that no real goggles use, so that what Windows remembers about the pretend ones never counts for real ones
MODES = {'stock': (0x0e01, empty(0, 4) + [DUML] + empty(5, 8)), 'adb': (0x0e02, empty(0, 2) + [iface(2, 0x42, 1, 'ADB Interface', 1, 2)]),
         'tinkerglass': (0x0e03, empty(0, 4) + [DUML] + empty(5, 8) + [iface(8, 0x42, 1, 'ADB Interface', 5, 6), iface(9, 0x54, 1, 'tinkerglass link', 6, 7), iface(10, 0x54, 1, 'tinkerglass link', 7, 8)])}
def mode_of(state):
    return 'tinkerglass' if state.startswith('tinkerglass') else 'adb' if 'adb' in state.split(',') else 'stock' if 'bulk' in state.split(',') else None

class Device:
    """descriptors and the requests on endpoint 0"""
    def __init__(self, mode, product, serial='EMULATOR', pid=PID):
        self.mode = mode; self.pid = pid; self.bcd, self.ifs = MODES[mode]; self.names = ['', 'emulator', product, serial] + [i['name'] for i in self.ifs]; self.config = 0
        self.ins = {i['in_']: i for i in self.ifs if i['in_']}; self.outs = {i['out']: i for i in self.ifs if i['out']}
    def device(self): return struct.pack('<BBHBBBBHHHBBBB', 18, 1, 0x200, 0, 0, 0, 64, VID, self.pid, self.bcd, 1, 2, 3, 1)
    def configuration(self, speed=2):
        b = b''
        for k, i in enumerate(self.ifs):
            b += bytes([9, 4, i['n'], 0, 2 if i['out'] else 0, i['cls'], i['sub'], i['proto'], 4 + k])
            for a in (i['out'], i['in_'] | 128) if i['out'] else (): b += struct.pack('<BBBBHB', 7, 5, a, 2, 512, 0)
        return struct.pack('<BBHBBBBB', 9, speed, 9 + len(b), len(self.ifs), 1, 0, 0x80, 50) + b
    def text(self, n):
        if n == 0: return b'\4\3\x09\x04'
        if n == 0xee: b = 'MSFT100'.encode('utf-16-le') + b'\xcd\0'         # Windows: this device has hints for you (so it takes its own WinUSB driver, without a setup step)
        elif n < len(self.names): b = self.names[n].encode('utf-16-le')
        else: return None
        return bytes([len(b) + 2, 3]) + b
    def control(self, rt, rq, v, i, n):
        """-> the answer, or None: not known (a stall)"""
        if rt == 0x80 and rq == 6:
            t = v >> 8; r = self.device() if t == 1 else self.configuration() if t == 2 and not v & 255 else self.text(v & 255) if t == 3 else struct.pack('<BBHBBBBBB', 10, 6, 0x200, 0, 0, 0, 64, 1, 0) if t == 6 else self.configuration(7) if t == 7 else None
            return r and r[:n]
        if rt == 0 and rq == 9: self.config = v & 255; return b''
        if rt == 0x80 and rq == 8: return bytes([self.config])
        if rt == 1 and rq == 11: return b''
        if rt == 0x81 and rq == 10: return b'\0'
        if rt in (0x80, 0x81, 0x82) and rq == 0: return b'\0\0'[:n]
        if rt in (0, 1, 2) and rq in (1, 3): return b''
        if rq == 0xcd and rt in (0xc0, 0xc1):           # Microsoft's OS descriptors 1.0
            if i == 4: b = b''.join(struct.pack('<BB8s8s6x', f['n'], 1, b'WINUSB', b'') for f in self.ifs); return (struct.pack('<IHHB7x', 16 + len(b), 0x100, 4, len(self.ifs)) + b)[:n]
            if i == 5:
                f = next((f for f in self.ifs if f['n'] == v & 255), self.ifs[0]); g = {0x42: ADB_GUID, 0x54: LINK_GUID}.get(f['sub'], DUML_GUID)
                k = ('DeviceInterfaceGUID\0').encode('utf-16-le'); d = (g + '\0').encode('utf-16-le'); p = struct.pack('<IIH', 14 + len(k) + len(d), 1, len(k)) + k + struct.pack('<I', len(d)) + d
                return (struct.pack('<IHHH', 10 + len(p), 0x100, 5, 1) + p)[:n]
        return None

# ---- the cable ----
def exact(s, n):
    b = bytearray()
    while len(b) < n:
        d = s.recv(min(n - len(b), 1 << 16))
        if not d: raise ConnectionError('closed')
        b += d
    return bytes(b)

class Cable:
    """joins one USB/IP client with the goggles. connect(name) gives a new connection to one of the emulator's ports ('cable' and 'usbadb')"""
    def __init__(self, connect, product='Goggles 3', device_id='zv902', firmware='01.00.1600', adb_command=100, port=3240, say=print, serial='EMULATOR-G3', adb_pid=PID):
        self.connect, self.product, self.xml, self.cmd, self.say, self.adb_pid = connect, product, f'<?xml version="1.0"?><dji><device id="{device_id}" formal="{firmware}"/></dji>'.encode(), adb_command, say, adb_pid
        self.mode, self.serial = None, serial; self.lock = threading.RLock(); self.client = None; self.guest = None; self.on = True; self.srv = None
        for p in (port, *range(port + 1, port + 10)):
            s = socket.socket()
            if os.name != 'nt': s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            try: s.bind(('127.0.0.1', p)); s.listen(4); self.srv, self.port = s, p; break
            except OSError: s.close()
        if not self.srv: raise OSError(f'no free port between {port} and {port + 9}')
        threading.Thread(target=self._serve, daemon=True).start(); threading.Thread(target=self._guest, daemon=True).start()
    def close(self):
        self.on = False
        for s in (self.srv, self.guest, self.client and self.client.s):
            if s: kill(s)
    def _guest(self):
        """messages from g3usb, across restarts of the goggles"""
        while self.on:
            try:
                g = self.connect('cable'); g.settimeout(None); self.guest = g
                while True:
                    h = exact(g, 4); d = exact(g, h[2] | h[3] << 8); k = chr(h[0])
                    if k == 'M': self._mode(mode_of(d.decode(errors='replace')))
                    elif self.client: self.client.from_link(k, h[1], d)
            except OSError: pass
            self._mode(None); time.sleep(.3)
    def tell(self, kind, ch=0, data=b''):
        try: self.guest.sendall(struct.pack('<cBH', kind.encode(), ch, len(data)) + data)
        except (OSError, AttributeError): pass
    def _mode(self, m):
        with self.lock:
            if m == 'stock' and not self.cmd: self.tell('E'); return     # no known or wanted way to turn adb on over the cable: they come with it on
            if m == self.mode: return
            self.mode, c, self.client = m, self.client, None
        if c: c.end()                                   # as on the real cable: the device goes away and comes back as another one
        if m: self.say({'stock': 'USB: the goggles are there as new ones are, with adb off.', 'adb': 'USB: the goggles are there with adb on.', 'tinkerglass': 'USB: the goggles are there in Tinkerglass\'s own USB mode.'}[m])
    def _serve(self):
        while self.on:
            try: s, _ = self.srv.accept()
            except OSError: return
            threading.Thread(target=self._hello, args=(s,), daemon=True).start()
    def _record(self, d):
        return struct.pack('>256s32sIIIHHHBBBBBB', b'/sys/devices/pretend/usb1/1-1', BUS.encode(), 1, 2, 3, VID, d.pid, d.bcd, 0, 0, 0, 1, 1, len(d.ifs))
    def _hello(self, s):
        try:
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1); s.settimeout(10); v, op, _ = struct.unpack('>HHI', exact(s, 8)); m = self.mode; d = Device(m, self.product, self.serial, self.adb_pid if m == 'adb' else PID) if m else None
            if op == 0x8005:
                if self.client: d = None                     # taken, so nothing to offer
                s.sendall(struct.pack('>HHII', 0x111, 5, 0, 1 if d else 0) + (self._record(d) + b''.join(bytes([i['cls'], i['sub'], i['proto'], 0]) for i in d.ifs) if d else b'')); s.close(); return
            if op != 0x8003: s.close(); return
            want = exact(s, 32).split(b'\0')[0].decode(errors='replace')
            with self.lock:
                ok = d and want == BUS and self.mode == m and not self.client
                if ok: self.client = c = Client(self, s, d)
            if not ok: s.sendall(struct.pack('>HHI', 0x111, 3, 1)); s.close(); return
            s.sendall(struct.pack('>HHI', 0x111, 3, 0) + self._record(d)); s.settimeout(None); c.run()
        except (OSError, struct.error): kill(s)

def kill(s):
    try: s.shutdown(socket.SHUT_RDWR)
    except OSError: pass
    s.close()

class Client:
    """one computer that has the device plugged in"""
    def __init__(self, cable, s, d):
        self.c, self.s, self.d, self.out = cable, s, d, threading.Lock(); self.lock = threading.RLock(); self.open = True
        self.want = {e: [] for e in d.ins}; self.have = {e: [] for e in d.ins}      # IN endpoints: transfers that wait, messages that wait
        self.q = {e: queue.Queue() for e in d.outs}; self.now = {}; self.gone = set(); self.tag = 0; self.asked = set(); self.acks = {0: threading.Event(), 1: threading.Event()}; self.acks[0].tag = self.acks[1].tag = 0; self.adb = None; self.buf = b''
        for e in self.q: threading.Thread(target=self._outs, args=(e,), daemon=True).start()
    def end(self):
        with self.lock:
            if not self.open: return
            self.open = False
        kill(self.s); self.adb and kill(self.adb); self.c.tell('X')
        for q in self.q.values(): q.put(None)
        for a in self.acks.values(): a.set()
        with self.c.lock:
            if self.c.client is self: self.c.client = None
    def run(self):
        try:
            if any(i['sub'] == 0x42 for i in self.d.ifs): threading.Thread(target=self._adb_in, daemon=True).start()
            while True:
                h = exact(self.s, 48); cmd, seq, _, dr, ep = struct.unpack('>5I', h[:20])
                if cmd == 2:
                    u = struct.unpack('>I', h[20:24])[0]; found = self._unlink(u); self._send(struct.pack('>5Ii24x', 4, seq, 0, 0, 0, -104 if found else 0)); continue
                n = struct.unpack('>I', h[24:28])[0]; data = exact(self.s, n) if not dr and n else b''
                if ep == 0:
                    rt, rq, v, i, l = struct.unpack('<BBHHH', h[40:48]); r = self.d.control(rt, rq, v, i, l)
                    self._done(seq, -32 if r is None else 0, r if dr and r else b'', None if dr or r is None else n)
                elif dr and ep in self.want:
                    with self.lock: self.want[ep].append((seq, n)); self._pump(ep)
                elif not dr and ep in self.q: self.q[ep].put((seq, data))
                else: self._done(seq, -32)
        except (OSError, struct.error): pass
        finally: self.end()
    def _send(self, b):
        with self.out: self.s.sendall(b)
    def _done(self, seq, status, data=b'', n=None):
        try: self._send(struct.pack('>5IiIIII8x', 3, seq, 0, 0, 0, status, len(data) if n is None else n, 0, 0xffffffff, 0) + data)
        except OSError: pass
    def _unlink(self, seq):
        with self.lock:
            for l in self.want.values():
                for x in l:
                    if x[0] == seq: l.remove(x); return True
            for q in self.q.values():
                with q.mutex:
                    for x in q.queue:
                        if x and x[0] == seq: q.queue.remove(x); return True
            for e, x in self.now.items():
                if x == seq:                                    # on its way, and nobody in the goggles reads: let it go
                    self.gone.add(seq); i = self.d.outs[e]; i['sub'] == 0x54 and (self.c.tell('K', i['n'] - 9), self.acks[i['n'] - 9].set()); return True
        return False
    def _pump(self, ep):
        """fills waiting transfers: each ends where a message of the goggles ends"""
        w, h = self.want[ep], self.have[ep]
        while w and h:
            seq, n = w.pop(0); b = h[0][:n]; h[0] = h[0][n:]
            if not h[0]: h.pop(0)
            self._done(seq, 0, b)
        i = self.d.ins[ep]
        if i['sub'] == 0x54 and w and ep not in self.asked: self.asked.add(ep); self.c.tell('R', i['n'] - 9, struct.pack('<H', min(w[0][1], 16384)))
    def put(self, ep, b):
        with self.lock: self.have[ep].append(b); self._pump(ep)
    def _outs(self, ep):
        """one endpoint towards the goggles, in order; a transfer is done when the goggles took it"""
        i = self.d.outs[ep]
        while self.open:
            x = self.q[ep].get()
            if not x: return
            seq, b = x; st = 0
            with self.lock: self.now[ep] = seq
            try:
                if i['sub'] == 0x42:
                    while self.open and not self.adb: time.sleep(.02)
                    if b: self.adb.sendall(b)
                elif i['sub'] == 0x54:
                    a = self.acks[i['n'] - 9]
                    for k in range(0, len(b), 16384):
                        with self.lock:
                            if seq in self.gone or not self.open: break
                            a.clear(); a.tag = self.tag = self.tag % 15 + 1; self.c.tell('D', i['n'] - 9 | self.tag << 4, b[k:k + 16384])
                        a.wait()
                else: self._duml(b, i['in_'])
            except (OSError, AttributeError): st = -108
            with self.lock: del self.now[ep]; cut = seq in self.gone; self.gone.discard(seq)
            if self.open and not cut: self._done(seq, st, n=len(b))
    def from_link(self, kind, ch, d):
        if kind == 'A' and self.acks[ch & 1].tag == ch >> 4: self.acks[ch & 1].set()
        for e, i in self.d.ins.items():
            if kind == 'D' and i['sub'] == 0x54 and i['n'] - 9 == ch:
                with self.lock: self.asked.discard(e); self.put(e, d)
    def _adb_in(self):
        """adb's language from the goggles, cut where a message's head and its data end, as its USB transfers are"""
        ep = next(e for e, i in self.d.ins.items() if i['sub'] == 0x42)
        try:
            self.adb = a = self.c.connect('usbadb'); a.settimeout(None)
            while self.open:
                h = exact(a, 24); n = struct.unpack('<I', h[12:16])[0]; self.put(ep, h)
                if n: self.put(ep, exact(a, n))
        except OSError: self.open and self.end()
    def _duml(self, b, ep):
        """DJI's own interface: the two things an installer asks it. Who are you, and turn adb on"""
        self.buf = (self.buf + b)[-4096:]
        while len(self.buf) > 12:
            if self.buf[0] != 0x55: self.buf = self.buf[1:]; continue
            n = self.buf[1] | (self.buf[2] & 3) << 8
            if n < 13: self.buf = self.buf[1:]; continue
            if len(self.buf) < n: return
            f, self.buf = self.buf[:n], self.buf[n:]
            if duml(f[4:-2]) != f: continue
            src, dst, sq, _, set_, cmd = struct.unpack('<BBHBBB', f[4:11])
            if (set_, cmd) == (0, 0x4f): self.put(ep, duml(struct.pack('<BBHBBB', dst, src, sq, 0xc0, 0, 0x4f) + self.c.xml))
            elif (dst, set_, cmd) == (0x1b, 7, self.c.cmd) and self.c.cmd and f[11:-2] == b'\1': self.c.tell('E')

# ---- plugging it in ----
def usbip_exe():
    for p in (shutil.which('usbip'), os.path.join(os.environ.get('ProgramFiles', r'C:\Program Files'), 'USBip', 'usbip.exe')):
        if p and os.path.isfile(p): return p
def attach_linux(host, port):
    """hands the connection to the kernel's vhci-hcd; -> the number of the pretend USB socket"""
    v = '/sys/devices/platform/vhci_hcd.0'
    if not os.path.isdir(v): raise SystemExit('The kernel module for pretend USB sockets is not loaded: sudo modprobe vhci-hcd')
    s = socket.create_connection((host, port), 5); s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    try:
        s.sendall(struct.pack('>HHI32s', 0x111, 0x8003, 0, BUS.encode()))
        if struct.unpack('>HHI', exact(s, 8))[2]: return None
        r = exact(s, 312); s.settimeout(None)
        free = next(l.split()[1] for l in open(v + '/status') if l.startswith('hs') and l.split()[2] == '004')
        with open(v + '/attach', 'w') as f: f.write(f'{int(free)} {s.fileno()} {1 << 16 | 2} 3')
        return int(free)
    finally: s.close()
def plugged_linux(n): return any(l.startswith('hs') and int(l.split()[1]) == n and l.split()[2] != '004' for l in open('/sys/devices/platform/vhci_hcd.0/status'))
def plug(where='127.0.0.1:3240', say=lambda t: print(t, flush=True)):
    host, _, port = where.partition(':'); port = int(port or 3240); n = None; say('Keeping the pretend goggles plugged in. Ctrl+C takes them out.')
    exe = usbip_exe() if os.name == 'nt' else None
    if os.name == 'nt' and not exe: raise SystemExit('Windows needs the free program USBip for this (usbip-win2): https://github.com/vadimgrn/usbip-win2/releases')
    if sys.platform == 'darwin': raise SystemExit('A Mac has no USB/IP client that we know of, so this does not work there.')
    while True:
        try:
            if exe:
                with socket.create_connection((host, port), 2) as s: s.sendall(struct.pack('>HHI', 0x111, 0x8005, 0)); there = struct.unpack('>HHII', exact(s, 12))[3]
                if there and subprocess.run([exe, '--tcp-port', str(port), 'attach', '--once', '-r', host, '-b', BUS], capture_output=True).returncode == 0: say('plugged in')
            elif n is None or not plugged_linux(n):
                n = attach_linux(host, port)
                if n is not None: say('plugged in')
        except OSError as x:
            if isinstance(x, PermissionError): raise SystemExit('This needs root: sudo python3 usbcable.py plug')
        time.sleep(.1)
if __name__ == '__main__':
    if sys.argv[1:2] != ['plug']: raise SystemExit(__doc__)
    try: plug(*sys.argv[2:3])
    except KeyboardInterrupt: pass
