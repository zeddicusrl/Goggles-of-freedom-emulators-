# Working on the emulator

One source for every model. The file `MODEL` says which one is built: `g3`, `g2`, `n3`, `v2` or `integra` (Goggles 2 inside, with other buttons, names and menu).

| Place | What |
|---|---|
| `README.md`, `win/`, `UPDATE` | Goggles 3: readme, Windows files, number of the last version given out |
| `g2/`, `n3/`, `integra/` | the same for Goggles 2, Goggles N3 and Goggles Integra. `tests/integra.py` tests the last one |
| `v2/` | FPV Goggles V2: the same, and its own programs (`v2/src`, 32-bit, `v2/build.sh`), WTFOS's programs (`v2/wtfos`) and `v2/setup.sh`. `tests/v2.py ZIP` tests a mod |
| `src/`, `bin/` | the emulator's own programs and their builds (`build.sh`, Android NDK r27) |
| `g3emu.py`, `g3install.py`, `g3setup.py`, `setup.sh`, `etc/` | shared by all models |

**Change the model:** `echo g2 > MODEL`, `cp etc/settings-g2.txt settings.txt`, delete `disks` (built for the other model), use a new `my-goggles`, then `sh start.sh`.

**Make the zips:** raise the update number, then `KEEP=1 sh setup.sh; python3 tools/mkpack.py; sh pack.sh g3`. Every version given out gets a new number and is never overwritten.

**The Mac zips:** `python3 mac/pack.py "OUR WINDOWS ZIP"` makes the Mac zip of the same number out of a Windows zip, for every model. The disks stay the same; `g3emu.py`, `live.py` and the others come from this folder. `mac/START.command` starts it. On an Apple chip `g3emu.py` uses `-accel hvf -cpu host` and falls back to the pretend processor. FPV Goggles V2 and HDZero can't: their programs are 32-bit. Tests: `mac/fake-mac-qemu` (on Linux) and `mac/try.sh` (on a Mac).

**Goggles 3 Update 11, Goggles 2 Update 10, N3 Update 4 and Integra Update 3** are in the folders, made from this source. New: the goggles as a USB device. `usbcable.py` is a USB/IP server on the computer's side (port 3240, this computer only); `src/usb.c` inside passes on the USB mode, the "turn adb on" request and the bytes of Tinkerglass's link, whose endpoint files are pipes here (`usb_function` in `src/g3init.c`); a second `g3adbd` serves adb. Without `usb = yes` they wait and do nothing. The device version (bcdDevice) is never one of real goggles, so that what Windows remembers about the pretend ones can't be used for real ones. Chrome needs udev to notice a replug. FPV Goggles V2 shares `g3init.c` and was not started again with this change. `python3 tests/start.py good` and `tests/integra.py` passed with it.

**Goggles 3 Update 13** has pretend Bluetooth controllers and DJI's pretend one: `src/btchip.c` is the chip (H4 over a pty at `/dev/ttyBT0`) with the three controllers behind it, `src/pad.c` holds what they do, sends DJI's records and stands in for `dji_gfsk_agent` and `insmod`, `etc/init-bluetooth.rc` starts them, `controller.py` reads a controller of this computer (XInput, other Windows controllers, Linux `/dev/input/js*`) and sends it over the virtio port `pad`. `setup.sh` gets the kernel's Bluetooth modules as two pieces of Ubuntu's package. Only for `g3`. To add a controller: one more entry in the list at the top of `src/btchip.c`, with its report map. `tests/bluetooth.py`, `tests/start.py good` and `tests/usbcable.py` passed.

**Goggles 3 Update 12** has LAP87's pull request 10 (below) and the radio program of open-avatar (`src/moonlight.h`, `signals/moonlight-tx`, `live moonlight`). Tried from the packed Linux zip, and the Windows zip in Windows mode on Linux: open-avatar 0.9.4 from its menu, VTX off and on, BACK; Analog with a recording; `tests/start.py good`, `tests/usbcable.py`.

**In the source, not in the zips of Goggles 2, N3 and Integra yet:** LAP87's pull request 10. Goggles 2 and Integra show the USB id `2ca3:0021` with adb on, the N3 uses its own adb mode, and `tests/usbcable.py` tests the cable without root or QEMU. The Integra's id is assumed from the Goggles 2.

In the zip of Goggles 3 Update 13, not in those of the other models yet: `obs = yes` ([obs/README.md](obs/README.md)). `obsview.py` hands the pictures of `live.py` to OBS and judges whether the signal is there; `obs/view.js` shows it and has its own clock. By itself it is the tool [Goggles View for OBS](../OBS%20Goggles%20View/), packed with `sh obs/pack.sh`. Test: `tests/obsview.py`.

**Before them, Goggles 2 Update 9 and Goggles Integra Update 2** were made from that day's source, with the four antennas of pull request 7. **Goggles 3 Update 10** was made just before; the change does not touch it. Pull requests 5 and 6 are in all of them. The USB fix of pull request 6 can't be seen failing on Linux: the pretend processor does not fault where a Mac's own one does. Put a kprobe on `dma_direct_unmap_sg` instead and cancel a read of 16385 bytes: it must not be called.

**Before them, Goggles 3 Update 9** was made just before pull request 5 (flight telemetry, camera, delay tests; `native/FLIGHT.md`), which was not in its zips. New in it (Themes, Analog 0.9, 512 MB memory, the menu stays on when Tinkerglass is killed). N3 and V2 share `g3init`, `glasses.c` and `ew.c` with it and were not started again with these changes: do that before their next zips.

**The WINDOWS REAL tag** (front page tables, and the readmes in the HDZero, Ascent, Integra and AVATAR-SBC folders) has three pictures in `tags/`. Use `windows-real.svg` only when exactly the zip on offer ran on a real Windows PC, and write the update number beside it. **When you publish a new update that has not run there, change the tag to `windows-real-older.svg`** and leave the older number. `windows-real-not-yet.svg`: no update ever ran there. Wine, a virtual machine or Windows mode on Linux don't count. Give every new update a row under "Newest updates waiting for their Windows test" on the front page. After its run, fill in the result, then change the tag in the other places.

**Real Windows:** results are in the [front page](../README.md#real-windows-pc-what-ran-and-how-fast). That PC was busy with other long tests, so say that next to any speed from it, and keep such speeds apart from the Linux server's. The texts inside the HDZero, Ascent and V2 Windows zips still say "not tried on a real Windows PC": change them with the next version, together with the same sentences in `mac/pack.py`.

**State before it, 31 December 2026:** the zips in the folders were Goggles 3 Update 7, Goggles 2 Update 7, Goggles N3 Update 3 and FPV Goggles V2 Update 1. Goggles 2 Update 7 is made from this source, the others from slightly older ones; with this source all four still start. Tried from the packed zips on Linux: Goggles 3 and N3 start; Goggles 3 decodes made-up HDZero, Avatar and Ascent signals and a real analog recording, shows Avatar video when Kookaburra is opened from its menu, and OpenIPC video from Falcon and analog video from the Analog mod over the pretend radio ([SIGNAL-NOTES.md](SIGNAL-NOTES.md)). The Windows zips ran in Windows mode on Linux.

The pretend video chip: `src/vdec.c` (inside), `videochip.py` (the computer's side, ffmpeg). The pretend main radio on USB, for mods that load their own receiver: `src/sparrow2.c`; its state is in `/dev/g3/radio/state` inside, its messages in `dmesg`. It takes 15.36 million samples a second, or 27 as OpenOFDM's IQ stream uses them. The Goggles 2 radio is another one: `src/radio.c` and `src/radioexec.c`, after Naco's description. The older one for Kookaburra: `src/g3radio.c`, `etc/radio/`. What makes it slow: [WHERE-THE-TIME-GOES.md](WHERE-THE-TIME-GOES.md).

Live video: `live.py` (sources on the computer), `livesignal.py` (raw signal), `src/live.c` (the program inside), `livedigital.py` and `signals/` (HDZero, Avatar, Ascent, OpenIPC; `src/signals/` makes the programs and test cards).

`tests/start.py` reads the status text of newer Tinkerglass versions. With 0.4.0, which answers in JSON, it prints `healthy=False attempts=?` although the start was fine.

**Never commit:** recordings, logs or replay folders from real goggles (they can hold serial numbers and pictures of a home), DJI's files, other people's mods.
