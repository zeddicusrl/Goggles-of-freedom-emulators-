"""Runs a pretend pair of FPV goggles (qemu-system-aarch64) on Linux, Windows or a Mac: window, buttons, a picture from this computer, a folder as SD card, a command line. SPDX: MIT"""
import json, os, re, shlex, shutil, socket, subprocess, sys, tarfile, tempfile, threading, time
WIN = os.name == 'nt' or bool(os.environ.get('HZ_AS_WINDOWS')); MAC = sys.platform == 'darwin' or bool(os.environ.get('HZ_AS_MAC'))
HERE = os.path.dirname(os.path.abspath(__file__)); DISKS = os.path.join(HERE, 'disks')
def word(f, d): p = os.path.join(HERE, f); return open(p).read().strip() if os.path.exists(p) else d
UPDATE = word('UPDATE', '1'); MODELS = {'goggle': 'HDZero Goggle', 'goggle2': 'HDZero Goggle 2', 'boxpro': 'HDZero BoxPro', 'ascent': 'Ascent Goggles', 'avatar-sbc': 'AVATAR-SBC-VRX receiver'}
KEYS = dict(UP='up', DOWN='down', LEFT='left', RIGHT='right', OK='ret', PRESS='ret', SPACE='spc', BUTTON='spc', RECORD='spc', BACK='esc', PAIR='l')

def qemu():
    for p in (os.environ.get('QEMU'), shutil.which('qemu-system-aarch64'), *(os.path.join(os.environ.get(v, ''), 'qemu', 'qemu-system-aarch64.exe') for v in ('ProgramFiles', 'ProgramW6432', 'LOCALAPPDATA'))):
        if p and os.path.isfile(p): return p
    raise SystemExit('QEMU is not installed (qemu-system-aarch64 not found)')
def cpu():
    h = subprocess.run([qemu(), '-M', 'virt', '-cpu', 'help'], capture_output=True, text=True).stdout; return 'cortex-a55' if 'cortex-a55' in h else 'cortex-a53'      # one that also runs 32-bit programs, as HDZero's are
def window_kind():
    h = subprocess.run([qemu(), '-display', 'help'], capture_output=True, text=True).stdout.split(); return 'cocoa' if 'cocoa' in h else 'sdl' if 'sdl' in h or 'gtk' not in h else 'gtk'
CAREFUL = False
def native(model):
    """a Mac with an Apple chip can run the Ascent's and the AVATAR-SBC-VRX's programs on its own processor. HDZero's are 32-bit, which it can't"""
    if not MAC or CAREFUL or model not in ('ascent', 'avatar-sbc'): return False
    try: return 'hvf' in subprocess.run([qemu(), '-accel', 'help'], capture_output=True, text=True).stdout.split() and ('HZ_AS_MAC' in os.environ or subprocess.run(['sysctl', '-n', 'hw.optional.arm64'], capture_output=True, text=True).stdout.strip() == '1')
    except OSError: return False
def copy(a, b):
    """a disk copied without its empty parts"""
    with open(a, 'rb') as f, open(b, 'wb') as g:
        while d := f.read(1 << 20):
            if d.count(0) == len(d): g.seek(len(d), 1)
            else: g.write(d)
        g.truncate(f.tell())

class Emu:
    def __init__(self, work, model, disks=DISKS, card=None, window=False, size=None, append=''):
        self.w, self.model, self.src, self.folder, self.window, self.append = work, model, disks, card, window, append; self.size = size or (1600, 720); self.live = None; self.p = None; self.boots = 0; self.fast = native(model); os.makedirs(work, exist_ok=True)
        a, b = f'{disks}/{model}/app.img', f'{work}/app.img'
        if not os.path.exists(b) or os.path.getmtime(a) > os.path.getmtime(b): copy(a, b)
    def on(self):
        try: return self._on()
        except RuntimeError as x:
            if not self.fast: raise
            self._careful(x); return self._on()
    def _careful(self, why):
        """the Mac's own processor didn't do: the pretend one, slower, as on Windows and Linux"""
        self.fast = False; why = ([l for l in str(why).splitlines() if l.strip() and 'warning:' not in l] or ['no reason given'])[0]; print(f'The fast mode did not work on this Mac ({why[:200]}). Trying again in the slow one.', flush=True); shutil.copy(f'{self.w}/qemu.err', f'{self.w}/fast-mode-qemu.txt'); os.path.exists(self.log) and shutil.copy(self.log, f'{self.w}/fast-mode-console.txt')
        self.p.kill(); self.p.wait(); self.up = False
    def _on(self):
        self.boots += 1; self.log = f'{self.w}/console.{self.boots}.log'; t = self.t = tempfile.mkdtemp(prefix='hz'); m = self.model; copy(f'{self.src}/sd.img', f'{self.w}/sd.img')
        with tarfile.open(f'{self.w}/sdfiles.tar', 'w', format=tarfile.GNU_FORMAT) as f:
            if self.folder and os.path.isdir(self.folder): f.add(self.folder, '.', filter=lambda i: None if os.path.basename(i.name) == 'put-files-here.txt' else (setattr(i, 'mode', 0o755), i)[1])
        with open(f'{self.w}/sdout.tar', 'wb') as f: f.truncate(600 << 20)
        ports = {}
        for n in 'cq' if WIN else '':
            with socket.socket() as k: k.bind(('127.0.0.1', 0)); ports[n] = k.getsockname()[1]
        self.at = {n: ('127.0.0.1', ports[n]) if WIN else f'{t}/{n}' for n in 'cq'}; host = lambda n: f'host=127.0.0.1,port={ports[n]}' if WIN else f'path={t}/{n}'
        a = [qemu(), '-M', 'virt', '-cpu', 'host' if self.fast else cpu(), '-smp', '4', '-accel', 'hvf' if self.fast else 'tcg,thread=multi', '-m', '1024', '-kernel', f'{self.src}/kernel', '-initrd', f'{self.src}/{m}/start.cpio', '-nodefaults',
             '-append', f'rdinit=/init console=ttyAMA0 loglevel=4 panic=-1 fbcon=map:9 vt.global_cursor_default=0 hz.time={int(time.time())} ' + ('video=Virtual-1:%dx%d ' % self.size if MAC else '') + self.append,       # a Mac's window begins at 640 x 480 and would make the goggles' screen as small
             '-serial', f'file:{self.log}', '-device', 'virtio-serial-pci',
             '-chardev', f'socket,id=c,{host("c")},server=on,wait=off', '-device', 'virtconsole,chardev=c', '-chardev', f'socket,id=q,{host("q")},server=on,wait=off', '-mon', 'chardev=q,mode=control',
             '-device', 'virtio-gpu-pci,xres=%d,yres=%d' % self.size, '-device', 'virtio-keyboard-pci', '-device', 'virtio-tablet-pci', '-display', window_kind() + ',show-cursor=on' if self.window else 'none', '-name', f'{MODELS[m]} emulator - Update {UPDATE} (the picture takes a few seconds)']
        for i, (n, f) in enumerate((('APP', 'app.img'), ('SDCARD', 'sd.img'), ('SDFILES', 'sdfiles.tar'), ('SDOUT', 'sdout.tar'))): a += ['-drive', f'if=none,id=d{i},format=raw,file={self.w}/{f}', '-device', f'virtio-blk-pci,drive=d{i},serial={n}']
        if self.live: a += ['-drive', f'if=none,id=live,format=raw,file=nbd:127.0.0.1:{self.live},readonly=on', '-device', 'virtio-blk-pci,drive=live,serial=LIVE']
        self.p = subprocess.Popen(a, stderr=open(f'{self.w}/qemu.err', 'w')); self.c = self._sock('c'); self.q = self._sock('q'); self.qf = self.q.makefile('r'); self.qf.readline(); self.qmp('qmp_capabilities'); self.up = False; return self
    def _sock(self, n):
        for _ in range(600):
            if self.p.poll() is not None: break
            s = socket.socket(socket.AF_INET if WIN else socket.AF_UNIX)
            try: s.connect(self.at[n]); return s
            except OSError: s.close(); time.sleep(.1)
        raise RuntimeError('QEMU did not start: ' + open(f'{self.w}/qemu.err').read())
    def qmp(self, cmd, **a):
        self.q.sendall((json.dumps({'execute': cmd, 'arguments': a}) + '\n').encode())
        while True:
            r = json.loads(self.qf.readline())
            if 'return' in r: return r['return']
            if 'error' in r: raise RuntimeError(r['error'])
    def ready(self, limit=180):
        try: return self._ready(60 if self.fast else limit)
        except RuntimeError as x:
            if not self.fast: raise
            self._careful(x); return self._on()._ready(limit)
    def _ready(self, limit):
        self.c.settimeout(1); end = time.time() + limit
        while time.time() < end:
            if self.p.poll() is not None: raise RuntimeError('the emulator stopped during start-up: ' + open(f'{self.w}/qemu.err').read())
            try:
                if b'\x02' in self.c.recv(100): self.up = True; return self
            except socket.timeout: pass
        raise RuntimeError('no answer from the emulator; console:\n' + self.console()[-3000:])
    def sh(self, cmd, limit=60, check=False):
        if not self.up: self.ready()
        self.c.settimeout(limit + 20); self.c.sendall(f'{limit} {cmd}\n'.encode()); b = b''
        while not re.search(rb'\x01(\d+)\n$', b):
            d = self.c.recv(65536)
            if not d: raise RuntimeError('the goggles are off')
            b += d
        m = re.search(rb'\x01(\d+)\n$', b); out, rc = b[:m.start()].decode('utf-8', 'replace'), int(m[1])
        if check and rc: raise RuntimeError(f'{cmd}: exit {rc}\n{out}')
        return out if check else (rc, out)
    def key(self, *names, hold=.12, gap=.3):
        for n in names:
            k = {'type': 'qcode', 'data': KEYS[n.upper()]}
            for down in (True, False): self.qmp('input-send-event', events=[{'type': 'key', 'data': {'down': down, 'key': k}}]); time.sleep(hold if down else gap)
    def shot(self, path): self.qmp('screendump', filename=path, format='png'); return path
    def console(self): return open(self.log, errors='replace').read()
    def cut(self):
        """as pulling the battery"""
        self.p.kill(); self.p.wait(); self.up = False; self.c.close(); self.q.close(); shutil.rmtree(self.t, True)
    def off(self):
        """switches off properly; files that the goggles made or changed on the SD card come into the folder"""
        try: self.c.sendall(b'60 hz off\n')
        except OSError: pass
        try: self.p.wait(60)
        except subprocess.TimeoutExpired: pass
        self.cut(); n = 0
        try:
            top = os.path.realpath(self.folder) if self.folder else None
            with tarfile.open(f'{self.w}/sdout.tar') as f:
                for i in f if top else ():
                    p = os.path.realpath(os.path.join(top, i.name))
                    if not i.isfile() or not p.startswith(top + os.sep) or os.path.exists(p) and os.path.getsize(p) == i.size and abs(os.path.getmtime(p) - i.mtime) < 3: continue
                    os.makedirs(os.path.dirname(p), exist_ok=True); n += 1
                    with f.extractfile(i) as a, open(p, 'wb') as b: shutil.copyfileobj(a, b)
                    os.utime(p, (i.mtime, i.mtime))
        except (tarfile.TarError, OSError) as x: print('The SD card could not be read back:', x)
        for x in ('sdout.tar', 'sdfiles.tar', 'sd.img'):
            try: os.unlink(f'{self.w}/{x}')
            except OSError: pass
        return n

HELP = '''  key UP DOWN OK SPACE       presses keys; OK is the dial's button (Ascent: UP DOWN LEFT RIGHT OK
                             BACK RECORD PAIR)
  hold OK 1                  holds a button for 1 second
  live test                  shows a test picture; also: live open58, live window NAME, live screen,
                             live camera NAME, live file PATH, live off; live alone tells how it goes
  set battery 7.4            the battery's voltage; also: set temp 60, set move on (your head),
                             set channel R4 (what the pretend transmitter sends on, or: any), set osd on
  shot picture.png           saves the picture
  log                        the last lines that the goggles' program wrote
  cut                        pulls the battery and puts it back
  off                        switches off
  anything else              is a command inside the goggles'''
def settings(path):
    try: t = open(path, encoding='utf-8-sig', errors='replace').read() if path else ''
    except OSError: t = ''
    return {k.strip().lower(): v.strip() for k, v in (l.split('=', 1) for l in t.splitlines() if '=' in l and not l.lstrip().startswith('#'))}
def main():
    import argparse
    a = argparse.ArgumentParser(description='Start the pretend goggles.'); a.add_argument('work', help='folder for this pair of goggles (kept between starts)'); a.add_argument('--model', choices=MODELS); a.add_argument('--card', help='folder that is the SD card'); a.add_argument('--no-window', action='store_true'); a.add_argument('--big', action='store_true'); a.add_argument('--live'); a.add_argument('--settings')
    o = a.parse_args(); s = settings(o.settings); m = o.model or s.get('model', '').lower().replace(' ', '') or sorted(d for d in os.listdir(DISKS) if d in MODELS)[0]
    if m not in MODELS or not os.path.isdir(os.path.join(DISKS, m)): raise SystemExit(f'There is no model "{m}". There is: ' + ', '.join(d for d in MODELS if os.path.isdir(os.path.join(DISKS, d))))
    global CAREFUL
    if s.get('mac', '').lower() == 'careful': CAREFUL = True
    e = Emu(os.path.join(o.work, m), m, card=o.card, window=not o.no_window, size=(2400, 1080) if o.big or s.get('big', '').lower() == 'yes' else None)
    if m == 'ascent' and (s.get('osd', '').lower() or ('on' if (o.live or s.get('live', 'test')) == 'test' else 'off')) in ('off', 'no'): e.append = 'hz.osd=off'
    import live; L = live.Live(e); print(f'Starting: {MODELS[m]}.'); e.on().ready(); MAC and print('Speed: this Mac\'s own processor (fast).' if e.fast else 'Speed: a pretend processor (slow).')
    def world():
        for k in ('battery', 'channel', 'temp', 'move', 'osd'):
            if s.get(k): e.sh(f'hz set {k} {shlex.quote(s[k])}')
        if not s.get('osd'): e.sh('hz set osd ' + ('on' if L.what == 'test' else 'off'))
    L.start(o.live or s.get('live', 'test')); world(); print('Ready. Keys are listed in the window. Here: help shows the commands, off switches off.'); on = [True]
    def watch():
        while on[0]:
            time.sleep(.5); p = e.p
            if on[0] and p.poll() is not None: time.sleep(.5)
            if on[0] and p is e.p and p.poll() is not None: print('\nThe goggles are off.', flush=True); shutil.rmtree(e.t, True); os._exit(0)
    threading.Thread(target=watch, daemon=True).start()
    try:
        for l in sys.stdin:
            l = l.strip(); w = l.split(); c = w[0].lower() if w else ''
            if e.p.poll() is not None: break
            try:
                if c == 'help': print(HELP)
                elif c == 'key': e.key(*w[1:])
                elif c == 'hold': e.key(w[1], hold=float(w[2]) if len(w) > 2 else 1)
                elif c == 'shot': print(e.shot(os.path.abspath(l[5:].strip() or 'picture.png')))
                elif c == 'log': print(e.sh('tail -n 40 /tmp/goggles.log')[1])
                elif c == 'set': r, t = e.sh('hz ' + ' '.join(shlex.quote(x) for x in w)); print('ok' if not r else 'That did not work.\n' + HELP)
                elif c == 'live' and len(w) == 1: print(f'live = {L.what or "off"}' + (f', {L.rate():.0f} pictures a second' if L.what else ''))
                elif c == 'live': L.start(l[5:]); e.sh('hz set osd ' + ('on' if L.what == 'test' else 'off'))
                elif c == 'cut': on[0] = False; e.cut(); e.on().ready(); world(); on[0] = True; threading.Thread(target=watch, daemon=True).start(); print('on again')
                elif c == 'off': break
                elif l: print(e.sh(l)[1], end='')
            except (KeyError, IndexError, ValueError, RuntimeError, OSError) as x: print('That did not work:', x)
    except KeyboardInterrupt: pass
    on[0] = False; print('Switching off.'); L.close()
    if e.p.poll() is None: n = e.off(); n and print(f'{n} new or changed file{"s" * (n > 1)} from the SD card came into {o.card}')
if __name__ == '__main__': main()
