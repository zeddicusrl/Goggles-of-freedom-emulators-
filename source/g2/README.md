# Goggles 2 emulator, Update @U@

**New in Update 9:** the pretend radio can also send the raw samples of all four antennas (`pigeon_raw4`), for mods that add them up themselves. Made and measured by Naco: 60 fields a second on an M2 Mac in the fast mode, in Update 7 with this change. In the slow mode (Windows, Linux) our test read them at a bit under half of real speed. Mods that use `pigeon_iq_direct` get their samples as before.

**New in Update 8:**

- **Radio, stopping:** a program that cancels a USB read of more than 16 KB no longer crashes the pretend goggles' kernel. Found and fixed by Naco. The crash only happens on a Mac in the fast mode. We checked on Linux that the wrong step is gone; Naco ran the fix on a Mac inside Update 7.
- **Radio, lost samples:** when the emulator is held up for a moment, for example by drawing its window, the radio now catches up by as much as a quarter of a second. Before, anything over 36 ms was lost (Naco saw 55 instead of 60 fields a second on a Mac). The short gaps themselves are still there.
- **adb** stays on port 5555 after a quick restart (Mac and Linux).
- **Flight data and camera** from [tgemu](https://github.com/tinkerglass-org/tgemu), by Mike: `native/FLIGHT.md`. Needs extra programs, not for Windows in full.

A pretend pair of DJI Goggles 2 on a computer. Try a Tinkerglass mod in it before it goes on real goggles. Nothing here touches real goggles, and there is **none of DJI's software** in it.

For optional host decoding, see [native Avatar and Ascent setup](native/README.md). Both G2 and G3 support `live iq avatar 5701` and `live iq ascent 5702` after building the native receivers.

Unofficial. Not made, checked or supported by DJI or by the authors of any mod.

![Tinkerglass's Goggles 2 version running in the emulator](emulator-overview.png)

## Start it

You need Linux (tried on Ubuntu 24.04), about 4 GB of free space and one download of 530 MB.

    sudo apt install qemu-system-arm qemu-system-gui e2fsprogs binutils unzip curl python3
    sh start.sh

The first time it gets Google's and Ubuntu's files, checks them and makes the disks. Then a window opens with a menu, also without any mods. `sh start.sh --big` makes the window larger.

| Goggles 2 | Mouse | Keys |
|---|---|---|
| Swipe on the touchpad | drag on the grey pad beside the picture, or click its arrows | arrow keys |
| Tap = OK | click the middle of the pad | Enter |
| Tap with two fingers = back | right-click | |
| BACK button | BACK | Esc |
| Power | hold Power for 2 seconds: off | type `off` in the terminal |

Home screen: right = menu, up = camera settings, down = shortcuts, BACK = Tinkerglass. The emulator's own menu can be clicked too. On Tinkerglass's pages the whole picture acts as the touchpad: drag = swipe, click = OK.

`my-goggles` is one pretend pair of goggles and keeps what you install; delete it for new ones. In the terminal you can type shell commands that run inside, or:

| Command | What it does |
|---|---|
| `tap`, `tap2`, `swipe left` | a tap, a tap with two fingers, a swipe (also right, up, down) |
| `hold 3` | a finger rests on the touchpad for 3 seconds; `hold BACK 3` holds that button |
| `push FILE /data/x`, `pull /data/x FILE` | copies a file in or out while the goggles run |
| `shot picture.png` | saves the picture |
| `cut` | pulls the battery and puts it back |
| `off` | switches off |

## Settings

The file `settings.txt` holds these choices, read at every start:

- `firmware`: 01.12 (build 10.00.81.84, for pull request 266) or 01.14 (build 10.00.81.97, for Naco's mod). Only the version numbers differ in here.
- `adb = yes`: the adb program of this computer reaches the pretend goggles, as `emulator-5554` (the start says which). `shell`, `push`, `pull`, `exec-out` and `forward` to tcp ports are there; `reboot` and `remount` are not. Only this computer can connect, and there is no password. Name the target, for example `adb -s emulator-5554 shell`, so that a script never picks real goggles on the USB cable. `getprop ro.serialno` says `EMULATOR-G2`.
- `live = ...`: live video, see below.
- `slow = yes`: a second in the goggles lasts as long as this computer needs for it. Heavy video programs then keep up, and everything takes longer.

The same as options: `sh start.sh --firmware 01.14 --adb --slow`.

## Mods

Put zips into the folder `mods`, packed as they are, and run `sh start.sh` again:

1. **Tinkerglass built for Goggles 2.** On 30 December 2026 there is no finished release of it. It is an open proposal: [pull request 266](https://github.com/tinkerglass-org/tinkerglass/pull/266) by LAP87, for goggles firmware 01.12.0000. Whoever can build it runs `pnpm tg dev build --platform=zv900`, which makes the zip in `out/`. The normal `tinkerglass-0.4.0.zip` is for Goggles 3 and is refused here.
2. **Mods made for Goggles 2** (their zip lists `zv900`). Others are refused with a message.

The mods are there about a minute after "Ready": the top line changes to "Tinkerglass is running". Wait for that before you press BACK: **BACK during start-up skips the mods**, as on real goggles.

Tried so far: pull request 266 as of 30 December 2026 with its Background and Sounds mods, in Update 4 (not tried again in Update 5). It installs, starts healthy again after power-on, and its pages work with swipes and taps.

**Mods that bring their own radio program** (HDZero, Walksnail receivers, HaloOS, OpenDJI and others) need the radio chip. The pretend radio below answers only what Naco's analog mod asks; no other one has been tried.

## Your own programs and recordings

Put files into the folder `files`. At the next start they are in `/tmp/inbox` inside the goggles (read-only; copy a program to `/data/local/tmp` and `chmod 755` it). Or use `push` or adb while they run.

## As a USB device

New in Update 10. The pretend goggles can be plugged into a computer as a USB device, so that an installer finds them like real ones and you can practise an install, or test your installer, with no risk. It is off at first: set `usb = yes` in `settings.txt` (or start with `--usb`). No real USB port is touched: it goes by USB/IP, a protocol that is part of Linux.

**Unplug your real goggles first**, so that an installer can't pick the wrong ones. The pretend ones show a serial number that begins with `EMULATOR`.

- **Linux:** in a second terminal `sudo modprobe vhci-hcd`, then the `usbcable.py plug` line that the start prints. Ctrl+C takes them out. To use them without root, add a udev rule for `2ca3` (Goggles 2/Integra ADB mode is `2ca3:0021`).
- **Windows:** install [usbip-win2](https://github.com/vadimgrn/usbip-win2) yourself (a driver by someone else, for Windows 10 1903 or newer; its maker recommends a restore point first, and USB devices restart while it installs). After that the emulator plugs itself in. In a Windows 11 virtual machine (usbip-win2 0.9.8.1, platform-tools 37.0.3, QEMU 11.2.0), the full Goggles 2 emulator built from this source with `usb = yes` passed: it came up as `2ca3:0021` with `uvc,bulk,adb`, Windows showed the ADB/BULK interfaces as OK, and `adb devices -l` and `adb shell` worked (`sys.usb.state` = `uvc,bulk,adb`, `ro.product.device` = `e3t_zv900`). A clean Windows PC may also need the ADB/WinUSB driver.
- **Mac:** we know of no USB/IP program for it.

They come with adb already on, which is simpler than on real ones. Tried on a Linux test computer, 1 January 2027: the computer sees them, and Google's adb opens a shell and copies files both ways. Tinkerglass's web installer went through on our Goggles 3 emulator; **it has not been tried on these**, and its public version only knows the Goggles 3 and N3.

**What it is not:** only what an installer needs is there, not the goggles' network, SD card or serial port over USB. The answers on DJI's own interface are ours, made from what Tinkerglass's public source reads, and never compared with real goggles. An install that works here is no proof that it works on real goggles. The pipes in place of the kernel's USB files are an idea from [tgemu](https://github.com/tinkerglass-org/tgemu). Code: `usbcable.py`, `src/usb.c`.

## Live video

The emulator can show a live picture that this computer already has, where DJI's own live picture would be.

**From a drone, with [Open58](https://github.com/fredericktky/Open58) and its USB adapter (analog or HDZero):** start Open58, watch a channel there, then start the emulator. The picture comes by itself (`live = open58` in `settings.txt`). Close Open58's own page if this computer is slow.

**From an HDMI capture device or any app:** `live = window NAME` shows the window with NAME in its title. `live = screen` shows the main screen, `live = camera NAME` opens a capture device directly (needs ffmpeg).

While the goggles run, type the same after the word `live`: `live window OBS`, `live off`. `live` alone says what is shown and how many pictures a second arrive.

**What this is, honestly:** with `open58`, `window`, `screen` and `camera` the computer receives and decodes, and the goggles only show the finished picture, close to real time. A mod in the goggles is not tested by that. Of HDZero, only the picture comes over, not the flight data that Open58 draws on top; `live window Open58` should bring that too (not tried). The pretend radio below is separate: its signal is recorded, not live. Tried with made-up signals: analog 18, HDZero 11, a video file 25 to 29 pictures a second. Not yet tried on real Windows or with a real adapter plugged in. The emulator only receives.

## The pretend radio

A USB device inside the goggles that behaves like the radio of Goggles 2 as Naco described it: it disappears and comes back with `gpio0`, takes a boot file, takes fastboot, answers in a shell, and sends samples. It is a real USB device for the kernel, so programs that use `/dev/bus/usb` directly work unchanged. It needs none of DJI's files: **any bytes are taken as firmware**, and nothing of them is run.

**Naco** (the analog mod, 0.5.31, built from its code without changes) was installed with its own `install.sh` over adb, with placeholder files in place of the radio images, started and stopped. Set `firmware = 01.14` and `adb = yes` in `settings.txt`, take Tinkerglass's zip out of `mods`, then:

    SERIAL=emulator-5554 ./install.sh --boot --stock --images FOLDER
    (switch the goggles off and on)     hold 3

`FOLDER` holds `cp_m1_plain.img`, `normal_adb_plain.img`, `info_plain.img` and `tune.bin`, any content, and their `SHA256` (`sha256sum *.img tune.bin > SHA256`). Never put real radio images in here; they are not needed.

In the terminal, or in `adb shell`:

| Command | What it does |
|---|---|
| `radio` | says what the radio is doing |
| `radio channel 5917` | the MHz the signal is on (5917 = R8 at power-on). On other channels there is noise |
| `radio signal /data/x.bin` | plays a recording in Naco's format, in a loop; `radio signal made-up` goes back to the test picture |
| `radio antennas 26 22 15 off` | how strong each of the four antennas is, in dB over the noise; only for mods that use `pigeon_raw4` |
| `radio quick on` | reset and loading wait a tenth of the time; `off` = as on real goggles |

These choices last until the power goes off. A recording that is there at every start: put it into `files` as `radio-5732.bin`; the number is its MHz. `tools/iqconv.py radio-g2` makes one from a TP-Link recording (needs numpy).

The emulator's processor is slow: a start takes one to two minutes instead of 32 seconds, and the picture runs slower than real time and can tear. The radio waits for the goggles, so nothing is lost. `slow = yes` works with the radio too; a start then takes about as long. Naco's automatic fine tuning reads the signal and retunes, but because everything is late here it can judge a step too early and take it back.

What it does, and where that comes from:

| Part | State |
|---|---|
| USB numbers, interfaces 6 and 10, boot loader, order of the flash steps, 45 s without DJI's service, shell answers, size and pace of the samples, channel numbers | after Naco's description and code |
| Junk in the command word after power-on | there at every power-on, as Naco saw it |
| Interfaces 0 to 5 and 7 to 9, USB names | filled in, they do nothing |
| Waits | rounded: 10 s from the last flash step, 23 s back to the normal radio |
| `pigeon_tune`, `pigeon_iq_direct`, `pigeon_raw4`, `devmem` in the radio's shell | our own stand-ins. The uploaded files must be there, but are **not** run: a mistake in them can't show here |
| Contents of radio images | not looked at: a wrong image can't show here |
| `/system/bin/fastboot`, `/cali` and `bootarea.img` | stand-ins of our own |
| Reception, heat, the real radio | not imitated |

## What is confirmed for Goggles 2, and what is not

There were no Goggles 2 here to compare with. "Confirmed" means that somebody else measured it on real ones and wrote it down.

| Part | State |
|---|---|
| Android 9, 64-bit ARM, model names, firmware build 10.00.81.84 (01.12.0000) | confirmed by pull request 266 |
| Touchpad (size, event7), one button (BACK, event0) | confirmed by pull request 266 |
| Install only in /data, start through the saved command about 4 s after power-on, SELinux switch | confirmed by pull request 266 |
| Properties that stop and start DJI's menu and sound programs | confirmed by pull request 266 |
| Menu layer 5, video layer 4, 1920x1080 | confirmed by pull request 266 |
| Place of the colour part in a picture record | two sources disagree (Tinkerglass +0x60, Naco +0x54). The emulator accepts both and reports the first as "HAL MISUSE" |
| Panel timing 100.08 Hz (237600 kHz, 1920 2040 2084 2135, 1080 1096 1098 1112), mode 2011 | read from real ones by Naco |
| Changing the panel timing | one timing for all programs; it starts at the next refresh, and that one lasts 7.5 ms longer (9.5 ms when lines are taken away), as Naco measured. Our guess: that this holds for every change |
| Panel mode 1920 while a program's own timing is in force | read once by Naco on real ones |
| Picture memory (`libduml_fb.so`) | stand-in after Naco's description. A buffer that is pushed again is drawn straight from the program's memory |
| `/dev/ashmem` | stand-in: the kernel here has none, so opening it gives an ordinary memory file |
| Menu names and gestures | from DJI's manual; look and exact order are our own |
| How the saved command is read and deleted; files the start depends on; screen library's other calls | carried over from our Goggles 3 emulator, not checked for Goggles 2 |
| Memory (2 GB here, 512 MB on real ones), kernel (6.8 here, 4.9 on real ones), speed | different. A mod that needs too much memory will not be noticed here |
| Radio | pretend, see above |
| Wi-Fi chip, video decoder chip, head tracking, sound | missing |
| Battery, fan and temperature readings | made up |

**A mod that works here is NOT proven safe on real goggles.** A mod that fails here is a good reason not to install it.

## Tests

`python3 g3install.py FILES/full ZIP...` makes the install files, then `python3 tests/start.py good FILES` installs them, starts twice with the battery pulled in between and holds BACK at power-on. The programs are called g3... because they are shared with our Goggles 3 emulator.

## Licences

- `native/` (decoders you build for this computer): `iq.cpp`, `iqp.h`, `channel.h` (with [fpvDROID](https://github.com/Auburn/fpvDROID)) and `stream.cpp` (with [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv)) are GPL-2.0-only, text in `signals/LICENSE-GPL-2.0.txt`. `native/tg_link.py` is AGPL-3.0-or-later. The rest of `native/` is MIT.
- Everything else here is MIT (`LICENSE-MIT.txt`), except `src/sdcap.c` (builds on [OpenOFDM](https://github.com/OpenOFDM/openofdm)) and `g3install.py` (follows Tinkerglass's installer), both AGPL-3.0-or-later. `bin/` is `src/` compiled with the Android NDK (`build.sh`). `src/font.h` is drawn from DejaVu Sans (`FONT-LICENSE.txt`).
- Not in this package, `setup.sh` gets them from their makers: the Android 9 system image from Google, under [its terms](https://developer.android.com/studio/terms), and Ubuntu's kernel 6.8 and six of its modules (GPL-2.0, [source](https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166)).
- Facts about Goggles 2 come from LAP87's pull request 266 to [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass), the notes of Naco (nacofpv) and DJI's manual. Thank you. None of their code is in here.

See [native HDZero and analog IQ](native/CS16.md) for the host decoder, sample sender and latency results.

For recordings, `live file-rate PATH` follows source timestamps at 960×540.
Use `live file PATH` for 1280×720 at 30 fps. The guest can skip pictures if
it falls behind. Native analog IQ accepts an optional display size after
the port, for example `live iq analog 5705 inset`. See [CS16](native/CS16.md).

See [display timing, analog IQP and signal degradation](native/TESTING.md) for `latency 30`, `live iq iqp 5706` and reproducible tests.
