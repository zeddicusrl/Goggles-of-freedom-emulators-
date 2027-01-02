"""A real game controller on this computer moves the pretend ones in the goggles (Goggles 3). It reaches the computer as any controller does, by cable or Bluetooth;
only its sticks and buttons go into the goggles, never its radio signal. Used by g3emu.py. SPDX: MIT"""
import array, ctypes, glob, os, struct, sys, threading, time
A, B, X, Y, LB, RB, VIEW, MENU, LS, RS, GUIDE, SHARE = (1 << i for i in range(12))
HAT = {(0, -1): 1, (1, -1): 2, (1, 0): 3, (1, 1): 4, (0, 1): 5, (-1, 1): 6, (-1, 0): 7, (-1, -1): 8}      # right, down
def clamp(v): return max(0, min(65535, int(v)))

class XInput:
    """Xbox controllers on Windows"""
    class State(ctypes.Structure): _fields_ = [('n', ctypes.c_uint32), ('b', ctypes.c_uint16), ('lt', ctypes.c_uint8), ('rt', ctypes.c_uint8), ('lx', ctypes.c_int16), ('ly', ctypes.c_int16), ('rx', ctypes.c_int16), ('ry', ctypes.c_int16)]
    BITS = {0x1000: A, 0x2000: B, 0x4000: X, 0x8000: Y, 0x100: LB, 0x200: RB, 0x20: VIEW, 0x10: MENU, 0x40: LS, 0x80: RS}
    def __init__(self, dll, i): self.dll, self.i, self.name = dll, i, f'Xbox controller {i + 1}'
    def read(self):
        s = self.State()
        if self.dll.XInputGetState(self.i, ctypes.byref(s)): raise OSError('gone')
        return self.decode(s)
    @classmethod
    def decode(cls, s):
        b = sum(v for k, v in cls.BITS.items() if s.b & k); h = HAT.get(((s.b >> 3 & 1) - (s.b >> 2 & 1), (s.b >> 1 & 1) - (s.b & 1)), 0)
        return [s.lx + 32768, 32767 - s.ly, s.rx + 32768, 32767 - s.ry, s.lt * 257, s.rt * 257], b, h
    @classmethod
    def find(cls):
        for n in ('xinput1_4', 'xinput1_3', 'xinput9_1_0'):
            try: dll = ctypes.WinDLL(n); break
            except OSError: pass
        else: return None
        return next((cls(dll, i) for i in range(4) if not dll.XInputGetState(i, ctypes.byref(cls.State()))), None)

class WinJoy:
    """any other controller that Windows knows as a game controller. Which axis is which differs; this is the usual order"""
    class Info(ctypes.Structure): _fields_ = [(n, ctypes.c_uint32) for n in 'size flags x y z r u v buttons n pov a b'.split()]
    def __init__(self, dll, i): self.dll, self.i, self.name, self.seen = dll, i, f'game controller {i + 1}', set()
    def read(self):
        j = self.Info(size=ctypes.sizeof(self.Info), flags=0xff)
        if self.dll.joyGetPosEx(self.i, ctypes.byref(j)): raise OSError('gone')
        return self.decode(j)
    @staticmethod
    def decode(j): return [j.x, j.y, j.z, j.r, 0, 0], j.buttons & 0xfff, 0 if j.pov > 36000 else j.pov // 4500 % 8 + 1
    @classmethod
    def find(cls):
        dll = ctypes.WinDLL('winmm')
        for i in range(4):
            c = cls(dll, i)
            try: c.read(); return c
            except OSError: pass

class Js:
    """Linux: /dev/input/js0 and so on. The kernel says what each axis and button is"""
    AX = {0: 0, 1: 1, 3: 2, 4: 3, 2: 4, 5: 5, 16: 6, 17: 7}; BT = {0x130: A, 0x131: B, 0x133: X, 0x134: Y, 0x136: LB, 0x137: RB, 0x13a: VIEW, 0x13b: MENU, 0x13c: GUIDE, 0x13d: LS, 0x13e: RS, 0xa7: SHARE, 0xf8: SHARE}
    def __init__(self, path):
        self.f = os.open(path, os.O_RDONLY | os.O_NONBLOCK); self.name = path; ax = list(range(6)) + [16, 17]; bt = [0x130, 0x131, 0x133, 0x134, 0x136, 0x137, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e]
        try:
            import fcntl; b = bytearray(128); fcntl.ioctl(self.f, 0x80806a13, b); self.name = b.split(b'\0')[0].decode(errors='replace') or path
            n = bytearray(1); fcntl.ioctl(self.f, 0x80016a11, n); b = bytearray(64); fcntl.ioctl(self.f, 0x80406a32, b); ax = list(b[:n[0]])
            fcntl.ioctl(self.f, 0x80016a12, n); b = array.array('H', [0] * 512); fcntl.ioctl(self.f, 0x84006a34, b); bt = list(b[:n[0]])
        except OSError: pass
        m = dict(self.AX)
        if 9 in ax and 10 in ax: m.update({2: 2, 5: 3, 10: 4, 9: 5})      # by Bluetooth: right stick on Z/Rz, triggers on brake/gas
        elif 2 in ax and 5 in ax and 3 not in ax: m.update({2: 2, 5: 3})
        self.ax, self.bt = [m.get(a) for a in ax], [self.BT.get(b, 0) for b in bt]; self.v = [0] * 4 + [-32767] * 2 + [0] * 2; self.b = 0
    def read(self):
        while True:
            try: d = os.read(self.f, 8 * 64)
            except BlockingIOError: break
            if not d: break
            for _, v, t, n in struct.iter_unpack('<IhBB', d[:len(d) // 8 * 8]):
                if t & 2 and n < len(self.ax) and self.ax[n] is not None: self.v[self.ax[n]] = v
                elif t & 1 and n < len(self.bt): self.b = self.b | self.bt[n] if v else self.b & ~self.bt[n]
        sign = lambda v: (v > 9000) - (v < -9000)
        return [clamp((v + 32767) * 65535 / 65534) for v in self.v[:6]], self.b, HAT.get((sign(self.v[6]), sign(self.v[7])), 0)
    @classmethod
    def find(cls):
        for p in sorted(glob.glob('/dev/input/js*')):
            try: return cls(p)
            except OSError: pass

def find():
    if os.name == 'nt': return XInput.find() or WinJoy.find()
    return Js.find() if sys.platform == 'linux' else None
def line(ax, b, hat): return 'raw=%d,%d,%d,%d,%d,%d,%x,%d,%d\n' % (*(clamp(v) for v in ax), b, hat, clamp(32768 + (ax[5] - ax[4]) / 2))      # the dial: right trigger minus left

class Controller:
    def __init__(self, e): self.e, self.on, self.pad, self.sent, self.t, self.find = e, False, None, 0, None, find
    def start(self):
        self.on = True
        if not self.t or not self.t.is_alive(): self.t = threading.Thread(target=self.run, daemon=True); self.t.start()
    def stop(self): self.on = False; self.t and self.t.join(2)
    def status(self):
        if not self.on: return 'The controller of this computer is not used.  controller pc  uses it.'
        if not self.pad: return 'No controller found on this computer yet. Connect it as usual (cable or Bluetooth); it is found by itself.' + (' On a Mac this is not built yet.' if sys.platform == 'darwin' else '')
        return f'{self.pad.name}: ' + ('moves the pretend controllers.' if self.sent else 'found. Move a stick and it takes over.')
    def run(self):
        sock = of = rest = last = None; at = 0
        while self.on:
            try:
                if not self.pad:
                    self.pad = self.find(); rest = last = None
                    if not self.pad: time.sleep(2); continue
                    print(f'Controller: {self.pad.name} found. Move a stick and it takes over from the made-up movement.', flush=True)
                v = self.pad.read()
            except OSError:
                print('Controller: gone from this computer.', flush=True); self.pad, self.sent = None, 0; continue
            if rest is None and v != rest:
                rest = v
            if not self.sent and v[1:] == rest[1:] and all(abs(a - b) < 9000 for a, b in zip(v[0], rest[0])): time.sleep(.016); continue      # lies on the table: the made-up movement goes on
            if v != last or time.time() - at > 1:
                try:
                    if of is not self.e.p: sock = self.e._sock('p'); sock.settimeout(1); of = self.e.p; self.e.pad_sock = sock
                    sock.sendall(line(*v).encode()); last, at = v, time.time(); self.sent += 1
                except (OSError, RuntimeError): of = None; time.sleep(1)
            time.sleep(.016)

HELP = '''  controller               is a controller of this computer in use?  controller pc  uses it, controller off  leaves it
  controller moving        the pretend controllers move by themselves; controller still
  controller lx=50 a=1     sets sticks and buttons: lx ly rx ry dial (-100 to 100), lt rt (0 to 100), a b x y lb rb ...
  controller forget        they lose their pairing; controller away  switches them off, controller back  on'''
