"""Makes the emulator's disks with nothing but Python, the first time. SPDX: MIT
The folder parts holds what we may give out. Linux itself comes from Ubuntu's own servers and is checked: the arm64 kernel and four of its modules (GPL-2.0)."""
import gzip, hashlib, lzma, os, shutil, subprocess, sys, tarfile, urllib.request
import cpio
HERE = os.path.dirname(os.path.abspath(__file__)); DL = os.path.join(HERE, 'downloads'); D = os.path.join(HERE, 'disks'); PARTS = os.path.join(HERE, 'parts')
V = '6.8.0-166'; T = f'{V}-generic_{V}.166_arm64.deb'; U = ('https://ports.ubuntu.com/ubuntu-ports/pool/main/l/linux/', 'http://snapshot.ubuntu.com/ubuntu/20261229T000000Z/pool/main/l/linux/')      # the first drops old versions, the second keeps them
FILES = {'image': (f'linux-image-unsigned-{T}', 'a2555fb0fb40377bb0335f7acb283c74cfc5f2a3270747d3b5c7554ed02cd829'), 'modules': (f'linux-modules-{T}', 'e5d6ee18f8bb4c84623c274c9c60b771704983e01865d7e58382a86b1f5d38f3')}
MODULES = ('virtio_dma_buf', 'virtio-gpu', 'virtio_input', 'nls_iso8859-1')
def sha(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        while b := f.read(1 << 20): h.update(b)
    return h.hexdigest()
def get(name, want):
    p = os.path.join(DL, name)
    if os.path.exists(p):
        if sha(p) == want: return p
        os.unlink(p)
    for u in U:
        try:
            print(f'Downloading {name}'); q = p + '.part'
            with urllib.request.urlopen(urllib.request.Request(u + name, headers={'User-Agent': 'goggles-emulator-setup'}), timeout=60) as r, open(q, 'wb') as f:
                total = int(r.headers.get('Content-Length') or 0); n = 0
                while b := r.read(1 << 18): f.write(b); n += len(b); print(f'\r  {n >> 20} of {total >> 20} MB ', end='', flush=True)
            print()
            if sha(q) == want: os.replace(q, p); return p
            print('  not the file expected'); os.unlink(q)
        except OSError as x: print(f'  did not work: {x}')
        if shutil.which('curl') and sys.platform != 'win32':          # some Pythons on a Mac come without certificates; curl has the system's
            if subprocess.run(['curl', '-fL', '--retry', '3', *([]), '-o', q, u + name]).returncode == 0 and sha(q) == want: os.replace(q, p); return p
    sys.exit(f'\nCould not download {name}. Check the internet connection and start again.')
def deb(p):
    """the files inside a .deb"""
    f = open(p, 'rb'); f.seek(8)
    while h := f.read(60):
        n = int(h[48:58])
        if h[:16].startswith(b'data.tar'): return tarfile.open(fileobj=f, mode='r|*')
        f.seek(n + n % 2, 1)
    sys.exit('A download is not what it should be.')
def unpack(a, b):
    with lzma.open(a) as f, open(b, 'wb') as g:
        while d := f.read(1 << 20):
            if d.count(0) == len(d): g.seek(len(d), 1)
            else: g.write(d)
        g.truncate(f.tell())
def main():
    ready = os.path.join(D, 'ready'); now = open(os.path.join(HERE, 'UPDATE')).read().strip()
    if os.path.exists(ready) and open(ready).read() == now: return
    if shutil.disk_usage(HERE).free < 2 << 30: sys.exit('This drive needs 2 GB of free space.')
    os.makedirs(DL, exist_ok=True); os.makedirs(D, exist_ok=True); print('First start: about 100 MB to download, once.'); got = {k: get(*v) for k, v in FILES.items()}; print('Making the disks')
    t = deb(got['image'])
    for i in t:
        if i.name.startswith('./boot/vmlinuz'): b = t.extractfile(i).read(); break
    else: sys.exit('No kernel in the download.')
    with open(os.path.join(D, 'kernel'), 'wb') as f: f.write(gzip.decompress(b))
    t = deb(got['modules']); m = {}
    for i in t:
        n = os.path.basename(i.name).removesuffix('.ko.zst')
        if n in MODULES and i.isfile(): m[n] = t.extractfile(i).read()
        if len(m) == len(MODULES): break
    else: sys.exit('A module is missing from the download.')
    mods = b''.join(cpio.entry(f'lib/modules/{n}.ko.zst', 0o100644, m[n], 9000 + k) for k, n in enumerate(MODULES)) + cpio.entry('lib/modules/order', 0o100644, ''.join(f'{n}.ko.zst\n' for n in MODULES).encode(), 9100) + cpio.END
    unpack(os.path.join(PARTS, 'sd.img.xz'), os.path.join(D, 'sd.img'))
    for n in os.listdir(PARTS):
        if not os.path.isdir(os.path.join(PARTS, n)): continue
        os.makedirs(os.path.join(D, n), exist_ok=True); unpack(os.path.join(PARTS, n, 'app.img.xz'), os.path.join(D, n, 'app.img'))
        with lzma.open(os.path.join(PARTS, n, 'base.cpio.xz')) as f, open(os.path.join(D, n, 'start.cpio'), 'wb') as g: g.write(f.read() + mods)
    with open(ready, 'w') as f: f.write(now)
    shutil.rmtree(DL, True); print('Done.')
if __name__ == '__main__': main()
