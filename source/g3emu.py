"""Runs the Goggles 3 emulator (qemu-system-aarch64) on Linux, Windows or a Mac and gives tests a cable, buttons, a screen and a power switch."""
import hashlib, json, os, re, shlex, shutil, socket, struct, subprocess, sys, tarfile, tempfile, threading, time
WIN = os.name == 'nt' or bool(os.environ.get('G3_AS_WINDOWS'))         # no unix sockets, no Linux disk tools: network ports on this computer only, and a tar file as the inbox
MAC = sys.platform == 'darwin' or bool(os.environ.get('G3_AS_MAC')); TAR = WIN or MAC       # a Mac: sockets as on Linux, but none of Linux's disk tools
HERE = os.path.dirname(os.path.abspath(__file__))
MODEL = open(os.path.join(HERE, 'MODEL')).read().strip() if os.path.exists(os.path.join(HERE, 'MODEL')) else 'g3'; G2 = MODEL in ('g2', 'integra'); NAME = {'v2': 'FPV Goggles V2', 'n3': 'Goggles N3', 'integra': 'Goggles Integra'}.get(MODEL, 'Goggles ' + MODEL[1:]); UPDATE = open(os.path.join(HERE, 'UPDATE')).read().strip() if os.path.exists(os.path.join(HERE, 'UPDATE')) else '?'
DISKS = os.path.join(HERE, 'disks')
KEYS = dict(BACK='esc', OK='ret', TWO='tab', FINGER='spc', UP='up', DOWN='down', LEFT='left', RIGHT='right')

def qemu():
    """where the program is"""
    for p in (os.environ.get('QEMU'), shutil.which('qemu-system-aarch64'), *(os.path.join(os.environ.get(v, ''), 'qemu', 'qemu-system-aarch64.exe') for v in ('ProgramFiles', 'ProgramW6432', 'LOCALAPPDATA'))):
        if p and os.path.isfile(p): return p
    raise SystemExit('QEMU is not installed (qemu-system-aarch64 not found)')

def copy(a, b):
    """a disk copied without its empty parts"""
    with open(a, 'rb') as f, open(b, 'wb') as g:
        while d := f.read(1 << 20):
            if d.count(0) == len(d): g.seek(len(d), 1)
            else: g.write(d)
        g.truncate(f.tell())

def cpu():
    """the goggles' own kind of processor (Cortex-A55: half-precision maths, dot products); older QEMU doesn't know it"""
    h = subprocess.run([qemu(), '-M', 'virt', '-cpu', 'help'], capture_output=True, text=True).stdout
    return 'cortex-a55' if 'cortex-a55' in h else 'cortex-a76' if 'cortex-a76' in h else 'max'

def window_kind():
    h = subprocess.run([qemu(), '-display', 'help'], capture_output=True, text=True).stdout.split()
    if 'cocoa' in h: return 'cocoa'
    return 'sdl' if 'sdl' in h or 'gtk' not in h else 'gtk'      # sdl: the whole picture in a window of any size

CAREFUL = False         # settings.txt: mac = careful, or the fast mode did not start
def native():
    """a Mac with an Apple chip can run the goggles' programs on its own processor (Naco tried this first: a start in 3 seconds). It has no 32-bit mode, which the FPV Goggles V2 need"""
    if not MAC or CAREFUL or MODEL == 'v2': return False
    try: return 'hvf' in subprocess.run([qemu(), '-accel', 'help'], capture_output=True, text=True).stdout.split() and ('G3_AS_MAC' in os.environ or subprocess.run(['sysctl', '-n', 'hw.optional.arm64'], capture_output=True, text=True).stdout.strip() == '1')
    except OSError: return False

class Emu:
    # slow=True: time inside runs as slowly as the pretend processor, so that video programs keep up (their picture is then right, but in slow motion)
    def __init__(self, work, disks=DISKS, inbox=None, window=False, append='', slow=False, size=None, adb=False, memory=0, usb=False):
        self.memory = memory or {'g3': 512, 'v2': 3072}.get(MODEL, 2048)       # MB. Goggles 3: 512 leaves 453 MB in all, real ones have 450; with 2048 a mod that eats memory took so long that Tinkerglass never saw a crash loop
        self.one, self.two = threading.RLock(), threading.RLock(); self.w, self.src, self.inbox, self.window, self.append, self.slow, self.p, self.adb = work, disks, inbox, window, append, slow, None, adb; self.card = self.live = self.cable = None; self.usb = usb and MODEL != 'v2'; self.fast = not slow and native()
        self.size = size or ((1600, 720) if window else (1920, 1080))       # wider than 16:9: room for the buttons to click and the key list
        os.makedirs(work, exist_ok=True)
        for d in ('system', 'vendor', 'data', 'cache', 'blackbox'):
            if not os.path.exists(f'{work}/{d}.img') or d in (('system', 'vendor') if G2 else ('system',)) and self._older(): copy(f'{disks}/{d}.img', f'{work}/{d}.img')
        self.boots = 0
    def _older(self):
        """goggles made with an earlier emulator get its new system disk; it is never written to, mods and settings are on the others"""
        a, b = f'{self.src}/system.img', f'{self.w}/system.img'; return os.path.getmtime(a) > os.path.getmtime(b)
    def set_inbox(self, folder):
        """a folder that appears read-only at /tmp/inbox after the next power-on"""
        img = f'{self.w}/inbox.img'
        if os.path.exists(img): os.unlink(img)
        if TAR:
            with tarfile.open(img, 'w', format=tarfile.GNU_FORMAT) as t: t.add(folder, '.', filter=lambda i: (setattr(i, 'mode', 0o755), i)[1])
            self.inbox = img; return
        size = max(96, int(subprocess.run(['du', '-smL', folder], capture_output=True, text=True).stdout.split()[0]) * 6 // 5 + 32); subprocess.run(['truncate', '-s', f'{size}M', img], check=True); subprocess.run(['mke2fs', '-q', '-F', '-t', 'ext4', '-d', folder, img], check=True); self.inbox = img
    def on(self):
        try: return self._on()
        except RuntimeError as x:
            if not self.fast: raise
            self._careful(x); return self._on()
    def _careful(self, why):
        """the Mac's own processor didn't do: the pretend one, which is slower but the same as on Windows and Linux"""
        global CAREFUL
        CAREFUL = True; self.fast = False; why = ([l for l in str(why).splitlines() if l.strip() and 'warning:' not in l] or ['no reason given'])[0]; print(f'The fast mode did not work on this Mac ({why[:200]}). Trying again in the slow one.', flush=True); shutil.copy(f'{self.w}/qemu.err', f'{self.w}/fast-mode-qemu.txt'); os.path.exists(self.log) and shutil.copy(self.log, f'{self.w}/fast-mode-console.txt')
        self.p.kill(); self.p.wait(); self.up = False
    def _on(self):
        self.boots += 1; self.log = f'{self.w}/console.{self.boots}.log'
        t = self.t = tempfile.mkdtemp(prefix='g3')           # short paths for the sockets
        if WIN: ports = {}
        for n in 'cqfvkup' if WIN else '':                           # a free port each
            with socket.socket() as k: k.bind(('127.0.0.1', 0)); ports[n] = k.getsockname()[1]
        self.at = {n: ('127.0.0.1', ports[n]) if WIN else f'{t}/{n}' for n in 'cqfvkup'}; host = lambda n: f'host=127.0.0.1,port={ports[n]}' if WIN else f'path={t}/{n}'
        a = [qemu(), '-M', 'virt', '-cpu', 'host' if self.fast else cpu(), '-smp', '4', *(['-accel', 'hvf'] if self.fast else ['-accel', 'tcg,thread=single', '-icount', 'shift=0,sleep=off'] if self.slow else ['-accel', 'tcg,thread=multi']), '-m', str(self.memory), '-kernel', f'{self.src}/kernel', '-nodefaults',
             '-append', f'root=/dev/vda ro rootfstype=ext4 init=/sbin/g3boot console=ttyAMA0 loglevel=5 panic=-1 security=selinux selinux=1 enforcing=0 fbcon=map:9 vt.global_cursor_default=0 g3.time={int(time.time())} ' + ('mem=2G ' + 'g3.slow=1 ' * bool(self.slow) if MODEL == 'v2' else '') + ('video=Virtual-1:%dx%d ' % self.size if MAC else '') + self.append,       # a Mac's window begins at 640 x 480 and would make the goggles' screen as small
             '-serial', f'file:{self.log}', '-device', 'virtio-serial-pci',
             '-chardev', f'socket,id=c,{host("c")},server=on,wait=off', '-device', 'virtconsole,chardev=c', '-chardev', f'socket,id=f,{host("f")},server=on,wait=off', '-device', 'virtserialport,chardev=f,name=files', '-chardev', f'socket,id=v,{host("v")},server=on,wait=off', '-device', 'virtserialport,chardev=v,name=video', '-chardev', f'socket,id=q,{host("q")},server=on,wait=off', '-mon', 'chardev=q,mode=control',
             '-device', 'virtio-gpu-pci,xres=%d,yres=%d' % self.size, '-device', 'virtio-keyboard-pci', *(['-device', 'virtio-tablet-pci'] if self.size[0] * 9 > self.size[1] * 16 else []), '-display', window_kind() + ',show-cursor=on' if self.window else 'none', '-name', f'{NAME} emulator - Update {UPDATE} (the picture takes a few seconds)']
        if MODEL == 'g3': a += ['-chardev', f'socket,id=p,{host("p")},server=on,wait=off', '-device', 'virtserialport,chardev=p,name=pad']       # a real controller's sticks, controller.py
        if self.usb:                                            # the pretend USB cable, usbcable.py
            for n, name in ('k', 'cable'), ('u', 'usbadb'): a += ['-chardev', f'socket,id={n},{host(n)},server=on,wait=off', '-device', f'virtserialport,chardev={n},name={name}']
        if self.adb:
            self.adb = 0
            for p in range(5555, 5586, 2):                      # where the adb program looks for emulators; this computer only
                with socket.socket() as k:
                    if not WIN: k.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)      # as QEMU does: a port that was closed a moment ago is free
                    try: k.bind(('127.0.0.1', p)); self.adb = p; break
                    except OSError: pass
            if self.adb: a += ['-chardev', f'socket,id=adb,host=127.0.0.1,port={self.adb},server=on,wait=off', '-device', 'virtio-serial-pci,id=adbbus,max_ports=2', '-device', 'virtserialport,bus=adbbus.0,nr=1,chardev=adb,name=adb']
        names = ['system', 'vendor', 'data', 'cache', 'blackbox'] + (['inbox'] if self.inbox else [])
        for i, d in enumerate(names):
            f = self.inbox if d == 'inbox' else f'{self.w}/{d}.img'
            a += ['-drive', f'if=none,id=d{i},format=raw,file={f}', '-device', f'virtio-blk-pci,drive=d{i},addr=0x{i + 8:x}']
        if self.card: a += ['-drive', f'if=none,id=card,format=raw,file=nbd:unix:{self.card.sock},cache=none', '-device', 'virtio-blk-pci,drive=card,addr=0x10,serial=SDCARD']      # sdcard.Card
        if self.live: a += ['-drive', f'if=none,id=live,format=raw,file=nbd:127.0.0.1:{self.live},readonly=on', '-device', 'virtio-blk-pci,drive=live,addr=0x11,serial=LIVE']      # live.Live
        self.p = subprocess.Popen(a, stderr=open(f'{self.w}/qemu.err', 'w')); self.t0 = time.time()
        self.c = self._sock('c'); self.q = self._sock('q'); self.f = None; self.qf = self.q.makefile('r'); self.qf.readline(); self.qmp('qmp_capabilities'); self.up = False
        import videochip; self.chip = videochip.Chip(self._sock('v'))
        if self.usb and not self.cable:
            import usbcable; k = {'g3': {}, 'n3': dict(device_id='zv300', firmware='01.00.1500', adb_command=None), 'g2': dict(device_id='zv900', firmware='01.12.0000', adb_command=None), 'integra': dict(device_id='zv901', firmware='01.11.0000', adb_command=None)}[MODEL]
            if MODEL == 'g2':
                m = re.search(r'g3\.fw=([0-9.]+)', self.append); k['firmware'] = (m.group(1) if m else '01.12') + '.0000'
            self.cable = usbcable.Cable(self._usb_end, NAME, serial='EMULATOR-' + MODEL.upper(), adb_pid=usbcable.PID_G2_ADB if MODEL in ('g2', 'integra') else usbcable.PID, **k)
        return self
    def _usb_end(self, name):
        """a new connection to a port of the running goggles, for the USB cable"""
        s = socket.socket(socket.AF_INET if WIN else socket.AF_UNIX)
        try: s.connect(self.at['k' if name == 'cable' else 'u']); return s
        except OSError: s.close(); raise
    def _sock(self, n):
        for _ in range(600):
            if self.p.poll() is not None: break
            s = socket.socket(socket.AF_INET if WIN else socket.AF_UNIX)
            try: s.connect(self.at[n]); return s
            except OSError: s.close(); time.sleep(.1)
        raise RuntimeError('qemu did not start: ' + open(f'{self.w}/qemu.err').read())
    def qmp(self, cmd, **a):
        self.q.sendall((json.dumps({'execute': cmd, 'arguments': a}) + '\n').encode())
        while True:
            r = json.loads(self.qf.readline())
            if 'return' in r: return r['return']
            if 'error' in r: raise RuntimeError(r['error'])
    def ready(self, limit=120):
        try: return self._ready(min(limit, 60) if self.fast else limit)
        except RuntimeError as x:
            if not self.fast or 'BRICK' in str(x): raise
            self._careful(x); return self._on()._ready(max(limit, 240))
    def _ready(self, limit):
        self.c.settimeout(1); end = time.time() + limit
        while time.time() < end:
            if self.p.poll() is not None: raise RuntimeError('the emulator stopped during start-up')
            try:
                if b'\x02' in self.c.recv(100): self.up = True; return self
            except socket.timeout: pass
            if 'BRICK' in self.console(): raise RuntimeError('BRICK: ' + [l for l in self.console().splitlines() if 'BRICK' in l][0])
        raise RuntimeError('no answer from the emulator; console:\n' + self.console()[-3000:])
    def sh(self, cmd, limit=60, check=False):
        with self.one:                                      # the keyboard and a live source may both ask
            if not self.up: self.ready()
            self.c.settimeout(limit + 20); self.c.sendall(f'{limit} {cmd}\n'.encode()); b = b''
            while not re.search(rb'\x01(\d+)\n$', b[-20:]):
                d = self.c.recv(65536)
                if not d: raise RuntimeError('the cable went dead')
                b += d
        m = re.search(rb'\x01(\d+)\n$', b); out, rc = b[:m.start()].decode('utf-8', 'replace'), int(m[1])
        if check and rc: raise RuntimeError(f'{cmd}: exit {rc}\n{out}')
        return (rc, out) if not check else out
    def wait(self, cmd, limit=60, every=.5):
        end = time.time() + limit
        while time.time() < end:
            if self.sh(cmd, 30)[0] == 0: return True
            time.sleep(every)
        return False
    def key(self, *names, hold=.15, gap=.35):
        for n in names:
            k = {'type': 'qcode', 'data': KEYS[n]}
            for down in (True, False):
                self.qmp('input-send-event', events=[{'type': 'key', 'data': {'down': down, 'key': k}}]); time.sleep(hold if down else gap)
    def tap(self): self.key('OK')
    def tap2(self):
        """Goggles 2: a tap with two fingers"""
        self.key('TWO')
    def swipe(self, where): self.key(where.upper())
    def hold(self, sec, what=None): self.key((what or ('FINGER' if MODEL == 'g2' else 'OK')).upper(), hold=sec)
    # files go in and out in adb's own language, through a port of their own
    def _put(self, cmd, a0, a1, d=b''): c = int.from_bytes(cmd, 'little'); self.f.sendall(struct.pack('<6I', c, a0, a1, len(d), sum(d), c ^ 0xffffffff) + d)
    def _msg(self):
        def get(n):
            b = bytearray()
            while len(b) < n:
                d = self.f.recv(n - len(b))
                if not d: raise RuntimeError('the cable went dead')
                b += d
            return bytes(b)
        h = struct.unpack('<6I', get(24)); return h[0].to_bytes(4, 'little'), h[1], h[2], get(h[3])
    def _files(self):
        if not self.up: self.ready()
        if not self.f: self.f = self._sock('f'); self.f.settimeout(120); self._put(b'CNXN', 0x01000001, 65536, b'host::')
        self.n = getattr(self, 'n', 0) + 1; self._put(b'OPEN', self.n, 0, b'sync:\0'); self.far = 0; self.buf = bytearray()
        while not self.far:
            c, a0, a1, _ = self._msg()
            if c == b'OKAY' and a1 == self.n: self.far = a0
            elif c == b'CLSE' and a1 == self.n: raise RuntimeError('the goggles refused')
    def _say(self, d):
        for i in range(0, len(d), 65536):
            self._put(b'WRTE', self.n, self.far, d[i:i + 65536])
            while True:
                c, a0, a1, x = self._msg()
                if a1 != self.n: continue
                if c == b'OKAY': break
                if c == b'WRTE': self.buf += x; self._put(b'OKAY', self.n, self.far)
                else: raise RuntimeError('the goggles closed the connection')
    def _hear(self, n):
        while len(self.buf) < n:
            c, a0, a1, x = self._msg()
            if a1 != self.n: continue
            if c == b'WRTE': self.buf += x; self._put(b'OKAY', self.n, self.far)
            elif c == b'CLSE': raise RuntimeError('the goggles closed the connection')
        r = bytes(self.buf[:n]); del self.buf[:n]; return r
    def _end(self): self._put(b'CLSE', self.n, self.far)
    def push(self, src, dst):
        with self.two: return self._push(src, dst)
    def pull(self, src, dst):
        with self.two: return self._pull(src, dst)
    def _push(self, src, dst):
        """a file into the running goggles"""
        if dst.endswith('/') or self.sh(f'[ -d {shlex.quote(dst)} ]')[0] == 0: dst = dst.rstrip('/') + '/' + os.path.basename(src)
        with open(src, 'rb') as f:
            self._files(); p = f'{dst},{0o100755 if os.access(src, os.X_OK) and not WIN else 0o100644}'.encode(); d = b'SEND' + struct.pack('<I', len(p)) + p
            while b := f.read(65000): self._say(d + b'DATA' + struct.pack('<I', len(b)) + b); d = b''
        self._say(d + b'DONE' + struct.pack('<I', int(os.path.getmtime(src)))); k, n = struct.unpack('<4sI', self._hear(8)); m = self._hear(n) if k == b'FAIL' else b''; self._end()
        if k != b'OKAY': raise RuntimeError(m.decode(errors='replace'))
        return dst
    def _pull(self, src, dst):
        if os.path.isdir(dst): dst = os.path.join(dst, src.rsplit('/', 1)[-1])
        self._files(); p = src.encode(); self._say(b'RECV' + struct.pack('<I', len(p)) + p); out = None
        while True:
            k, n = struct.unpack('<4sI', self._hear(8))
            if k == b'FAIL': m = self._hear(n).decode(errors='replace'); self._end(); raise RuntimeError(m)
            if out is None: out = open(dst, 'wb')
            if k == b'DONE': out.close(); self._end(); return dst
            out.write(self._hear(n))
    def shot(self, path):
        self.qmp('screendump', filename=path, format='png'); return path
    def console(self): return open(self.log, errors='replace').read()
    def uptime(self): return float(self.sh('cat /proc/uptime', check=True).split()[0])
    def power_cut(self):
        """as pulling the battery: nothing is written any more"""
        self.p.kill(); self.p.wait(); self.up = False; self.c.close(); self.q.close(); self.f and self.f.close(); shutil.rmtree(self.t, True)
    def off(self):
        try: self.sh('setprop sys.powerctl shutdown', 5)
        except Exception: pass
        try: self.p.wait(30)
        except subprocess.TimeoutExpired: pass
        self.power_cut()

STAGE = '/data/tinkerglass/tmp/stage-0123456789abcdef'; TGD = ('/data' if G2 else '/vendor') + '/tinkerglass/current/bin/tgd'
def install(work, zips, want=None):
    """installs Tinkerglass and mods as its own installer does, and has them start at power-on"""
    import g3install
    files, names, notes = g3install.plan(zips, want); print('Installing:', ', '.join(names) or 'Tinkerglass without mods'); [print('  note:', n) for n in notes]
    e = Emu(work, append='g3.noboot'); e.inbox = f'{work}/inbox.img'; g3install.tar(e.inbox, files); e.on(); e.ready()
    e.sh(f'mkdir -p {STAGE} && cp -r /tmp/inbox/. {STAGE}/ && chmod 755 {STAGE}/files/bin/tgd && sync', 120, True)
    r, out = e.sh(f'{STAGE}/files/bin/tgd commit {STAGE}', 120)
    if r: e.off(); raise SystemExit('Tinkerglass refused to install:\n' + out)
    if G2 and 'files/mods/sounds/sounds.so' in files: e.sh('f=/data/tinkerglass/config/sounds.conf; mkdir -p /data/tinkerglass/config; [ -e $f ] || printf "sound=Off\\nall=1\\n" > $f')       # as Tinkerglass's own installer does on Goggles 2
    e.sh(f'{TGD} arm; sync', 60, True); e.off(); os.unlink(f'{work}/inbox.img')

def install_v2(e, zips):
    """FPV Goggles V2: mods that bring their own mod/install.sh, as Tinker V2 does. The same steps as its INSTALL.bat: copy the folder mod into the goggles and run the script there"""
    import zipfile
    done = True
    for z in zips:
        with zipfile.ZipFile(z) as f:
            at = sorted((n[:-len('install.sh')] for n in f.namelist() if n.endswith('mod/install.sh')), key=len)
            if not at: print(f'{os.path.basename(z)}: no mod/install.sh in it, so it is left out. Other files: put them into the folder files.'); continue
            print('Installing', os.path.basename(z), '(may take some minutes when slow = yes)'); e.sh('rm -rf /tmp/tv2i; mkdir -p /tmp/tv2i', check=True)
            with tempfile.TemporaryDirectory() as t:
                for n in f.namelist():
                    r = n[len(at[0]):]
                    if not n.startswith(at[0]) or n.endswith('/') or '..' in n.split('/'): continue
                    p = os.path.join(t, 'x'); open(p, 'wb').write(f.read(n))
                    if '/' in r: e.sh('mkdir -p ' + shlex.quote('/tmp/tv2i/' + r.rsplit('/', 1)[0]))
                    e.push(p, '/tmp/tv2i/' + r)
        c, out = e.sh('sh /tmp/tv2i/install.sh; r=$?; rm -rf /tmp/tv2i; sync; exit $r', 900); print(out.strip()); done = done and not c
        if c: print('NOT INSTALLED. The reason is in the text above.')
    return done

HELP = '''  tap                      a tap on the touchpad, or OK
  tap2                     a tap with two fingers (Goggles 2)
  swipe left               also right, up, down
  hold 3                   a finger that rests 3 seconds; hold BACK 3 holds that button
  key BACK                 also OK, UP, DOWN, LEFT, RIGHT
  push file /data/x        copies a file into the goggles;  pull /data/x file  gets one out
  shot picture.png         saves the picture
  latency [COUNT]          G2/G3: mark live video or use idle test cards (default 30)
  live flight fpv PORT FILE  tgemu camera with live telemetry OSD
  live flight fpv-raw PORT FILE  50 fps before simulated video delay
  live flight udp PORT     G2/G3: tgemu instruments (loopback, default 14550)
  live flight replay FILE  timed CSV or tgemu packed NPZ
  live flight camera FILE  running tgemu video file, camera_full=true
  live file-rate PATH      follow recording timestamps at 960x540
  live iq analog PORT      optional display size after port: 4:3 (default), 16:9 or inset
  live iq MODE PORT        local TCP IQ: hdzero, hdzero-narrow, analog, iqp, avatar or ascent
  live iq iqp 5706         analog IQP1. Optional antenna=0..3. CS16/IQP controls:
                           gain=100 noise=0 mute=0 period=1000 seed=1 (percent, ms)
  live receiver PORT       local MPEG-TS video from a receiver on UDP (default 5600)
  live open58              shows the picture of Open58 in the goggles; also: live window NAME, live screen,
                           live camera NAME, live file PATH, live signal, live off; live alone tells how it goes
  live hdzero              a raw digital signal, decoded in the goggles by the mod; also: live avatar, live ascent,
                           and each with a recording: live hdzero FILE.cs16
  live avatar-pc           Avatar decoded by this computer instead of the mod, after building native/; also: live ascent-pc
  live openipc             a made-up OpenIPC signal on the pretend radio, for the mod Falcon; live radio FILE: any recording
  live moonlight           a made-up Walksnail Moonlight VTX on the pretend radio, for the mod open-avatar (slow = yes)
  radio                    what the pretend radio does; radio help says more (Goggles 2 only)
  cut                      pulls the battery and puts it back
  off                      switches off
  anything else            is a shell command inside the goggles'''.replace(' (Goggles 2)', '' if MODEL == 'g2' else ' (Goggles 2 only)').replace(' (Goggles 2 only)\n  cut', '\n  cut' if G2 else ' (Goggles 2 and Integra only)\n  cut')
if MODEL != 'v2' and not os.path.isdir(os.path.join(HERE, 'signals')): HELP = '\n'.join(l for l in HELP.splitlines() if 'live hdzero' not in l and 'live openipc' not in l and 'live moonlight' not in l)
if MODEL == 'v2': HELP = '\n'.join(l for l in HELP.splitlines() if not l.startswith(('  live', '           ', '  radio', '  tap', '  swipe', '  hold')) or l.startswith('                           goggles')).replace('  key BACK                 also OK', '  key BACK                 a button; also OK')
if MODEL == 'g3':
    import controller; HELP += '\n' + controller.HELP
def settings(path):
    """the file settings.txt: lines like  slow = yes"""
    try: t = open(path, encoding='utf-8-sig', errors='replace').read() if path else ''
    except OSError: t = ''
    return {k.strip().lower(): v.strip() if k.strip().lower() == 'live' else v.strip().lower() for k, v in (l.split('=', 1) for l in t.splitlines() if '=' in l and not l.lstrip().startswith('#'))}

def main():
    import argparse
    a = argparse.ArgumentParser(description='Start the emulator by hand. Keys: arrows, Enter = OK, Esc = BACK.')
    a.add_argument('work', help='folder for this pretend pair of goggles (kept between starts)'); a.add_argument('--inbox', help='folder to show at /tmp/inbox'); a.add_argument('--files', help='the same, but only if there is something in it'); a.add_argument('--no-window', action='store_true'); a.add_argument('--big', action='store_true', help='a window of 2400 x 1080 instead of 1600 x 720')
    a.add_argument('--mods', help='folder with Tinkerglass\'s zip and mods\' zips: installed when they changed since the last start'); a.add_argument('--only', help='of those, only these mods (ids with commas between)')
    a.add_argument('--firmware', choices=('01.12', '01.14'), help='Goggles 2: the firmware version the goggles name'); a.add_argument('--slow', action='store_true', help='time inside runs only as fast as this computer keeps up'); a.add_argument('--adb', action='store_true', help='let the adb program of this computer reach the goggles'); a.add_argument('--usb', action='store_true', help='let this computer see the goggles as a USB device (needs a USB/IP client, see README)'); a.add_argument('--live', help='a live picture from this computer: open58, "window NAME", screen, "camera NAME", "file PATH", signal or off'); a.add_argument('--settings', help='text file with the same choices')
    a.add_argument('--fpv-native', action='store_true', help='G2/G3: match the 768x576 tgemu camera height')
    o = a.parse_args(); s = settings(o.settings)
    native_view = MODEL in ('g2','g3') and (o.fpv_native or s.get('fpv_native') == 'yes')
    if s.get('slow') == 'yes': o.slow = True
    if s.get('adb') == 'yes': o.adb = True
    if s.get('usb') == 'yes': o.usb = True
    if o.usb and MODEL == 'v2': o.usb = False; print('USB: not in the FPV Goggles V2.')
    global CAREFUL
    if s.get('mac') == 'careful': CAREFUL = True
    fw = (o.firmware or s.get('firmware', '')) if MODEL == 'g2' else ''; os.makedirs(o.work, exist_ok=True); build = s.get('build', '') if MODEL == 'integra' else ''
    if build and not re.fullmatch(r'\d{1,3}(\.\d{1,3}){3}', build): print('settings.txt: build must look like 10.00.81.98, so the usual one is used.'); build = ''
    o.v2 = ' '.join(f'g3.{k}={v}' for k, v in (('mode', {'fpv': 'fpv'}.get(s.get('mode', ''))), ('radio', {'1.07': '1070', 'other': 'other'}.get(s.get('radio', ''))), ('fw', {'other': 'other'}.get(s.get('firmware', '')))) if v) if MODEL == 'v2' else ''
    zips = sorted(os.path.join(o.mods, f) for f in os.listdir(o.mods) if f.lower().endswith('.zip')) if o.mods and os.path.isdir(o.mods) else []
    if zips and MODEL != 'v2':
        now = ' '.join([hashlib.sha256(open(z, 'rb').read()).hexdigest() for z in zips] + [o.only or '']); seen = os.path.join(o.work, 'installed')
        if not os.path.exists(seen) or open(seen).read() != now:
            import g3install
            try: install(o.work, zips, o.only.split(',') if o.only else None); open(seen, 'w').write(now)
            except g3install.Bad as x: print('\nNOT INSTALLED:', x, '\n')
    mb = s.get('memory', ''); mb = int(mb) if mb.isdigit() and 512 <= int(mb) <= 8192 else 0
    if s.get('memory') and not mb: print('settings.txt: memory must be a number of MB between 512 and 8192, so the usual amount is used.')
    size = (2400,1080) if o.big else None
    if native_view and not o.big:
        size = (1024 if o.no_window else 1280,576)
    e = Emu(o.work, window=not o.no_window, size=size, append=f'g3.fw={fw}' if fw else f'g3.build={build}' if build else o.v2, slow=o.slow, adb=o.adb, memory=mb, usb=o.usb); print('Starting the goggles. Mods need about a minute more.' if zips and MODEL != 'v2' else 'Starting the goggles.')
    import live; L = live.Live(e); e.mods = o.mods
    if s.get('obs') == 'yes' and MODEL != 'v2':
        import obsview
        try: L.view = obsview.View(goggles=L); print(f'OBS: ready on this computer, port {L.view.port}. Files for OBS are in the folder obs, see its README.')
        except OSError as x: print(f'OBS: off, the port is taken ({x}). Is Goggles View running already?')
    if not o.inbox and o.files and os.path.isdir(o.files) and any(f != 'put-files-here.txt' for f in os.listdir(o.files)): o.inbox = o.files; print('Your files are in /tmp/inbox inside the goggles.')
    if o.inbox: e.set_inbox(o.inbox)
    e.on().ready(1200 if o.slow else 240); MAC and print('Speed: this Mac\'s own processor (fast).' if e.fast else 'Speed: a pretend processor (slow).'); print('Ready. In the window: click the buttons, or arrows, Enter = OK, Esc = BACK. Here: shell commands, or help')
    if zips and MODEL == 'v2':
        now = ' '.join(hashlib.sha256(open(z, 'rb').read()).hexdigest() for z in zips); seen = os.path.join(o.work, 'installed')
        if (not os.path.exists(seen) or open(seen).read() != now) and install_v2(e, zips): open(seen, 'w').write(now)
    if e.adb: print(f'adb: this goggles is emulator-{e.adb - 1}, as in  adb -s emulator-{e.adb - 1} shell    (not in "adb devices"? Then: adb connect 127.0.0.1:{e.adb})')
    elif o.adb: print('adb: no free port between 5555 and 5585, so it is off.')
    if e.cable:
        import usbcable; at = f'127.0.0.1:{e.cable.port}'
        if WIN and usbcable.usbip_exe(): threading.Thread(target=usbcable.plug, args=(at,), daemon=True).start()
        elif WIN: print('USB: Windows needs the free program USBip for this, see README. Then start again.')
        elif MAC: print('USB: a Mac has no program for this that we know of.')
        else: print(f'USB: to plug the goggles in, in another terminal:  sudo modprobe vhci-hcd; sudo python3 {shlex.quote(os.path.join(HERE, "usbcable.py"))} plug {at}')
    if MODEL != 'v2': L.start(o.live or s.get('live', 'off'))
    C = controller.Controller(e) if MODEL == 'g3' else None
    if C and s.get('controller', 'pc') == 'pc': C.start()
    on = [True]
    def watch():                                            # switched off with the Power button, or the window was closed
        while on[0]:
            time.sleep(.5); p = e.p
            if on[0] and p.poll() is not None: time.sleep(.5)
            if on[0] and p is e.p and p.poll() is not None: print('\nThe goggles are off.', flush=True); shutil.rmtree(e.t, True); os._exit(0)
    threading.Thread(target=watch, daemon=True).start()
    try:
        for l in sys.stdin:
            l = l.strip()
            if e.p.poll() is not None: break
            w = l.split(); c = w[0] if w else ''
            if c in ('help', 'key', 'tap', 'tap2', 'swipe', 'hold', 'push', 'pull', 'shot'):
                try:
                    if c == 'help': print(HELP)
                    elif c == 'key': e.key(*[k.upper() for k in w[1:]])
                    elif c == 'tap': e.tap()
                    elif c == 'tap2': e.tap2()
                    elif c == 'swipe': e.swipe(w[1])
                    elif c == 'hold': e.hold(float(w[-1]), w[1] if len(w) > 2 else None)
                    elif c == 'shot': print(e.shot(os.path.abspath(l[5:].strip())))
                    else: v = [x.strip('"') for x in shlex.split(l, posix=not WIN)]; print(getattr(e, c)(v[1], v[2]))
                except (KeyError, IndexError, ValueError, OSError, RuntimeError) as x: print('That did not work:', x, '\n' + HELP if isinstance(x, (KeyError, IndexError, ValueError)) else '')
            elif c == 'latency' and MODEL in ('g2','g3'):
                try:
                    from native.display_probe import measure
                    print('RGB queue to QEMU framebuffer (includes polling):',
                          measure(e, L, int(w[1]) if len(w) > 1 else 30))
                except (ImportError, ValueError, RuntimeError, OSError) as x:
                    print('Display test:', x)
            elif c == 'live' and MODEL == 'v2': print('The FPV Goggles V2 have no live picture from this computer. Put a radio-FREQUENCY.cs16 file into the folder files, see README.')
            elif c == 'controller' and C:
                if len(w) == 1: print(C.status())
                elif w[1] == 'pc': C.start(); time.sleep(.3); print(C.status())
                else: C.stop(); print('' if w[1] == 'off' else e.sh('g3pad ' + ' '.join(shlex.quote(x) for x in w[1:]))[1], end='')
            elif c == 'live' and len(w) == 1: print(L.status())
            elif c == 'live': L.start(l[5:])
            elif l == 'cut': on[0] = False; e.power_cut(); e.on().ready(); on[0] = True; threading.Thread(target=watch, daemon=True).start(); print('on again')
            elif l == 'off': break
            elif l: print(e.sh(l, 600)[1], end='')           # a mod's start can take minutes here
    except KeyboardInterrupt: pass
    on[0] = False; L.close()
    if e.p.poll() is None: e.off()
if __name__ == '__main__': main()
