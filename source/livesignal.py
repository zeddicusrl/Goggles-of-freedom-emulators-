"""live = signal: the raw analog signal goes into the goggles and is decoded there by the goggles' own Analog mod, not by the PC.
The pretend processor is much slower than the real one, so it comes in pieces: about a second is recorded, then shown in slow motion while nothing new is heard.
  signal 5732                 pieces from the adapter, with Open58's kp_live (Open58 itself must be closed: one program at a time can have the adapter)
  signal 5732 C:\\Open58       the same, if the Open58 folder is not found by itself
  signal drone.cs16           a recording made with Open58, over and over
Needs Tinkerglass with its Analog mod in the folder mods, and numpy (fetched the first time, only into this folder). Receives only. SPDX: MIT"""
import glob, os, re, shutil, struct, subprocess, sys, tempfile, time
WINDOWS = os.name == 'nt'; MAC = sys.platform == 'darwin' or bool(os.environ.get('G3_AS_MAC')); SLOWER = 8
def folder(hint):
    names = ('build/windows/kp_live.exe', 'kp_live.exe') if WINDOWS else ('build/desktop/kp_live', 'kp_live'); top = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); home = os.path.expanduser('~')
    for d in [hint] if hint else [os.path.dirname(top), top, *(os.path.join(home, x) for x in ('Downloads', 'Desktop', 'Documents', ''))]:
        for pat in ('',) if hint else ('*pen58*', '*pen58*/*pen58*'):
            for q in sorted(glob.glob(os.path.join(glob.escape(d), pat)), reverse=True):
                for n in names:
                    if os.path.isfile(os.path.join(q, n)): return os.path.abspath(os.path.join(q, n))
def numpy(live):
    try: import numpy; return
    except ImportError: pass
    from live import Trouble
    if not WINDOWS and not (MAC and sys.prefix != sys.base_prefix): raise Trouble('This needs numpy: sudo apt install python3-numpy')
    live.say('Fetching numpy (about 15 MB) into this folder, once.'); r = subprocess.run([sys.executable, '-I', '-m', 'pip', 'install', '--quiet', '--only-binary', ':all:', 'numpy'], capture_output=True, text=True)
    import importlib; importlib.invalidate_caches()
    try: import numpy
    except ImportError: raise Trouble('numpy could not be fetched: ' + (r.stderr.strip().splitlines() or ['no reason given'])[-1][:200])
def converter():
    h = os.path.dirname(os.path.abspath(__file__))
    for d in (os.path.join(h, 'tools'), h):
        if os.path.isfile(os.path.join(d, 'iqconv.py')) and d not in sys.path: sys.path.insert(0, d)
    import iqconv; return iqconv
def pieces(live, iqp):
    """one recording, as fast as the mod's decoder in there can follow"""
    f = open(iqp, 'rb').read(); size = 16 + 8192; n = len(f) // size; k = 24; t0 = time.time()
    for i in range(0, n, k): live.raw(f[i * size:(i + k) * size]); w = t0 + (i + k) * 8192 / 15.36e6 * SLOWER - time.time(); live.wait(max(0, w))
def run(live, rest):
    from live import Trouble
    m = re.match(r'(\d{4})(?:\s*mhz)?\b\s*(.*)$', rest, re.I); mhz, rest = (int(m[1]), m[2]) if m else (0, rest); rest = rest.strip().strip('"'); rec = rest if rest.lower().endswith('.cs16') else None
    if rec and not os.path.isfile(rec): raise Trouble(f'There is no file {rec}')
    if not rec and not mhz: raise Trouble('Say which frequency:  live signal 5732   (that is R3), or give a recording:  live signal drone.cs16')
    if not rec and not 5470 <= mhz <= 5970: raise Trouble(f'{mhz} MHz is not a frequency of analog video.')
    kp = None if rec else folder(rest)
    if not rec and not kp: raise Trouble('Open58 was not found. Add its folder:  live signal %d C:\\path\\to\\Open58' % mhz)
    numpy(live); conv = converter(); e = live.emu; r, out = e.sh('ls /vendor/tinkerglass/current/mods/analog/bin/analog_view /data/tinkerglass/current/mods/analog/bin/analog_view 2>/dev/null; true'); prog = out.split()[0] if out.split() else None
    if not prog: raise Trouble("The goggles have no Analog mod. Put Tinkerglass's zip into the folder mods and start again.")
    d = tempfile.mkdtemp(prefix='g3live'); live.say(('The recording' if rec else f'{mhz} MHz') + f' is decoded by the Analog mod in the goggles, {SLOWER} times slower than real.'); live.text('Raw signal, decoded in the goggles, slow motion')
    pid = None
    try:
        if rec: conv.analog(rec, os.path.join(d, 'a.iqp'), 3)
        while True:
            live.check(); p = os.path.join(d, 'a')
            if not rec:
                for x in ('.json', '.cs16'): os.path.exists(p + x) and os.unlink(p + x)
                c = subprocess.Popen([kp, '--watch', str(mhz), '--kind', 'analog', '--auto-usb3', '--record', '1', p], stdout=subprocess.DEVNULL, stderr=open(p + '.log', 'w'), stdin=subprocess.DEVNULL); live.child = c
                try: c.wait(30)
                except subprocess.TimeoutExpired: c.kill()
                live.child = None; live.check()
                if not os.path.isfile(p + '.json'): t = [l for l in open(p + '.log', errors='replace').read().splitlines() if l and not l.startswith('{')]; raise Trouble('Nothing was recorded. Is Open58 closed and the adapter plugged in? ' + (t[-1][:200] if t else ''))
                conv.analog(p + '.cs16', p + '.iqp')
            if not pid or e.sh(f'[ -d /proc/{pid} ]')[0]:
                e.sh(f'[ -p /tmp/live.iqp ] || mkfifo /tmp/live.iqp'); pid = e.sh(f'{prog} -w -r /tmp/live.iqp >/tmp/live-decoder.log 2>&1 & echo $!', check=True).split()[-1]
            pieces(live, p + '.iqp')
    finally:
        try: pid and e.sh(f'kill {pid}')
        except (OSError, RuntimeError): pass
        shutil.rmtree(d, True)
