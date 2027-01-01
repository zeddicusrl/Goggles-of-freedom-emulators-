"""Self-test for usbcable.py: descriptors, USB/IP, mode changes and the ADB tunnel (no root, no QEMU).

Run: python3 tests/usbcable.py
"""
import os, socket, struct, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import usbcable


def free_port():
    s = socket.socket(); s.bind(('127.0.0.1', 0)); p = s.getsockname()[1]; s.close(); return p


def read_exact(s, n):
    b = bytearray()
    while len(b) < n:
        d = s.recv(n - len(b))
        if not d: raise ConnectionError('closed')
        b += d
    return bytes(b)


def wait_until(fn, timeout=5):
    end = time.time() + timeout
    while time.time() < end:
        if fn(): return True
        time.sleep(0.01)
    return False


def setup_packet(rt, rq, v, i, n):
    return struct.pack('<BBHHH', rt, rq, v, i, n)


def parse_record(rec):
    assert len(rec) == 312
    busid = rec[256:288].split(b'\0')[0].decode()
    busnum, devnum, speed, vid, pid, bcd = struct.unpack_from('>IIIHHH', rec, 288)
    cls, sub, proto, cfg, ncfg, nif = struct.unpack_from('>BBBBBB', rec, 306)
    return dict(busid=busid, busnum=busnum, devnum=devnum, speed=speed, vid=vid, pid=pid,
                bcd=bcd, cls=cls, sub=sub, proto=proto, cfg=cfg, ncfg=ncfg, nif=nif)


class Client:
    """Small USB/IP client: only what the cable server should answer to a host."""
    def __init__(self, port):
        self.s = socket.create_connection(('127.0.0.1', port), timeout=5)
        self.seq = 0
        self.dirs = {}

    def close(self):
        try: self.s.close()
        except OSError: pass

    def devlist(self):
        self.s.sendall(struct.pack('>HHI', 0x111, 0x8005, 0))
        v, code, status, n = struct.unpack('>HHII', read_exact(self.s, 12))
        assert (v, code, status) == (0x111, 5, 0), (v, code, status)
        out = []
        for _ in range(n):
            rec = parse_record(read_exact(self.s, 312))
            ifs = [tuple(read_exact(self.s, 4)[:3]) for _ in range(rec['nif'])]
            out.append((rec, ifs))
        return out

    def import_device(self):
        self.s.sendall(struct.pack('>HHI32s', 0x111, 0x8003, 0, usbcable.BUS.encode()))
        v, code, status = struct.unpack('>HHI', read_exact(self.s, 8))
        assert (v, code, status) == (0x111, 3, 0), (v, code, status)
        return parse_record(read_exact(self.s, 312))

    def submit_raw(self, direction, ep, length, setup=b'\0' * 8, out=b''):
        self.seq += 1
        seq = self.seq
        self.dirs[seq] = direction
        h = struct.pack('>IIIII', 1, seq, 0x00010002, direction, ep)
        h += struct.pack('>Iiiii', 0, length, 0, -1, 0) + setup
        self.s.sendall(h + out)
        return seq

    def recv_one(self, timeout=5):
        self.s.settimeout(timeout)
        h = read_exact(self.s, 48)
        cmd, seq, _dev, _dr, _ep = struct.unpack('>IIIII', h[:20])
        assert cmd == 3, (cmd, seq)
        status, actual, _sf, _np, _ec = struct.unpack('>iiiii', h[20:40])
        direction = self.dirs.pop(seq)
        data = read_exact(self.s, actual) if direction == 1 and actual else b''
        return seq, status, actual, data

    def control_in(self, rt, rq, v, i, n):
        seq = self.submit_raw(1, 0, n, setup_packet(rt, rq, v, i, n))
        rseq, status, actual, data = self.recv_one()
        assert rseq == seq and actual == len(data)
        return status, data

    def control_out(self, rt, rq, v, i, out=b''):
        seq = self.submit_raw(0, 0, len(out), setup_packet(rt, rq, v, i, len(out)), out)
        rseq, status, actual, _ = self.recv_one()
        assert rseq == seq
        return status, actual


def test_descriptors():
    assert usbcable.mode_of('rndis,mass_storage,bulk,acm') == 'stock'
    assert usbcable.mode_of('acm,adb') == 'adb'
    assert usbcable.mode_of('uvc,bulk,adb') == 'adb'
    assert usbcable.mode_of('rndis,mass_storage,bulk,acm,adb') == 'adb'
    assert usbcable.mode_of('tinkerglass,rndis,mass_storage') == 'tinkerglass'
    assert usbcable.mode_of('none') is None

    for mode, bcd in (('stock', 0x0e01), ('adb', 0x0e02), ('tinkerglass', 0x0e03)):
        d = usbcable.Device(mode, 'Goggles N3', 'EMULATOR-N3')
        dev = d.control(0x80, 6, 0x0100, 0, 18)
        assert len(dev) == 18 and dev[0] == 18 and dev[1] == 1
        assert struct.unpack_from('<HHH', dev, 8) == (usbcable.VID, usbcable.PID, bcd)
        assert d.control(0x80, 6, 0x0100, 0, 8) == dev[:8]
        cfg = d.control(0x80, 6, 0x0200, 0, 255)
        assert cfg[1] == 2 and cfg[4] == len(d.ifs)
        assert struct.unpack_from('<H', cfg, 2)[0] == len(cfg)
        at, ifs, eps = 0, [], []
        while at < len(cfg):
            ln, typ = cfg[at], cfg[at + 1]
            if typ == 4:
                ifs.append(tuple(cfg[at + 5:at + 8]))
                assert d.text(cfg[at + 8]) is not None
            elif typ == 5:
                eps.append(tuple(cfg[at + 2:at + 7]))
            at += ln
        assert at == len(cfg)
        assert ifs == [(i['cls'], i['sub'], i['proto']) for i in d.ifs]
        assert d.control(0x80, 6, 0x0600, 0, 10)[:2] == b'\x0a\x06'
        other = d.control(0x80, 6, 0x0700, 0, 255)
        assert other[1] == 7 and len(other) == len(cfg)
        assert d.control(0x80, 6, 0x0400, 0, 255) is None
        assert d.text(0) == b'\x04\x03\x09\x04'
        assert 'emulator' in d.text(1).decode('utf-16-le') and 'Goggles N3' in d.text(2).decode('utf-16-le') and 'EMULATOR-N3' in d.text(3).decode('utf-16-le')
        assert d.text(0xee).startswith(b'\x12\x03') and 'MSFT100' in d.text(0xee).decode('utf-16-le')
        if mode == 'stock':
            assert ifs[4] == (0xff, 0x43, 1)
            assert len(ifs) == 8
        elif mode == 'adb':
            assert ifs[2] == (0xff, 0x42, 1) and len(ifs) == 3
        else:
            assert ifs[4] == (0xff, 0x43, 1) and ifs[8] == (0xff, 0x42, 1)
            assert ifs[9:] == [(0xff, 0x54, 1), (0xff, 0x54, 1)] and len(ifs) == 11
        assert d.control(0x00, 9, 1, 0, 0) == b''
        assert d.control(0x80, 8, 0, 0, 1) == b'\x01'
        assert d.control(0x80, 0, 0, 0, 2) == b'\0\0'
        assert d.control(0x81, 10, 0, 0, 1) == b'\0'
        assert d.control(0x01, 11, 0, 0, 0) == b''
        assert d.control(0x02, 3, 0, 0, 0) == b''
        # Microsoft OS 1.0 descriptors: Windows takes its own WinUSB driver
        compat = d.control(0xc0, 0xcd, 0, 4, 4096)
        assert struct.unpack_from('<I', compat, 0)[0] == len(compat) == 16 + 24 * len(d.ifs)
        assert struct.unpack_from('<H', compat, 4)[0] == 0x100 and compat[6:8] == struct.pack('<H', 4)
        assert compat[8] == len(d.ifs)
        assert compat[18:26].rstrip(b'\0') == b'WINUSB'
        props = d.control(0xc0, 0xcd, d.ifs[-1]['n'], 5, 4096)
        assert props[4:6] == struct.pack('<H', 0x100)
        assert 'DeviceInterfaceGUID' in props.decode('utf-16-le', 'ignore')
    g2 = usbcable.Device('adb', 'Goggles 2', 'EMULATOR-G2', usbcable.PID_G2_ADB)
    assert struct.unpack_from('<H', g2.device(), 10)[0] == 0x0021


class FakeGuest:
    """The goggles' end of the port: g3usb (cable) and adbd (usbadb)."""
    def __init__(self, state, adb_state):
        self.state, self.adb_state = state, adb_state
        self.lock = threading.Lock(); self.cond = threading.Condition(self.lock)
        self.adb_rx = []; self.adb_connected = threading.Event(); self.cable_connected = threading.Event()
        self.ports = {}
        self.servers = []
        for name in ('cable', 'usbadb'):
            s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            s.bind(('127.0.0.1', 0)); s.listen(4); self.ports[name] = s.getsockname()[1]
            self.servers.append(s)
            threading.Thread(target=self._accept, args=(name, s), daemon=True).start()

    def close(self):
        for s in self.servers:
            try: s.close()
            except OSError: pass

    def connect(self, name):
        return socket.create_connection(('127.0.0.1', self.ports[name]), timeout=3)

    def _accept(self, name, srv):
        while True:
            try: c, _ = srv.accept()
            except OSError: return
            fn = self._cable if name == 'cable' else self._adb
            threading.Thread(target=fn, args=(c,), daemon=True).start()

    def _cable(self, c):
        self.cable_connected.set()
        try:
            c.sendall(struct.pack('<cBH', b'M', 0, len(self.state)) + self.state.encode())
            while True:
                h = read_exact(c, 4); kind = chr(h[0]); n = h[2] | h[3] << 8
                if n: read_exact(c, n)
                if kind == 'E':
                    c.sendall(struct.pack('<cBH', b'M', 0, 4) + b'none')
                    self.state = self.adb_state
                    c.sendall(struct.pack('<cBH', b'M', 0, len(self.state)) + self.state.encode())
        except (OSError, ConnectionError):
            pass
        finally:
            c.close()

    def _adb(self, c):
        self.adb_connected.set()
        try:
            while True:
                h = read_exact(c, 24)
                n = struct.unpack('<I', h[12:16])[0]
                payload = read_exact(c, n) if n else b''
                with self.cond:
                    self.adb_rx.append((h, payload)); self.cond.notify_all()
                if h[:4] == b'CNXN':
                    banner = b'device::ro.product.name=e3t;ro.product.model=emulator;ro.product.device=e3t;features=;\0'
                    cid = int.from_bytes(b'CNXN', 'little')
                    reply = struct.pack('<IIIIII', cid, 0x01000001, 256 * 1024, len(banner),
                                        sum(banner), cid ^ 0xffffffff) + banner
                    c.sendall(reply)
        except (OSError, ConnectionError):
            pass
        finally:
            c.close()


def start_cable(model, guest, adb_state):
    kwargs = {
        'n3': dict(product='Goggles N3', serial='EMULATOR-N3', device_id='zv300',
                   firmware='01.00.1500', adb_command=None, adb_pid=usbcable.PID),
        'g2': dict(product='Goggles 2', serial='EMULATOR-G2', device_id='zv900',
                   firmware='01.14.0000', adb_command=None, adb_pid=usbcable.PID_G2_ADB),
        'integra': dict(product='Goggles Integra', serial='EMULATOR-INTEGRA', device_id='zv901',
                        firmware='01.11.0000', adb_command=None, adb_pid=usbcable.PID_G2_ADB),
        'g3': dict(product='Goggles 3', serial='EMULATOR-G3', device_id='zv902',
                   firmware='01.00.1600', adb_command=100, adb_pid=usbcable.PID),
    }[model]
    port = free_port()
    cable = usbcable.Cable(guest.connect, port=port, say=lambda *_: None, **kwargs)
    assert cable.port == port, (cable.port, port)
    return cable


def cnxn_bytes():
    payload = b'host::features=shell_v2;\0'
    cid = int.from_bytes(b'CNXN', 'little')
    return struct.pack('<IIIIII', cid, 0x01000001, 256 * 1024, len(payload), sum(payload),
                       cid ^ 0xffffffff) + payload


def test_adb_tunnel(client, guest, expected_pid):
    rec = client.import_device()
    assert rec['pid'] == expected_pid and rec['bcd'] == 0x0e02 and rec['nif'] == 3
    status, dev = client.control_in(0x80, 6, 0x0100, 0, 18)
    assert status == 0 and struct.unpack_from('<H', dev, 10)[0] == expected_pid
    # bulk IN first stays pending until adbd answers
    seq_in = client.submit_raw(1, 2, 512)
    assert wait_until(guest.adb_connected.is_set)
    pkt = cnxn_bytes()
    seq_out = client.submit_raw(0, 1, len(pkt), out=pkt)
    replies = {}
    for _ in range(2):
        seq, status, actual, data = client.recv_one()
        replies[seq] = (status, actual, data)
    assert replies[seq_out][:2] == (0, len(pkt))
    status, actual, head = replies[seq_in]
    assert status == 0 and len(head) == 24 and head[:4] == b'CNXN'
    n = struct.unpack('<I', head[12:16])[0]
    seq_in2 = client.submit_raw(1, 2, 512)
    seq, status, actual, body = client.recv_one()
    assert seq == seq_in2 and status == 0 and len(body) == n and body.startswith(b'device::')
    with guest.cond:
        assert wait_until(lambda: any(h[:4] == b'CNXN' for h, _ in guest.adb_rx))
        host = next((h, p) for h, p in guest.adb_rx if h[:4] == b'CNXN')
        assert host[0][:4] == b'CNXN' and host[1].startswith(b'host::')


def test_auto_adb(model, adb_state, expected_pid):
    guest = FakeGuest('rndis,mass_storage,bulk,acm', adb_state)
    cable = None
    try:
        cable = start_cable(model, guest, adb_state)
        assert wait_until(lambda: cable.mode == 'adb'), (model, cable.mode)
        c = Client(cable.port)
        try:
            devs = c.devlist()
            assert len(devs) == 1 and devs[0][0]['pid'] == expected_pid
            assert devs[0][0]['bcd'] == 0x0e02 and devs[0][0]['nif'] == 3
            assert devs[0][1] == [(0xff, 0x43, 1), (0xff, 0x43, 1), (0xff, 0x42, 1)]
        finally:
            c.close()
        c = Client(cable.port)
        try:
            test_adb_tunnel(c, guest, expected_pid)
        finally:
            c.close()
        assert wait_until(lambda: cable.client is None)
    finally:
        if cable: cable.close()
        guest.close()


def duml_request(body):
    return usbcable.duml(body)


def test_g3_stock_to_adb():
    guest = FakeGuest('rndis,mass_storage,bulk,acm', 'acm,adb')
    cable = None
    try:
        cable = start_cable('g3', guest, 'acm,adb')
        assert wait_until(lambda: cable.mode == 'stock'), cable.mode
        c = Client(cable.port)
        try:
            devs = c.devlist()
            assert len(devs) == 1 and devs[0][0]['bcd'] == 0x0e01 and devs[0][0]['nif'] == 8
            assert devs[0][1][4] == (0xff, 0x43, 1)
        finally:
            c.close()
        c = Client(cable.port)
        try:
            rec = c.import_device()
            assert rec['bcd'] == 0x0e01 and rec['nif'] == 8
            # DUML identity on interface 4 (OUT 4, IN 5)
            seq_in = c.submit_raw(1, 5, 512)
            ident = duml_request(struct.pack('<BBHBBB', 0x10, 0x1b, 1, 0, 0, 0x4f))
            seq_out = c.submit_raw(0, 4, len(ident), out=ident)
            replies = {}
            for _ in range(2):
                seq, status, actual, data = c.recv_one()
                replies[seq] = (status, actual, data)
            assert replies[seq_out][:2] == (0, len(ident))
            assert replies[seq_in][0] == 0
            reply = replies[seq_in][2]
            assert b'<dji><device id="zv902" formal="01.00.1600"/></dji>' in reply
            # Goggles 3's "turn adb on" command: dst 0x1b, set 7, cmd 100, payload 1
            cmd = duml_request(struct.pack('<BBHBBB', 0x10, 0x1b, 2, 0, 7, 100) + b'\1')
            c.submit_raw(0, 4, len(cmd), out=cmd)
            assert wait_until(lambda: cable.mode == 'adb'), cable.mode
        finally:
            c.close()
        c = Client(cable.port)
        try:
            test_adb_tunnel(c, guest, usbcable.PID)
        finally:
            c.close()
    finally:
        if cable: cable.close()
        guest.close()


def main():
    test_descriptors()
    test_auto_adb('n3', 'rndis,mass_storage,bulk,acm,adb', usbcable.PID)
    test_auto_adb('g2', 'uvc,bulk,adb', usbcable.PID_G2_ADB)
    test_auto_adb('integra', 'uvc,bulk,adb', usbcable.PID_G2_ADB)
    test_g3_stock_to_adb()
    print('usbcable self-test: ok')


if __name__ == '__main__':
    main()
