"""Turns a recording from the TP-Link adapter (Open58: name.cs16 + name.json) into what the tests here can use.
  iqconv.py analog REC.cs16 OUT.iqp [seconds]   the Analog mod's own recording format (15.36 MS/s, one phase byte a sample): analog_view -r OUT.iqp
  iqconv.py radio-g2 REC.cs16 radio-5732.bin [seconds]   what the pretend radio of the Goggles 2 emulator plays (Naco's records, 7.68 MS/s). The number in the name is the MHz it is on
  iqconv.py side   REC.cs16 OUT.csv [step ms]   signal strength over time, busy share, centre and width, as tgbb-0.2 rows. No picture needed, works for any system
  iqconv.py avatar REC.cs16 OUT.iqp [seconds]   as Kookaburra's radio program gives it (27 MS/s, 6+6 bits, 0.501 MHz beside the middle)
  iqconv.py ascent REC.cs16 OUT.fiq [seconds]   as the fpvOS mod's radio program gives it (1 ms pieces at 15.36 MS/s, -0.480 MHz beside the middle), for ascent-rx
  iqconv.py radio  REC.cs16 OUT.iq  [seconds]   for the pretend radio in the goggles (`live radio`): FIQ1 header, 15.36 MS/s, one antenna
Needs numpy. The levels are relative (dBFS as the adapter gave them), not dBm."""
import json, os, struct, sys, tempfile, uuid
from contextlib import contextmanager
import numpy as np
FS = 15.36e6                  # and at most 8192 samples in a frame: the mod's buffer holds no more, longer ones tear the picture or end it
def meta(p):
    with open(p[:-5] + '.json') as fp: j = json.load(fp)
    return j['sample_rate'], j.get('centre_hz', 0), j.get('shift_hz', 0)
def blocks(p, n, limit=None):
    a = np.memmap(p, '<i2', 'r'); a = a[:len(a) // 2 * 2].reshape(-1, 2); m = len(a) if limit is None else min(len(a), int(limit))
    for i in range(0, m, n): yield i, a[i:min(i + n, m)].astype(np.float32).view(np.complex64).reshape(-1)
def phase_blocks(src, seconds=None):
    """Complete 8192-sample phase blocks shared by the IQP and G2 writers."""
    fs, centre, shift = meta(src); up, down = {40e6: (48, 125), 20e6: (96, 125), 10e6: (192, 125)}[fs]
    # overlapping blocks: transform, keep the channel with soft edges, transform back at 15.36 MS/s
    B = down * 2048; O = down * 128; M = up * 2048; hop = B - 2 * O; f = np.fft.fftfreq(B, 1 / fs); half = min(FS, fs) / 2
    g = np.clip((half - np.abs(f)) / (.1 * half), 0, 1).astype(np.float32); m2 = min(M, B) // 2
    idx = np.r_[np.arange(m2), np.arange(-m2, 0)]; N = 8192; left = np.empty(0, np.uint8); dc = None
    a = np.memmap(src, '<i2', 'r'); a = a[:len(a) // 2 * 2].reshape(-1, 2); a = a[:int(seconds * fs)] if seconds else a
    for i in range(0, len(a) - B, hop):
        x = a[max(0, i - O):i + B - O].astype(np.float32).view(np.complex64).reshape(-1)
        m = x.mean(); dc = m if dc is None else dc * .9 + m * .1; x = x - dc              # the adapter's own offset, before the shift
        pk = int(min(32767, np.abs(x[::16]).max() / 16))
        if shift:
            n = np.arange(max(0, i - O), i + B - O)
            x = x * np.exp(-2j * np.pi * np.mod(shift / fs * n, 1)).astype(np.complex64)
        if len(x) < B: x = np.concatenate([np.zeros(B - len(x), np.complex64), x])
        X = np.fft.fft(x) * g; Y = np.zeros(M, np.complex64); Y[idx] = X[idx]; y = np.fft.ifft(Y)[up * 128:-up * 128]
        p = np.concatenate([left, (np.rint(np.angle(y) * 128 / np.pi).astype(np.int64) & 255).astype(np.uint8)])
        while len(p) >= N:
            yield p[:N], pk
            p = p[N:]
        left = p

@contextmanager
def output_file(src, out):
    """Only replace the destination once all records have been written."""
    if os.path.exists(out) and any(os.path.exists(p) and os.path.samefile(p, out)
                                   for p in (src, src[:-5] + '.json')):
        raise ValueError('Choose an output separate from the recording and its metadata')
    tmp = tempfile.NamedTemporaryFile(dir=os.path.dirname(os.path.abspath(out)), delete=False)
    try:
        with tmp:
            yield tmp
        os.replace(tmp.name, out)
    finally:
        if os.path.exists(tmp.name): os.unlink(tmp.name)

def analog(src, out, seconds=None):
    count = 0
    with output_file(src, out) as fp:
        for seq, (phase, pk) in enumerate(phase_blocks(src, seconds)):
            fp.write(struct.pack('<IHBBHHI', 0x31505149, seq & 65535, 1, 5, len(phase), pk, 0))
            fp.write(phase.tobytes())
            count += len(phase)
        if not count: raise ValueError('Recording too short for an IQP block')
    print(f'{count / FS:.2f} s written to {out}')

def resample(src, fout, place, seconds=None):
    """the channel at another rate, its middle at place Hz: overlapping blocks, as above"""
    import math; fs, _, shift = meta(src); g_ = math.gcd(int(fs), int(fout)); up, down = int(fout) // g_, int(fs) // g_; k = max(1, 200000 // down); O = down * max(1, k // 16); B = down * k; M = up * k; hop = B - 2 * O; f = np.fft.fftfreq(B, 1 / fs)
    half = min(fout, fs) / 2; g = np.clip((half - np.abs(f)) / (.04 * half), 0, 1).astype(np.float32); m2 = min(M, B) // 2; idx = np.r_[np.arange(m2), np.arange(-m2, 0)]; a = np.memmap(src, '<i2', 'r'); a = a[:len(a) // 2 * 2].reshape(-1, 2); a = a[:int(seconds * fs)] if seconds else a; cut = O // down * up
    for i in range(0, len(a) - hop, hop):
        n = np.arange(i - O, i - O + B); x = np.zeros(B, np.complex64); lo, hi = max(0, i - O), min(len(a), i - O + B); x[lo - i + O:hi - i + O] = a[lo:hi].astype(np.float32).view(np.complex64).reshape(-1)
        if place != shift:
            x = x * np.exp(2j * np.pi * np.mod((place - shift) / fs * n, 1))
        X = np.fft.fft(x) * g; Y = np.zeros(M, np.complex128); Y[idx] = X[idx]; yield np.fft.ifft(Y)[cut:M - cut] * (M / B)
def pieces(it, n):
    left = np.empty(0, np.complex128)
    for y in it:
        left = np.concatenate([left, y])
        while len(left) >= n: yield left[:n]; left = left[n:]
def loudness(src): a = np.memmap(src, '<i2', 'r')[:8000000].astype(np.float32); return max(1., float(np.sqrt((a * a).mean() * 2)))
def avatar(src, out, seconds=None):
    N = 21824; gain = 260 / loudness(src); seq = 0
    with open(out, 'wb') as fp:
        for y in pieces(resample(src, 27e6, 501e3, seconds), N):
            y = y * gain; v = np.stack([y.real, y.imag], 1); pk = float(np.abs(v).max()); sh = 1
            while 32 * (1 << sh) < pk and sh < 10: sh += 1
            q = (np.clip(np.floor(v / (1 << sh)), -32, 31).astype(np.int64) & 63).reshape(-1, 4); w = q[:, 0] | q[:, 1] << 6 | q[:, 2] << 12 | q[:, 3] << 18
            fp.write(struct.pack('<IHBBHHI', 0x31505149, seq & 65535, 9, sh, N, min(65535, int(pk)), 0) + np.stack([w & 255, w >> 8 & 255, w >> 16], 1).astype(np.uint8).tobytes()); seq += 1
    print(f'{seq * N / 27e6:.2f} s written to {out}')
def ascent(src, out, seconds=None):
    N = 15360; gain = 400 / loudness(src); k = 0
    with open(out, 'wb') as fp:
        for y in pieces(resample(src, FS, -480062.5, seconds), N):
            k += 1; t = (k * 122880 + 12345) % (1024 * 122880); b = np.clip(np.rint(np.stack([y.real, y.imag], 1) * gain), -32768, 32767).astype('<i2').tobytes()       # the radio's clock: which ms, and 122880 parts of it
            fp.write((struct.pack('<8I', k, 0x31514946, k, (t // 122880) << 20 | t % 122880, 0, 0, 0, len(b)).ljust(64, b'\0') + b).ljust(65532, b'\0') + struct.pack('<I', k))
    print(f'{k} ms written to {out}')
def radio(src, out, seconds=None):
    j = json.load(open(src[:-5] + '.json')); mhz = round((j.get('vtx_hz') or j.get('centre_hz', 0) + j.get('shift_hz', 0)) / 1e6) or 5745; gain = 28 / loudness(src); n = 0
    with open(out, 'wb') as fp:
        fp.write(struct.pack('<IHHIIBBBBi', 0x31514946, 1, 64, int(FS), mhz, 4, 1, 1, 0, 0).ljust(64, b'\0'))
        for y in resample(src, FS, 0, seconds): n += len(y); fp.write(np.clip(np.rint(np.stack([y.real, y.imag], 1) * gain), -127, 127).astype(np.int8).tobytes())
    print(f'{n / FS:.2f} s written to {out}')
def radio_g2(src, out, seconds=None):
    """15.36 MS/s phase to 7.68 MS/s differences, in 1.5 ms FMG2 records."""
    size = 11520
    pending = bytearray()
    previous = None
    records = 0
    with output_file(src, out) as fp:
        for phase, _ in phase_blocks(src, seconds):
            # Blocks have even length. Keep the step across their boundary.
            # uint8 subtraction wraps correctly across phase 255 to 0.
            even = phase[::2]
            if previous is not None:
                pending.append((int(even[0]) - previous) % 256)
            pending.extend(np.diff(even).tobytes())
            previous = int(even[-1])
            while len(pending) >= size:
                fp.write(struct.pack('<4I', 0x32474D46, records, size, 0))
                fp.write(pending[:size])
                del pending[:size]
                records += 1
        if not records: raise ValueError('Recording too short for a G2 record')
    print(f'{records} records, {records * size / 7.68e6:.2f} s')

def side(src, out, step=20):
    fs, centre, shift = meta(src); n = int(fs * step / 1000); win = 1024; w = np.hanning(win); rows = []; avg = np.zeros(win); lv = []
    for i, x in blocks(src, n):
        if len(x) < n: break
        x = x - x.mean(); p = (np.abs(x[:n // 64 * 64].reshape(-1, 64)) ** 2).mean(1) / 32768**2; lv.append(p)       # power every 64 samples (1.6 us at 40 MS/s)
        for s in range(0, n - win, max(win, n // 8)): avg += np.abs(np.fft.fftshift(np.fft.fft(x[s:s + win] * w))) ** 2
    p = np.stack(lv); d = lambda v: 10 * np.log10(np.maximum(v, 1e-12)); floor, top = np.percentile(p, 5), np.percentile(p, 95); thr = np.sqrt(floor * top); bursty = top > 4 * floor
    a = avg / avg.sum(); a = np.maximum(a - np.percentile(a, 15), 0); a[win // 2 - 1:win // 2 + 2] = 0; cs = np.cumsum(a) / max(a.sum(), 1e-12); lo, hi = np.searchsorted(cs, [.01, .99]); f = (np.array([lo, hi]) - win / 2) * fs / win
    o = open(out, 'w'); o.write('t_ms,kind,name,value,unit,status,source,age_ms\n'); T0 = 0
    for a_, b_ in (('schema', 'tgbb-0.2'), ('session', uuid.uuid4().hex[:12]), ('model', 'TP-Link adapter'), ('firmware', 'unknown'), ('recorder', 'iqconv-0.1'), ('time_base', 'recording_start')): o.write(f'{T0},meta,{a_},{b_},,ok,recorder,\n')
    o.write(f'0,event,start,recording,,ok,recorder,\n0,metric,air_centre,{(centre + f.mean()) / 1e6:.2f},MHz,ok,pc_adapter,0\n0,metric,air_width_99,{(f[1] - f[0]) / 1e6:.2f},MHz,ok,pc_adapter,0\n')
    for k, q in enumerate(p):
        t = int((k + 1) * step); on = q > thr; o.write(f'{t},metric,air_level,{d(q.mean()):.1f},dBFS,ok,pc_adapter,0\n')
        if bursty:
            o.write(f'{t},metric,air_busy,{on.mean() * 100:.0f},%,ok,pc_adapter,0\n'); o.write(f'{t},metric,air_bursts,{int((on[1:] & ~on[:-1]).sum())},count,ok,pc_adapter,0\n')
            if on.any(): o.write(f'{t},metric,air_burst_level,{d(q[on].mean()):.1f},dBFS,ok,pc_adapter,0\n')
    o.write(f'{int(len(p) * step)},event,stop,end of recording,,ok,recorder,\n'); o.close()
    print(f'{len(p)} steps of {step} ms, {(f[1] - f[0]) / 1e6:.1f} MHz wide around {(centre + f.mean()) / 1e6:.1f} MHz, floor {d(floor):.1f}, top {d(top):.1f} dBFS, {"comes in bursts" if bursty else "steady"}')
if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) < 3 or a[0] not in ('analog', 'side', 'avatar', 'ascent', 'radio', 'radio-g2'): sys.exit(__doc__)
    globals()[a[0].replace('-', '_')](a[1], a[2], *map(float, a[3:4]))
