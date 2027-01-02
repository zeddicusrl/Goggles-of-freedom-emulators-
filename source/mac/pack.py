"""Makes the Mac zip out of the Windows zip of the same version: the disks inside are the same, byte for byte. Only what starts them differs. SPDX: MIT
usage: python3 mac/pack.py "../Goggles 3/Goggles 3 Emulator - Windows - Update 7.zip" [OUT_FOLDER]     works for every model"""
import io, os, re, sys, zipfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); B = os.path.join(H, 'brand-goggles'); src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(H, 'out')
name = os.path.basename(src); title, up = re.fullmatch(r'(.+) Emulator - Windows - Update (\d+)\.zip', name).groups(); z = zipfile.ZipFile(src); top = z.namelist()[0].split('/')[0]; new = top.replace('-windows', '-mac')
brand = 'Ascent' in title or 'HDZero' in title; has = {n[len(top) + 1:] for n in z.namelist()}
rd = lambda *p: open(os.path.join(H, *p), encoding='utf-8').read()
def swap(t, *prs):
    """each must be there, so that a changed text is noticed"""
    for a, b in prs:
        if a not in t: sys.exit(f'{name}: not in the text any more: {a[:90]}')
        t = t.replace(a, b)
    return t
def soft(t, *prs):
    for a, b in prs: t = t.replace(a, b)
    return t
START = '''START
1. Unzip the whole folder (double-click the zip). It needs @GB@ GB of free space.
2. Open Terminal (Command+Space, type Terminal). Type  bash  and a space, drag the file @FILE@ from the
   folder into the Terminal window, press Enter. If the Mac asks whether Terminal may open the folder: allow it.
   A double-click on @FILE@ works too, once macOS allows it: it blocks downloaded files that are not from
   the App Store. System Settings, Privacy & Security, at the bottom: Open Anyway.
3. The first start needs Homebrew (https://brew.sh). It installs QEMU with it, after asking you, and downloads
   about @MB@ MB from @FROM@.
4. A window with the pretend goggles opens. Too small or too big: menu View, Zoom To Fit, then drag its corner.


WHAT TO EXPECT ON A MAC
NEW. It started on GitHub's own Macs (M1, macOS 15 and 26), with its window and a picture, in the slow mode.
Not tried on a Mac yet: @FASTTOO@clicking, mods and live video. Please tell us what happens, good or bad.
@SPEED@
If it stops or looks wrong: copy the text in the Terminal window, and send it with the files
console.*.log and fast-mode-*.txt (if there is one) from the folder @LOG@
'''
FAST = '''- Apple chip (M1 or newer), macOS 15 or newer: the goggles' programs run on the Mac's own processor. Naco tried
  that with Goggles 2 Update 4, which started in 3 seconds. If it doesn't work, the emulator switches to the
  slow mode by itself and says so. To choose the slow mode yourself:  mac = careful  in settings.txt.
  The fast mode is faster than the goggles, so it says nothing about how fast a mod runs on real ones.
- Older macOS, or an Intel Mac: the slow mode, as on Windows and Linux.'''
SLOW = '''- It runs in the slow mode on every Mac, as on Windows and Linux: these goggles' programs are 32-bit, and Apple's
  chips can't run those themselves.'''
fast = 'V2' not in title and 'HDZero' not in title; HZ = 'HDZero' in title; files = {'HDZero Goggle': 'goggle', 'HDZero Goggle 2': 'goggle2', 'HDZero BoxPro': 'boxpro'} if HZ else {'': 'ascent' if brand else ''}
first = 'START HDZero Goggle.command' if HZ else 'START.command'
start = swap(START, ('@FILE@', first), ('@GB@', '2' if brand else '4'), ('@MB@', '100' if brand else '350' if 'V2' in title else '530'), ('@FROM@', 'Ubuntu' if brand else 'Google and Ubuntu'), ('@FASTTOO@', 'the fast mode, ' if fast else ''), ('@SPEED@', FAST if fast else SLOW), ('@LOG@', 'my-goggles' + ('/goggle' if HZ else '/ascent' if brand else '')))
if 'Integra' in title: start = swap(start, ("NEW. It started on GitHub's own Macs (M1, macOS 15 and 26), with its window and a picture, in the slow mode.\nNot tried on a Mac yet: the fast mode, clicking, mods and live video.", "NEW, and this one has not been tried on a Mac at all. Our Goggles 2 emulator, which it is made from, started on\nGitHub's own Macs (M1, macOS 15 and 26) in the slow mode."))
if HZ: start = start.replace('4. A window', '   There is one START file each for HDZero Goggle, Goggle 2 and BoxPro.\n4. A window')
def readme(t):
    t = t.replace('\r\n', '\n')
    if brand:
        a, b = t.index('START\n'), t.index('YOUR OWN PICTURE'); keys = t[a:b].split('Later starts take about 10 to 20 seconds.\n')[1]; t = t[:a] + start + '\nBUTTONS\n' + keys + t[b:]
        t = swap(t, ('The Windows version has not been tried on a real Windows PC yet.', 'The Mac version has only been started on GitHub\'s own Macs so far.'))
    else:
        t = re.sub(r'START\n1\. .*?\n\n\n', lambda m: start + '\n\n', t, count=1, flags=re.S); t = swap(t, ('FOR WINDOWS', 'FOR MAC'), ('Ctrl+Alt+G gives', 'Control+Option+G gives')).replace('NOT TRIED ON A REAL WINDOWS PC YET. Please say if something goes wrong.\n', '')
        if 'WHAT TO EXPECT ON A MAC' not in t: sys.exit('README: START not found')
    t = re.sub(r'From an HDMI capture device or any other app:.*?to stop\.\n', 'From an HDMI capture device: needs ffmpeg (brew install ffmpeg), then type  live camera NAME  in the Terminal window.\nlive screen  shows the whole screen,  live off  stops. Showing one single window does not work on a Mac yet.\n', t, flags=re.S)
    t = re.sub(r'AS A USB DEVICE \(.*?\n\n\n', '', t, flags=re.S)      # no USB/IP program for Macs that we know of
    t = re.sub(r'BLUETOOTH CONTROLLERS \(new in Update 13, NOT TRIED ON REAL WINDOWS YET\)', 'BLUETOOTH CONTROLLERS (new in Update 13, not tried on a Mac yet)', t); t = re.sub(r'Connect a real controller to this PC.*?Without one they move by themselves\.\n', 'They move by themselves. A real controller cannot move them on a Mac yet, only on Windows and Linux.\n', t, flags=re.S); t = re.sub(r'An Xbox controller should fit.*?another order\.\n', '', t, flags=re.S)
    t = re.sub(r'\bOf HDZero, the flight data that Open58 draws on top is missing;.*?\(not tried\)\.', 'Of HDZero, the flight data that Open58 draws on top is missing.', t, flags=re.S)
    return soft(t, ('winget install Gyan.FFmpeg', 'brew install ffmpeg'), ('Open58-Web.bat', 'Open58'), ('black window', 'Terminal window'), ('The black\nwindow', 'The Terminal\nwindow'), ('BLACK WINDOW', 'TERMINAL WINDOW'), ('that this PC already', 'that this Mac already'), ('the PC ', 'the Mac '), ('instead of the PC', 'instead of the Mac'), ('Not yet tried on real Windows.', 'Not yet tried on a Mac.'), ('with Notepad', 'with TextEdit'), ('source\\src\\','source/src/'), ('emulator\\signals\\', 'emulator/signals/'), ('emulator\\', 'emulator/'), ('source\\v2\\', 'source/v2/'), ('a capture device, a window or a video', 'a capture device, the screen or a video'), ('Everything is several times slower than on real goggles.', 'In the slow mode everything is several times slower than on real goggles.'))
def settings(t):
    t = t.replace('\r\n', '\n'); t = re.sub(r'#   window NAME .*\n', '', t).replace('live window OBS', 'live screen')
    t = re.sub(r'# yes: the pretend goggles can be plugged.*?\nusb = no\n\n', '', t, flags=re.S)
    t = re.sub(r'# pc: a game controller on.*?\ncontroller = pc\n\n', '', t, flags=re.S)
    if fast: t += '\n# careful: the slow mode, a pretend processor as on Windows and Linux, if the Mac\'s own processor makes trouble\n# fast: the Mac\'s own processor (Apple chips only)\nmac = fast\n'
    return t
CODE = {f: (B, f) for f in ('emu.py', 'live.py')} | {f: (B, 'pkg', f) for f in ('run.py', 'disks.py')} | {'cpio.py': (B, 'cpio.py')} if brand else {f: (H, f) for f in ('g3emu.py', 'obsview.py', 'usbcable.py', 'live.py', 'hostdecode.py', 'livesignal.py', 'livedigital.py', 'videochip.py', 'g3setup.py', 'g3install.py')} | {'iqconv.py': (H, 'tools', 'iqconv.py')}
if title == 'Goggles 3': CODE['controller.py'] = (H, 'controller.py')
os.makedirs(out, exist_ok=True); dst = os.path.join(out, f'{title} Emulator - Mac - Update {up}.zip')
if os.path.exists(dst): sys.exit(f'exists already: {dst}')
o = zipfile.ZipFile(dst, 'w', zipfile.ZIP_DEFLATED, compresslevel=9); when = max(i.date_time for i in z.infolist())
def put(n, b, mode=0o644):
    i = zipfile.ZipInfo(f'{new}/{n}', when); i.create_system = 3; i.external_attr = (0o100000 | mode) << 16; i.compress_type = zipfile.ZIP_STORED if n.endswith(('.pack', '.xz')) else zipfile.ZIP_DEFLATED; o.writestr(i, b.encode() if isinstance(b, str) else b)
for w, model in files.items():
    put(f'START {w}.command' if w else 'START.command', swap(rd('mac', 'START.command'), ('@TITLE@', w or title), ('@U@', up), ('@RUN@', 'run' if brand else 'start'), ('@MODELARG@', model + ' ' if model else '')), 0o755)
for n in sorted(has):
    if not n or n.endswith(('/', '.bat', '.cmd')) or n == 'emulator/windows.py': continue
    b = z.read(f'{top}/{n}'); f = n.rsplit('/', 1)[-1]
    if n in ('emulator/native/display_probe.py','emulator/native/flight.py','emulator/native/fpv.py',
             'emulator/native/tg_link.py','emulator/native/build_tg_camera.sh','emulator/native/FLIGHT.md') and title in ('Goggles 2', 'Goggles 3'): continue
    if n.startswith('emulator/') and n.count('/') == 1 and f in CODE: continue
    if n == 'README.txt':
        b = readme(b.decode())
        if title in ('Goggles 2', 'Goggles 3'):
            b += ('\nFor source-rate playback use live file-rate PATH (960x540).\n'
                  'For optional native IQ decoders, see emulator/native/README.md and CS16.md.\n'
                  'Run their build commands from the emulator folder.\n')
    elif n == 'settings.txt': b = settings(b.decode())
    elif f.endswith('.txt') and n.startswith(('mods/', 'files/', 'sd-card/')): b = b.replace(b'\r\n', b'\n')
    put(n, b, 0o755 if z.getinfo(f'{top}/{n}').external_attr >> 16 & 0o111 or n.endswith('.sh') else 0o644)
for f, p in CODE.items(): put(f'emulator/{f}', open(os.path.join(*p), 'rb').read())
if not brand: put('emulator/start.py', rd('win', 'windows.py').replace('What START.bat runs', 'What START.command runs'))
if title in ('Goggles 2', 'Goggles 3'):
    # Only ship reproducible sources, never local builds or dependency checkouts.
    for folder, names in {
        'native': 'build_tg_camera.sh fpv.py fpvbench.py flight.py tg_link.py FLIGHT.md flightbench.py camerabench.py channel.h iqp.h channelbench.py display_probe.py guestbench.py TESTING.md README.md CS16.md CMakeLists.txt iq.cpp iqbench.py send_iq.py avatar.sh build.sh picture.sh picture.c stream.cpp streambench.py bench.py',
        'src/signals': 'ascent-rx.c ascent-tx.c ar8030_burst_test_data.c',
        'tests': 'flight_test.py channel.py direct_picture.py native_replay.py receiver.py stream_recovery.py display_modes.py',
    }.items():
        for f in names.split():
            put(f'emulator/{folder}/{f}', rd(folder, f))
o.close(); print(dst, os.path.getsize(dst))
