"""For whoever changes the emulator: after build.sh and KEEP=1 sh setup.sh on Linux, writes disks.pack (our part of the disks) and parts.json (where g3setup.py puts the files of others). usage: tools/mkpack.py   SPDX: MIT"""
import hashlib, json, lzma, os, re, subprocess
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(H); B = 4096
def dbg(cmd, img): return subprocess.run(['debugfs', '-R', cmd, img], capture_output=True, text=True).stdout
def extents(path, img):
    """[(file block, disk block, count)]"""
    t = dbg(f'stat {path}', img); size = int(re.search(r'Size: (\d+)', t)[1]); out = []
    for a, b, c, d in re.findall(r'\((\d+)(?:-(\d+))?\):(\d+)(?:-(\d+))?', t.split('EXTENTS:')[1]): out.append((int(a), int(c), int(b or a) - int(a) + 1))
    return size, out
def sha(b): return hashlib.sha256(b).hexdigest()
setup = open('setup.sh').read(); V = re.search(r'\bV=(\S+);', setup)[1]; N = f'generic_{V}.166_arm64.deb'; U = ['https://ports.ubuntu.com/ubuntu-ports/pool/main/l/linux/', 'http://snapshot.ubuntu.com/ubuntu/20261229T000000Z/pool/main/l/linux/']
V2 = open('MODEL').read().strip() == 'v2'; AT = 0 if V2 else 1 << 20      # where the file system starts in Google's image
sums = dict(re.findall(r'get \$(\w+) (\w{64})', open('v2/setup.sh').read() if V2 else setup)); A = 'armeabi-v7a-23_r06.zip' if V2 else 'arm64-v8a-28_r02.zip'; ABI = 'armeabi-v7a' if V2 else 'arm64-v8a'; I = f'linux-image-unsigned-{V}-{N}'; M = f'linux-modules-{V}-{N}'
P = {'downloads': {'android': dict(name=A, sha256=sums['A'], member=ABI + '/system.img', urls=['https://dl.google.com/android/repository/sys-img/android/' + A]),
                   'kernel': dict(name=I, sha256=sums['I'], urls=[u + I for u in U]), 'modules': dict(name=M, sha256=sums['M'], urls=[u + M for u in U])}, 'parts': [], 'disks': []}
img = 'disks/system.img'; sysb = bytearray(open(img, 'rb').read()); G = f'tmp/{ABI}/system.img'; g = open(G, 'rb')
debs = {'modules': open('downloads/' + M, 'rb').read()}
if not V2:      # small modules out of a 123 MB package: only their bytes
    X = f'linux-modules-extra-{V}-{N}'; R = [(r'PC="curl -r (\d+)-(\d+)', 'usbip', f'usbip-modules-{V}.part', 'P')]
    if open('MODEL').read().strip() == 'g3': R += [(r'BR="curl -r (\d+)-(\d+)', 'btuart', f'bluetooth-uart-{V}.part', 'BU'), (r'KR="curl -r (\d+)-(\d+)', 'bt', f'bluetooth-{V}.part', 'BK')]
    for rx, k, q, v in R: m = re.search(rx, setup); P['downloads'][k] = dict(name=q, sha256=sums[v], range=[int(m[1]), int(m[2])], urls=[u + X for u in U]); debs[k] = open('downloads/' + q, 'rb').read()
def part(name, src, where):
    """where(file offset, length) -> offset in the source, or None for a hole there"""
    size, ex = extents(name, img); pieces, check, at = [], [], 0; whole = b''
    for fb, db, n in sorted(ex):
        if fb * B > at: check.append((-1, fb * B - at)); whole += bytes(fb * B - at)
        n = min(n * B, size - fb * B); check.append((db * B, n)); whole += bytes(sysb[db * B:db * B + n]); at = fb * B + n
        for k in range(0, n, B):
            c = min(B, n - k); s = where(fb * B + k, c)
            if s is None: assert not any(sysb[db * B + k:db * B + k + c]); continue
            if pieces and pieces[-1][0] + pieces[-1][1] == s and pieces[-1][2] + pieces[-1][1] == db * B + k: pieces[-1][1] += c
            else: pieces.append([s, c, db * B + k])
        sysb[db * B:db * B + n] = bytes(n)
    assert len(whole) == size, name; P['parts'].append({'name': name, 'from': src, 'pieces': pieces, 'check': check, 'sha256': sha(whole)})
own = {os.path.basename(f) for f in os.listdir('bin')} | {'runcon'}
# FPV Goggles V2: exactly the files that v2/setup.sh takes out of Google's image
from_google = set(re.search(r'for f in (bin/linker .*?); do', open('v2/setup.sh').read())[1].split()) if V2 else None
for d in ('bin', 'lib', 'usr/share/zoneinfo') if V2 else ('bin', 'lib64'):
    for f in sorted(os.listdir(f'tmp/root/system/{d}')):
        p = f'tmp/root/system/{d}/{f}'
        if os.path.islink(p) or (f'{d}/{f}' not in from_google if V2 else f in own): continue
        _, ex = extents(('' if V2 else '/system') + f'/{d}/{f}', G + (f'?offset={AT}' if AT else ''))
        def where(o, n, ex=ex):
            for a, b, c in ex:
                if a <= o // B < a + c: return AT + (b + o // B - a) * B
        part(f'/system/{d}/{f}', 'android', where)
for f in sorted(os.listdir('tmp/root/system/lib/modules')):
    if f.endswith('.zst'): b = open(f'tmp/root/system/lib/modules/{f}', 'rb').read(); k = [k for k in debs if b in debs[k]][0]; s = debs[k].index(b); assert debs[k].count(b) == 1; part(f'/system/lib/modules/{f}', k, lambda o, n, s=s: s + o)
kd = open('downloads/' + I, 'rb').read(); k = open([f'tmp/k/boot/{x}' for x in os.listdir('tmp/k/boot') if x.startswith('vmlinuz')][0], 'rb').read(); P['kernel'] = {'from': 'kernel', 'at': kd.index(k), 'size': len(k)}
c = lzma.LZMACompressor(preset=9); out = open('disks.pack', 'wb'); tot = 0
for d in ('system', 'vendor', 'data', 'cache', 'blackbox'):
    b = sysb if d == 'system' else open(f'disks/{d}.img', 'rb').read(); bl = []
    for o in range(0, len(b), B):
        x = b[o:o + B]
        if x.count(0) == B: continue
        if bl and bl[-1][0] + bl[-1][1] == o: bl[-1][1] += B
        else: bl.append([o, B])
        out.write(c.compress(bytes(x))); tot += B
    P['disks'].append([d, len(b), bl])
out.write(c.flush()); out.close(); P['id'] = sha(json.dumps(P).encode())[:16]; json.dump(P, open('parts.json', 'w'), separators=(',', ':'))
print(f'{len(P["parts"])} files of others, {sum(sum(p[1] for p in x["pieces"]) for x in P["parts"])} bytes; our part {tot} bytes, packed {os.path.getsize("disks.pack")}; parts.json {os.path.getsize("parts.json")}')
