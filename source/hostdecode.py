"""Host-side IQ replay for both goggle models. SPDX-License-Identifier: MIT"""
from pathlib import Path
import subprocess
import shutil
import struct
import tempfile
import time

ROOT = Path(__file__).resolve().parent
BIN = ROOT / 'native'
FORMATS = {'avatar': '.iqp', 'ascent': '.fiq'}


def generate(kind, dest):
    card = ROOT / 'signals' / (kind + '.hevc')
    if kind == 'avatar':
        return [BIN / 'kooka-core', 'make', dest, '-m', '2', '-s', '20',
                '-f', '501', '-n', '66', '-r', '4', '-V', card]
    return [BIN / 'ascent-tx', card, dest, '25']


def decoder(kind, src, dest, known_offset):
    if kind == 'avatar':
        return [BIN / 'kooka-core', 'decode', src, '-j', '1', '-o', dest] + (
            ['-O', '501'] if known_offset else [])
    return [BIN / 'ascent-rx', src, dest]


def run(live, args):
    live.check()
    with subprocess.Popen(args, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL) as proc:
        live.child = proc
        try:
            while proc.poll() is None:
                live.check()
                try:
                    proc.wait(timeout=.05)
                except subprocess.TimeoutExpired:
                    continue
            live.check()
            if proc.returncode:
                raise RuntimeError(f'{args[0].name} failed ({proc.returncode})')
        finally:
            live.child = None
            if proc.poll() is None:
                proc.kill()


def replay(live, kind, rest):
    import live as display
    name = rest.strip().strip('"')
    test = name.lower() in ('', 'test')
    with tempfile.TemporaryDirectory(prefix='gof-') as tmp:
        signal = Path(tmp) / ('signal' + FORMATS[kind])
        video = Path(tmp) / 'video.hevc'
        converted = name.lower().endswith('.cs16')
        if test:
            run(live, generate(kind, signal))
        elif converted:
            import livesignal
            livesignal.numpy(live)
            getattr(livesignal.converter(), kind)(name, str(signal), .5)
        else:
            signal = Path(name).resolve()
            if signal.suffix.lower() != FORMATS[kind] or not signal.is_file():
                raise display.Trouble(f'Expected {FORMATS[kind]} or .cs16 recording')
        start = time.monotonic()
        run(live, decoder(kind, signal, video, test or converted))
        live.say(f'{kind} decoded on host in {time.monotonic()-start:.3f}s. Looping video.')
        # Raw HEVC is not seekable on all FFmpeg builds. Add timestamps without re-encoding.
        clip = video.with_suffix('.mkv')
        ff = shutil.which('ffmpeg') or ROOT / 'ffmpeg.exe'
        run(live, [Path(ff), '-v', 'error', '-r', '60', '-i', video, '-c', 'copy', clip])
        display.video(live, ['-re', '-stream_loop', '-1', '-i', str(clip)], kind + ' host replay')


RAW = ('hdzero', 'hdzero-narrow', 'analog', 'iqp')
DROID = BIN / 'droid-build'


def rgb_frames(pipe):
    while header := pipe.read(8):
        if len(header) != 8:
            raise ValueError('Incomplete RGB header')
        w, h = struct.unpack('<II', header)
        if not (2 <= w <= 1920 and 2 <= h <= 1080):
            raise ValueError('Invalid RGB dimensions')
        data = pipe.read(w * h * 3)
        if len(data) != w * h * 3:
            raise ValueError('Incomplete RGB frame')
        yield w, h, data


ANALOG_SIZES = {'4:3': (1440, 1080), '16:9': (1920, 1080), 'inset': (1280, 960)}


def direct(live, rx, kind, size):
    live.child = rx
    try:
        live.check()
        for w, h, data in rgb_frames(rx.stdout):
            live.check()
            live.show(w, h, data, size)
        live.check()
        status = rx.wait()
        if kind == 'iqp' and status in (2, 3):
            raise RuntimeError('Invalid or truncated analog IQP1 stream' if status == 2
                               else 'Selected antenna unavailable in this IQP recording')
        if status:
            raise RuntimeError(f'{kind} decoder exited with status {rx.returncode}')
    finally:
        live.child = None


def channel_options(kind, options):
    from live import Trouble
    limits = {'gain': (0, 100), 'noise': (0, 100), 'mute': (0, 60000),
              'period': (1, 60000), 'seed': (1, 2147483647)}
    if kind == 'iqp':
        limits['antenna'] = (0, 3)
    values = {}
    for option in options:
        key, _, value = option.partition('=')
        if kind not in RAW or key not in limits or key in values:
            raise Trouble(f'Unsupported or duplicate option for {kind}: {key}')
        lo, hi = limits[key]
        if not (value.isascii() and value.isdigit() and len(value) <= 10 and lo <= int(value) <= hi):
            raise Trouble(f'{key} requires an integer from {lo} through {hi}')
        values[key] = int(value)
    if values.get('mute', 0) > values.get('period', 1000):
        raise Trouble('mute must not exceed period (milliseconds)')
    return options


def stream(live, rest):
    """One paced TCP sender at a time. Kernel pipes propagate backpressure."""
    import live as display
    import socket
    parts = rest.split()
    if (len(parts) < 2 or parts[0] not in (*FORMATS, *RAW) or not parts[1].isascii()
            or not parts[1].isdigit() or len(parts[1]) > 5 or not 1024 <= int(parts[1]) <= 65535):
        raise display.Trouble('Use live iq MODE PORT (avatar, ascent, hdzero, hdzero-narrow, analog, iqp)')
    kind, port, *options = parts
    aspect = '4:3'
    if kind in ('analog', 'iqp') and options and options[0] in ANALOG_SIZES:
        aspect = options.pop(0)
    size = (1920, 1080) if kind == "hdzero" else ANALOG_SIZES[aspect]
    args = [DROID / 'iq-rx', kind] if kind in RAW else [BIN / (kind + '-rx')]
    args.extend(channel_options(kind, options))
    if kind == 'ascent':
        args.extend(['-', '-'])
    if not args[0].is_file():
        raise display.Trouble('Build the native receiver first. See native/README.md')
    ff = shutil.which('ffmpeg') or ROOT / 'ffmpeg.exe'
    if kind in RAW:
        picture = None
    elif (BIN / 'picture').is_file():
        args.append('--framed')
        picture = [BIN / 'picture']
    else:
        picture = [
            ff, '-nostdin', '-loglevel', 'error', '-probesize', '2048',
            '-analyzeduration', '0', '-flags', 'low_delay', '-threads', '1',
            '-f', 'hevc', '-i', '-', '-an', '-vf', 'scale=960:540',
            '-fps_mode', 'passthrough', '-pix_fmt', 'rgb24', '-threads', '1', '-f', 'rawvideo', '-'
        ]
    with socket.socket() as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(('127.0.0.1', int(port)))
        server.listen(1)
        server.settimeout(.2)
        live.say(f'Waiting for {kind} IQ on localhost TCP {port}')
        while True:
            live.check()
            try:
                conn, _ = server.accept()
            except socket.timeout:
                continue
            with conn:
                conn.setblocking(True)
                live.text(kind + ' continuous host IQ')
                with subprocess.Popen(args, stdin=conn, stdout=subprocess.PIPE) as rx:
                    try:
                        if picture is None:
                            direct(live, rx, kind, size)
                        else:
                            with subprocess.Popen(picture, stdin=rx.stdout, stdout=subprocess.PIPE) as video:
                                rx.stdout.close()
                                live.child = video
                                try:
                                    while True:
                                        live.check()
                                        frame = video.stdout.read(960 * 540 * 3)
                                        if len(frame) != 960 * 540 * 3:
                                            break
                                        live.show(960, 540, frame, (1920, 1080))
                                finally:
                                    video.kill()
                                    live.child = None
                    finally:
                        rx.kill()
            live.check()
            live.none()
