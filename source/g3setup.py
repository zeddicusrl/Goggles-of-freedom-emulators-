"""Makes the emulator's disks, with nothing but Python. Used by START.bat on Windows and START.command on a Mac; works on Linux too (setup.sh does the same with Linux's tools). SPDX: MIT
disks.pack holds our own part of the disks. What belongs to others is downloaded from its makers, checked, and put into the places that parts.json names:
  from Google: some files of an Android system image, 9 for arm64 or, for the FPV Goggles V2, 6 for 32-bit ARM (terms: https://developer.android.com/studio/terms)     from Ubuntu: the arm64 kernel and some of its modules (GPL-2.0)"""
import gzip, hashlib, json, lzma, os, shutil, struct, subprocess, sys, urllib.request, zipfile
HERE = os.path.dirname(os.path.abspath(__file__)); DL = os.path.join(HERE, 'downloads'); D = os.path.join(HERE, 'disks')
def sha(p):
    h = hashlib.sha256(); n = 0
    with open(p, 'rb') as f:
        while b := f.read(1 << 20): h.update(b)
    return h.hexdigest()
def get(name, want, urls, range=None):
    p = os.path.join(DL, name)
    if os.path.exists(p):
        if sha(p) == want: return p
        os.unlink(p)
    for u in urls:
        try:
            print(f'Downloading {name}'); q = p + '.part'
            with urllib.request.urlopen(urllib.request.Request(u, headers={'User-Agent': 'g3-emulator-setup', **({'Range': f'bytes={range[0]}-{range[1]}'} if range else {})}), timeout=60) as r, open(q, 'wb') as f:
                if range and r.status != 206: raise OSError('this server only sends the whole file')
                total = int(r.headers.get('Content-Length') or 0); n = 0
                while b := r.read(1 << 18): f.write(b); n += len(b); print(f'\r  {n >> 20} of {total >> 20} MB ', end='', flush=True)
            print()
            if sha(q) == want: os.replace(q, p); return p
            print('  not the file expected'); os.unlink(q)
        except OSError as x: print(f'  did not work: {x}')
        if shutil.which('curl') and sys.platform != 'win32':          # some Pythons on a Mac come without certificates; curl has the system's
            if subprocess.run(['curl', '-fL', '--retry', '3', *(['-r', f'{range[0]}-{range[1]}'] if range else []), '-o', q, u]).returncode == 0 and sha(q) == want: os.replace(q, p); return p
    sys.exit(f'\nCould not download {name}. Check the internet connection and start again.')
def main():
    P = json.load(open(os.path.join(HERE, 'parts.json'))); ready = os.path.join(D, 'ready')
    if os.path.exists(ready) and open(ready).read() == P['id']: return
    if shutil.disk_usage(HERE).free < 4 << 30: sys.exit('This drive needs 4 GB of free space.')
    mb = 350 if 'armeabi' in P['downloads']['android']['name'] else 530; os.makedirs(DL, exist_ok=True); os.makedirs(D, exist_ok=True); [print(f'First start: about {mb} MB to download, once.')] if not all(os.path.exists(os.path.join(DL, v['name'])) for v in P['downloads'].values()) else print('New version: making the disks again.'); got = {k: get(v['name'], v['sha256'], v['urls'], v.get('range')) for k, v in P['downloads'].items()}
    print('Making the disks'); raw = lzma.open(os.path.join(HERE, 'disks.pack')); files = {}
    for name, size, blocks in P['disks']:
        f = files[name] = open(os.path.join(D, name + '.img'), 'w+b'); f.truncate(size)
        for at, n in blocks: f.seek(at); f.write(raw.read(n))
    f = files['system']; todo = {}
    for x in P['parts']: todo.setdefault(x['from'], []).append(x)
    for src, xs in todo.items():
        # every piece in the order in which it comes, because Google's image is only read once, packed as it is (2.6 GB)
        pieces = sorted((s, n, d, i) for i, x in enumerate(xs) for s, n, d in x['pieces']); z = zipfile.ZipFile(got[src]).open(P['downloads'][src]['member']) if 'member' in P['downloads'][src] else open(got[src], 'rb'); at = 0
        for s, n, d, i in pieces:
            while at < s:
                k = len(z.read(min(1 << 20, s - at))); at += k
                if not k: sys.exit('A download ended too early.')
            b = z.read(n); at += len(b); f.seek(d); f.write(b)
        for x in xs:
            h = hashlib.sha256()
            for at_, n in x['check']:
                if at_ < 0: h.update(bytes(n))
                else: f.seek(at_); h.update(f.read(n))
            if h.hexdigest() != x['sha256']: sys.exit(f'{x["name"]} did not arrive as it should.')
    for f in files.values(): f.close()
    k = P['kernel']
    with open(got[k['from']], 'rb') as f: f.seek(k['at']); b = gzip.decompress(f.read(k['size']))
    open(os.path.join(D, 'kernel'), 'wb').write(b); open(ready, 'w').write(P['id']); print('Done. The files in "downloads" are not needed any more.')
if __name__ == '__main__': main()
