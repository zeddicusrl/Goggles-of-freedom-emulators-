"""The pretend Bluetooth, DJI's pretend controller, and a controller of this computer: python3 tests/bluetooth.py [FILE...]      needs no mod and no real controller.
FILEs are programs to copy into the goggles; each then runs 4 seconds there and its output is shown. SPDX: MIT"""
import os, shlex, sys
from common import *
import controller
W = f'{WORK}/bluetooth'; shutil.rmtree(W, True); os.makedirs(W); bad = 0
def check(what, ok, more=''):
    global bad; bad += not ok; say('ok  ' if ok else 'BAD ', what, more if not ok else '')
# the two Windows readers, from made-up states (no Windows needed)
X = controller.XInput; J = controller.WinJoy
check('Xbox numbers', X.decode(X.State(b=0x1001 | 8, lt=255, lx=32767, ly=32767, rx=-32768, ry=0)) == ([65535, 0, 0, 32767, 65535, 0], controller.A, 2))
check('other controllers', J.decode(J.Info(x=1, y=2, z=3, r=4, buttons=5, pov=65535)) == ([1, 2, 3, 4, 0, 0], 5, 0) and J.decode(J.Info(pov=27000))[2] == 7)
e = on(W)
try:
    r = e.sh('kill $(pidof bt_light_bluez_app); insmod /system/lib/modules/sprdbt_tty.ko; for i in 1 2 3 4 5 6 7 8 9; do [ -e /dev/ttyBT0 ] && break; sleep .3; done; (hciattach -n /dev/ttyBT0 sprd 3000000 >/tmp/ha 2>&1 &); sleep 2; btmgmt info </dev/null')[1]
    check('the chip comes up as hci0, with LE off', 'hci0' in r and ' le' not in r.split('current settings')[1].split('\n')[0], r)
    e.sh('for c in "power off" "le on" "bondable on" "io-cap 3" "power on"; do timeout 4 btmgmt $c </dev/null; done')
    r = e.sh('timeout -s INT 4 hcitool lescan')[1]; check('a scan finds three controllers', all(n in r for n in ('ELRS Joystick', 'Xbox Wireless Controller', 'BLE Gamepad')), r)
    for a, t, n in (('02:47:33:00:00:01', 1, 'ELRS'), ('02:47:33:00:00:02', 1, 'Xbox'), ('C2:47:33:00:00:03', 2, 'gamepad with a random address')):
        r = e.sh(f'timeout 15 btmgmt pair -c 3 -t {t} {a} </dev/null; hcitool con; timeout 4 btmgmt disconnect -t {t} {a} </dev/null', 40)[1]; check('pairing: ' + n, 'Paired with' in r, r); time.sleep(1)
    e.sh('g3pad away'); time.sleep(.5); r = e.sh('timeout -s INT 3 hcitool lescan')[1]; check('switched off: nothing found', '02:47' not in r, r); e.sh('g3pad back')
    class Fake:
        name = 'made-up'; v = [32768] * 4 + [0, 0], 0, 0
        def read(self): return self.v
    f = Fake(); c = controller.Controller(e); c.find = lambda: f; c.start(); time.sleep(1); check('untouched: the made-up movement goes on', c.sent == 0)
    f.v = [65535, 32768, 32768, 0, 0, 65535], controller.A | controller.RB, 3; time.sleep(1); r = e.sh('g3pad')[1]
    check('a controller of this computer moves the pretend ones', all(x in r.split() for x in ('lx=100', 'rt=100', 'hat=3', 'dial=100')), r)
    b = bytes.fromhex(e.sh('dd if=/dev/slave_nrf52810_rx bs=4096 count=1 2>/dev/null | head -c 52 | tail -c 20 | xxd -p')[1].strip()); get = lambda o: int.from_bytes(b[4:], 'little') >> o & 2047
    check("DJI's frame holds the same", b[:2] == b'\x96\x14' and sum(b[5:]) & 255 == b[3] and get(65) == 1684 and get(43) == 1684 and get(76) == 1684, b.hex())
    e.power_cut(); e.on(); e.ready(90); f.v = [0, 32768, 32768, 32768, 0, 0], 0, 0; time.sleep(3); r = e.sh('g3pad')[1]; check('still works after pulling the battery', 'lx=-100' in r, r)
    c.stop(); e.sh('g3pad moving')
    for p in sys.argv[1:]:
        q = shlex.split(p); n = '/data/' + os.path.basename(q[0]); e.push(q[0], n); print('$', p); print('\n'.join(e.sh(f'chmod 755 {n}; timeout -s INT 4 {n} {" ".join(q[1:])} 2>&1 | tail -n 4', 30)[1].splitlines()))
finally: e.power_cut()
say('FAILED' if bad else 'all good'); sys.exit(bool(bad))
