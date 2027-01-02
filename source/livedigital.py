"""live = hdzero, avatar, ascent: a raw digital signal goes into the goggles and is decoded THERE, by the mod's own program. In slow motion, the pretend processor is slow.
  hdzero               a made-up HDZero signal (made in the goggles, about half a minute the first time)
  hdzero REC.cs16      the first half second of a recording from Open58 or fpvDROID, over and over; also OpenOFDM's own .iqp
  avatar [REC]         Kookaburra's decoder: its own .iqp, or a .cs16
  ascent [REC]         the fpvOS mod's receiver code, in our small program signals/ascent-rx: .fiq (the radio's 1 ms pieces) or .cs16
Which program: one in the folder files (open_ofdm_view, kooka-core..., ascent-rx), so that you can try your own build; else the installed mod's; else the one in a zip in the folder mods.
HDZero's mod draws its picture itself. Avatar and Ascent give H.265, for which real goggles have a chip and these have none: this computer's ffmpeg decodes that and sends the picture back.
  openipc [REC]        different: this one is on the air of the PRETEND RADIO (src/sparrow2.c). The Falcon mod, opened from its menu, loads that radio, tunes it and finds the signal the way it does on real goggles. Made up, or a .iq (FIQ1) or .cs16
  moonlight            a made-up Walksnail Moonlight VTX on the pretend radio, for the mod open-avatar, opened from its menu (src/moonlight.h)
  radio REC            any recording on the pretend radio, for whichever mod uses the goggles' own radio
Nothing real is tuned, nothing is sent. SPDX: MIT"""
import base64, json, lzma, os, re, shlex, shutil, struct, subprocess, tempfile, threading, time, zipfile
HERE = os.path.dirname(os.path.abspath(__file__)); D = '/tmp/signal'; PIPE = D + '/air'; SECONDS = .5
def ours(name):
    for d in (HERE, os.path.dirname(HERE)):
        for s in ('signals', ''):
            if os.path.isfile(p := os.path.join(d, s, name)): return p
    raise RuntimeError(f'{name} is missing in this folder')
def put(e, src, name):
    e.push(src, f'{D}/{name}'); e.sh(f'chmod 755 {D}/{name}', check=True); return f'{D}/{name}'
def unpack(b, want):
    """a file out of Kookaburra's programs.kpk (its mod/pack.py)"""
    if b[:8] != b'KOOKAPK1': return None
    raw = lzma.decompress(b[16:], format=lzma.FORMAT_ALONE); n = struct.unpack_from('<I', raw)[0]; at = 4 + 40 * n
    for i in range(n):
        name, size, _ = struct.unpack_from('<32sII', raw, 4 + 40 * i)
        if name.rstrip(b'\0').decode() == want: return raw[at:at + size]
        at += size
def program(live, title, names, mod, folder):
    """the mod's program for this signal, as a path in the goggles"""
    from live import Trouble
    e = live.emu
    for f in e.sh('ls /tmp/inbox 2>/dev/null')[1].split():
        if any(re.fullmatch(n + r'[\w.-]*', f) for n in names): return put_inside(e, f'/tmp/inbox/{f}'), f'your {f}'
    if folder:
        r = e.sh('ls ' + ' '.join(f'{r}/tinkerglass/current/mods/{mod}/bin/{n}' for r in ('/vendor', '/data') for n in names) + ' 2>/dev/null')[1].split()
        if r: return r[0], f'the installed {title}'
    d = getattr(e, 'mods', None)
    for z in sorted((os.path.join(d, x) for x in os.listdir(d) if x.lower().endswith('.zip')), reverse=True) if d and os.path.isdir(d) else ():
        with zipfile.ZipFile(z) as f:
            for m in f.namelist():
                b = None
                if f'/{mod}/' in '/' + m and m.rsplit('/', 1)[-1] in names: b = f.read(m)
                elif m.endswith('programs.kpk'): b = next((x for x in (unpack(f.read(m), n) for n in names) if x), None)
                if b:
                    t = tempfile.mkdtemp(prefix='g3sig')
                    try: open(p := os.path.join(t, 'p'), 'wb').write(b); return put(e, p, names[0]), 'the one in ' + os.path.basename(z)
                    finally: shutil.rmtree(t, True)
    raise Trouble(f"{title} was not found. Put its zip into the folder mods, or its program ({names[0]}) into the folder files, and start again.")
def put_inside(e, p): n = f'{D}/{os.path.basename(p)}'; e.sh(f'cp {shlex.quote(p)} {shlex.quote(n)} && chmod 755 {shlex.quote(n)}', check=True); return n
def meta(path):
    """sample rate and where the channel lies beside the middle"""
    try: j = json.load(open(path[:-5] + '.json'))
    except (OSError, ValueError): return 40e6, 0.
    return float(j.get('sample_rate', 40e6)), float(j.get('shift_hz', j['vtx_hz'] - j['centre_hz'] if 'vtx_hz' in j and 'centre_hz' in j else 0))
def piece(path, most):
    """the beginning of a file, as a temporary file"""
    t = tempfile.NamedTemporaryFile(prefix='g3sig', delete=False)
    with t, open(path, 'rb') as f: t.write(f.read(int(most) // 65536 * 65536 if os.path.getsize(path) > most else -1))
    return t.name
def convert(live, rec, kind):
    import livesignal; livesignal.numpy(live); t = tempfile.NamedTemporaryFile(prefix='g3sig', delete=False); t.close(); getattr(livesignal.converter(), kind)(rec, t.name, SECONDS); return t.name
class Running:
    """a program that runs in the goggles, and the pretend radio that keeps sending to it"""
    def __init__(self, live, cmd, file, real, rate=0):
        self.e, self.live, self.real, self.rate, self.next, self.told = live.emu, live, real, rate, time.time() + 8, 0; e = self.e; e.sh(f'rm -f {PIPE} {D}/speed {D}/rate; mkfifo {PIPE}', check=True); self.pids = []
        if rate: self.set(rate)
        self.main = self.go(cmd, 'log'); self.go(f'{D}/pace {file} {PIPE} {D}/speed' + (f' {D}/rate' if rate else ''), 'pace.log')
    def set(self, rate): self.rate = min(rate, self.real); self.e.sh(f'echo {self.rate:.0f} > {D}/rate')
    def look(self):
        """every few seconds: how fast it goes. Kookaburra leaves out what it can't do in time and says so, the others take their time"""
        if time.time() < self.next: return
        self.next = time.time() + 5; m = re.findall(r'(\d+) bursts, blocks (\d+) %.*?(\d+) bursts late.*idle (\d+) %', self.e.sh(f'tail -n 4 {D}/log')[1]) if self.rate else []
        if m: bad, idle = any(int(x[2]) or int(x[0]) and int(x[1]) < 98 for x in m), min(int(x[3]) for x in m); f = .75 if bad else 1.15 if idle > 30 else 1; f != 1 and self.set(max(self.real / 120, self.rate * f))
        t = self.e.sh(f'cat {D}/speed 2>/dev/null')[1].split(); x = self.real / max(1, float(t[0])) if t else 0
        if x and not (self.told / 1.5 < x < self.told * 1.5): self.told = x; print(f'[live] Speed: {x:.0f} times slower than real.' if x > 1.5 else '[live] Speed: real time.', flush=True)
    def go(self, cmd, log): p = self.e.sh(f'{cmd} >{D}/{log} 2>&1 </dev/null & echo $!', check=True).split()[-1]; self.pids.append(p); return p
    def alive(self): return not self.e.sh(f'[ -d /proc/{self.main} ]')[0]
    def last(self): return ' '.join(self.e.sh(f'tail -n 2 {D}/log')[1].split())[-250:]
    def close(self):
        try: self.e.sh(f'kill {" ".join(self.pids)}; rm -f /dev/g3/live {PIPE}')
        except (OSError, RuntimeError): pass
def picture(live, run, what):
    """H.265 that grows in the goggles: decoded by ffmpeg here, shown there. Stands in for the goggles' video chip."""
    from live import Trouble, video
    me, why = threading.current_thread(), []
    def feed(p):
        at = 0
        while live.thread is me and p.poll() is None:
            try:
                b = base64.b64decode(run.e.sh(f'tail -c +{at + 1} {D}/out.hevc 2>/dev/null | head -c 1000000 | base64')[1]); at += len(b)
                if b: p.stdin.write(b); p.stdin.flush()
                run.look()
                if not b and not run.alive(): why.append(run.last()); p.kill(); return
            except (OSError, RuntimeError, ValueError): return
            time.sleep(.3)
    try: video(live, ['-probesize', '6000', '-analyzeduration', '0', '-flags', 'low_delay', '-threads', '1', '-framerate', '60', '-f', 'hevc', '-i', '-'], what, feed)
    except Trouble as x: raise Trouble('The program in the goggles ended: ' + why[0]) if why else x
def begin(live, rest, kinds):
    from live import Trouble
    rec = rest.strip().strip('"'); rec = '' if rec.lower() in ('', 'test') else rec; e = live.emu
    if rec and not os.path.isfile(rec): raise Trouble(f'There is no file {rec}')
    if rec and not rec.lower().endswith(kinds): raise Trouble('That kind of recording is not known here. It can be: ' + ', '.join(kinds))
    e.sh(f'mkdir -p {D}; rm -f {D}/out.hevc', check=True); put(e, ours('pace'), 'pace'); return rec
def load(live, rec, name, most=None, conv=None):
    live.say('Loading the recording into the goggles.'); p = convert(live, rec, conv) if conv else piece(rec, most)
    try: return put(live.emu, p, name)
    finally: os.unlink(p)
def make(live, name, cmd):
    """the made-up signal, once for every start of the goggles"""
    e = live.emu
    if e.sh(f'[ -s {D}/{name} ]')[0]:
        live.say('Making a test signal in the goggles. This takes up to a minute.'); r, out = e.sh(cmd, 300)
        if r: raise RuntimeError('the test signal could not be made: ' + out[-200:])
    return f'{D}/{name}'

def hdzero(live, rest):
    from live import Trouble
    rec = begin(live, rest, ('.cs16', '.iqp')); e = live.emu; prog, whose = program(live, 'OpenOFDM', ('open_ofdm_view',), 'open_ofdm', True); own = rec.lower().endswith('.iqp')
    if own: f = load(live, rec, 'hdzero-rec.iqp', 60e6); opt = ''
    elif rec: fs, off = meta(rec); f = load(live, rec, 'hdzero-rec.cs16', fs * 4 * SECONDS); opt = f'--rate {fs:.0f} --offset {off:.0f} --band wide '
    else: put(e, ours('signal-hdzero'), 'signal-hdzero'); f = make(live, 'hdzero.cs16', f'cd {D} && ./signal-hdzero hdzero.new --hdz --mhz 5770 --centre 5770 --snr 28 --seconds 0.2 && mv hdzero.new.cs16 hdzero.cs16'); fs = 40e6; opt = '--rate 40000000 --band wide '
    said = f'{"The recording" if rec else "The test signal"} is decoded in the goggles by {whose}. Very slow: a new picture every few seconds. BACK closes the menu in front of it.'; live.say(said)
    # its replay begins a file again after a look at it, which its own format doesn't survive in a pipe: that is played from the file
    if own: fs = 0; e.sh(f'printf "while :; do {prog} --replay {f} --video0; sleep 1; done" > {D}/again.sh'); run = Running(live, f'sh {D}/again.sh', f, 0)
    else: run = Running(live, f'{prog} --replay {PIPE} {opt}--video0', f, 0 if own else fs * 4)
    try:
        while True:
            e.sh('printf "HDZero signal, decoded in the goggles, slow motion" > /dev/g3/live')
            for _ in range(8): live.wait(.5)
            if not run.alive(): raise Trouble('The program in the goggles ended: ' + run.last())
            if not own: run.look()
            if 'no tinkerglass session' in run.last(): live.say('HDZero needs a running Tinkerglass for its picture. After switching on that takes about a minute; without its zip in the folder mods it never comes.')
            else: live.say(said)
    finally: e.sh('pkill open_ofdm_view'); run.close()
def avatar(live, rest):
    rec = begin(live, rest, ('.iqp', '.cs16')); e = live.emu; prog, whose = program(live, 'Kookaburra', ('kooka-core',), 'kookaburra', False)
    if rec: f = load(live, rec, 'avatar-rec.iqp', 27e6 * 1.5 * SECONDS * 2, 'avatar' if rec.lower().endswith('.cs16') else None)
    else: put(e, ours('avatar.hevc'), 'avatar.hevc'); f = make(live, 'avatar.iqp', f"cd {D} && {prog} make avatar.new -m 2 -s 20 -f 501 -n 66 -r 4 -V avatar.hevc && tail -c +32753 avatar.new | head -c {576 * 32752} > avatar.cut && rm avatar.new && printf '\\032\\002' | dd of=avatar.cut bs=1 seek=12 conv=notrunc 2>/dev/null && mv avatar.cut avatar.iqp")      # 65 bursts and, as its first frame says, 538 lost samples: then its end fits its beginning
    live.say(f'{"The recording" if rec else "The test signal"} is decoded in the goggles by {whose}.')
    run = Running(live, f'KOOKA_DIR={D} {prog} live {PIPE} -p 0 -o {D}/out.hevc', f, 27e6 * 1.5, 27e6 * 1.5 / 60)      # what its live program can't do in time it leaves out, so the radio has to go as slowly as this processor
    try: picture(live, run, 'Avatar signal, decoded in the goggles, slow motion')
    finally: run.close()
def ascent(live, rest):
    rec = begin(live, rest, ('.fiq', '.cs16')); e = live.emu
    try: prog, whose = program(live, 'ascent-rx', ('ascent-rx',), 'fpvos', False)
    except Exception: prog, whose = put(e, ours('ascent-rx'), 'ascent-rx'), "the fpvOS mod's receiver code"
    if rec: f = load(live, rec, 'ascent-rec.fiq', 65536e3 * SECONDS * 2, 'ascent' if rec.lower().endswith('.cs16') else None)
    else: put(e, ours('ascent.hevc'), 'ascent.hevc'); put(e, ours('ascent-tx'), 'ascent-tx'); f = make(live, 'ascent.fiq', f'cd {D} && ./ascent-tx ascent.hevc ascent.new 25 && mv ascent.new ascent.fiq')
    live.say(f'{"The recording" if rec else "The test signal"} is decoded in the goggles by {whose}, in slow motion.')
    run = Running(live, f'{prog} {PIPE} {D}/out.hevc', f, 65536e3)
    try: picture(live, run, 'Ascent signal, decoded in the goggles, slow motion')
    finally: run.close()
AIR = '/dev/g3/radio'
def on_air(live, rest, card):
    from live import Trouble
    e = live.emu; rec = begin(live, rest, ('.iq', '.fiq1', '.cs16')) if rest.strip() or card else ''; pid = ''
    if not rec and not card: raise Trouble('Which recording? live radio FILE')
    if e.sh(f'[ -f {AIR}/state ]')[0]: raise Trouble('These goggles have no pretend radio. Only Goggles 3 has one, from Update 7 on.')
    if rec:
        f = load(live, rec, 'air.iq', 120e6, 'radio' if rec.lower().endswith('.cs16') else None); mhz = struct.unpack('<I', base64.b64decode(e.sh(f'tail -c +13 {f} | head -c 4 | base64')[1]))[0] or 5745
    else: put(e, ours('openipc.hevc'), 'openipc.hevc'); p = put(e, ours('openipc-tx'), 'openipc-tx'); f = f'{D}/openipc'; mhz = 5745; e.sh(f'rm -f {f}; mkfifo {f}', check=True); pid = e.sh(f'{p} {D}/openipc.hevc {f} >{D}/tx.log 2>&1 </dev/null & echo $!', check=True)[1].split()[-1]
    try:
        e.sh(f'echo "{mhz} {f}" > {AIR}/.n && mv {AIR}/.n {AIR}/signal', check=True); was = told = ''; what = 'The recording' if rec else 'A made-up OpenIPC signal'; how = 'Open Falcon in the menu: More, Falcon.' if card else 'Open a mod that receives with the goggles\' own radio.'
        live.say(f'{what} is on the air of the pretend radio, {mhz} MHz{", channel 149" if mhz == 5745 else ""}. {how} The first picture takes about half a minute, then it goes in slow motion.')
        while True:
            for _ in range(6): live.wait(.5)
            now = e.sh(f'cat {AIR}/state')[1].strip(); x = e.sh(f'cat {AIR}/speed 2>/dev/null')[1].strip(); now = now.split(', gain')[0]
            if now != was: was = now; print(f'[radio] {now}', flush=True)
            if 'MHz' in now and x and x != '0' and not (told and float(told) / 1.5 < float(x) < float(told) * 1.5): told = x; print(f'[radio] {x} times slower than real.', flush=True)
    finally:
        try: e.sh(f'rm -f {AIR}/signal {AIR}/speed; ' + (f'kill {pid}' if pid else ''))
        except (OSError, RuntimeError): pass
def openipc(live, rest): on_air(live, rest, True)
def moonlight(live, rest):
    """the VTX of src/moonlight.h. Binding needs real radio waves, so the goggles get a VTX that is bound already, unless they have one"""
    from live import Trouble
    e = live.emu; begin(live, '', ()); d = '/data/tinkerglass/data/avatar'
    if e.sh(f'[ -f {AIR}/state ]')[0]: raise Trouble('These goggles have no pretend radio. Only Goggles 3 has one, and the Moonlight VTX comes with Update 12.')
    if not e.slow: live.say('For this one put  slow = yes  into settings.txt and start again. Without it the picture often never comes: the mod gives up waiting.')
    if e.sh(f'[ -s {D}/moonlight ]')[0]: live.say('Making the signal in the goggles. This takes up to a minute.'); t = put(e, ours('moonlight-tx'), 'moonlight-tx'); v = put(e, ours('moonlight.hevc'), 'moonlight.hevc'); e.sh(f'{t} {v} 56 56 > {D}/.m 2>{D}/tx.log && mv {D}/.m {D}/moonlight', 300, check=True)
    e.sh(f'mkdir -p {d}; [ -s {d}/bound ] || {{ echo 1902fa05 > {d}/bound; echo size=720 > {d}/vtx-1902fa05.conf; }}; echo "5839 {D}/moonlight" > {AIR}/.n && mv {AIR}/.n {AIR}/signal', check=True); was = ''
    try:
        live.say('A made-up Moonlight VTX is switched on, 5839 MHz. Open open-avatar in the menu: More, open-avatar, Start. The picture takes about a minute, then it goes in slow motion.')
        while True:
            for _ in range(6): live.wait(.5)
            now = e.sh(f'cat {AIR}/state')[1].strip(); key = re.sub(r', [\d.]+ bursts/s', '', now)
            if key != was: was = key; print(f'[radio] {now}', flush=True)
    finally:
        try: e.sh(f'rm -f {AIR}/signal')
        except (OSError, RuntimeError): pass
def radio(live, rest): on_air(live, rest, False)
