# Goggles 3 emulator

A pretend pair of DJI Goggles 3 on a computer. Install a Tinkerglass mod in it, start it, pull the battery, see what happens. Nothing here touches real goggles, and there is **none of DJI's software** in it.

Unofficial. Not made, checked or supported by DJI or by the authors of any mod.

![The emulator running real mods](emulator-overview.png)

## Start it

You need Linux (tried on Ubuntu 24.04), about 4 GB of free space and one download of 530 MB.

    sudo apt install qemu-system-arm qemu-system-gui e2fsprogs binutils unzip curl python3
    sh start.sh

The first time it gets Google's and Ubuntu's files, checks them and makes the disks. Then a window opens with a menu, also without any mods. `sh start.sh --big` makes the window larger; you can also drag it.

**The menu is our own, not DJI's system.** It has the same five buttons (Status, Album, Transmission, Settings, More) and the same button behaviour, so that you find your way. Brightness really changes the picture; the other settings are only remembered, because there is no drone and no radio.

| Goggles | Mouse | Keys |
|---|---|---|
| Multifunction button | the round pad beside the picture | arrow keys, Enter = OK |
| BACK | BACK below it | Esc |
| Power | hold Power for 2 seconds: off | type `off` in the terminal |

You can click the menu itself too, and Tinkerglass's pages: the mouse acts as the pointer of a motion controller. From the home screen: OK or right = menu, up = camera settings, down = shortcuts, left = Tinkerglass.

The folder `my-goggles` is one pretend pair of goggles. It keeps what you install; delete it for new ones. In the terminal you can type shell commands that run inside, or `key BACK`, `shot picture.png`, `cut` (pulls the battery), `off`.
By hand: `python3 g3emu.py OTHER-FOLDER`, with `--inbox FOLDER` for files that appear in `/tmp/inbox`.

## Install mods in it

Put these zips into the folder `mods`, packed as they are: Tinkerglass itself (`tinkerglass-0.4.0.zip` from [its releases](https://github.com/tinkerglass-org/tinkerglass/releases)) and the mods' release zips. Then `sh start.sh` again (`--only analog,pcdisplay` picks from them).

With only Tinkerglass's zip you get the mods it switches on by itself, and Analog. Some mods need a newer Tinkerglass than 0.4.0 (Kookaburra 0.44, for example); it says so, and you then need a bundle built from Tinkerglass's newest source (`pnpm tg dev build`).

New zips are installed at the next start. The mods are there about a minute after "Ready"; then open More.

For the tests below: `python3 g3install.py FILES/full ZIP...` makes the install files, then `python3 tests/start.py good FILES` installs them, restarts twice and holds BACK at power-on.

**New in Update 13 (Goggles 3):** pretend Bluetooth with three pretend controllers, and DJI's own controller, for controller mods. A controller on your computer can move them. See [Bluetooth controllers](#bluetooth-controllers). Also in it: `obs = yes` in `settings.txt` hands the live picture to OBS, see `obs/README.md`.

**New in Update 12 (Goggles 3):** Walksnail Avatar with the mod open-avatar, on the pretend radio: `live moonlight`, [below](#live-video).

**New in Update 11 (Goggles 3):** the goggles can be plugged into a computer as a USB device. Tinkerglass's web installer installs over it. See [As a USB device](#as-a-usb-device).

**New in Update 10 (Goggles 3):**

- **Radio, stopping:** a program that cancels a USB read of more than 16 KB no longer crashes the pretend goggles' kernel. Found and fixed by Naco. The crash only happens on a Mac in the fast mode. We checked on Linux that the wrong step is gone; not tried on a Mac.
- **adb** stays on port 5555 after a quick restart (Mac and Linux).
- **Flight data and camera** from [tgemu](https://github.com/tinkerglass-org/tgemu), by Mike: `native/FLIGHT.md`. Needs extra programs, not for Windows in full.

**New in Update 9 (Goggles 3; there was no public Update 8):**

- **Themes** starts and recolours the pretend menu. Before, it could not start, and that kept the other mods from starting too.
- **Memory:** as much in all as real goggles have (about 450 MB), where it was 2 GB. A mod that takes far too much is now stopped, and Tinkerglass goes back to the normal menu. **More of it is free than on real goggles:** DJI's own programs are not in here. About 330 MB are available with mods running; one real pair showed 109 MB. So a mod that fits here can still be too big there. If a mod ends by itself or a picture never comes, try `memory = 2048` in `settings.txt`.
- **Menu:** when Tinkerglass itself is killed, the menu stays on and the mods come back, as on Android 9. Before, the screen stayed dark.

- **Analog 0.9** works. It asks the pretend radio in a newer way and looks for the radio's memory and DJI's aircraft list, which were not there: it crashed or showed nothing. Older Analog versions still work. The radio's second core, which can combine the four antennas for 0.9, is not pretended: the mod then does it itself, as it would on goggles where that core doesn't answer.

The first three gaps showed when we put the fault tests of [tgemu](https://github.com/tinkerglass-org/tgemu), the Tinkerglass team's own emulator, on this one.

Open a mod's menu entry as a tap would (inside): `echo analog.0 > /data/tinkerglass/run/menu/.l; mv /data/tinkerglass/run/menu/.l /data/tinkerglass/run/menu/launch-test-1-1`

## Real receiver video on Goggles 2 and 3

Run this source version with FFmpeg on PATH. In the emulator console type
`live receiver 5600`. Have your receiver software on the same computer send
MPEG-TS video to `udp://127.0.0.1:5600`. Use `live off` to stop.
The default port is 5600. Raw RTP, IQ and bare H.264 packets need conversion first.
For a local test run `python3 -I tests/receiver.py` from source.

Tune and decode RF on the receiver side. G2 uses Pigeon and G3 uses Sparrow2.
Both guests already run g3live, so this path bypasses simulated USB and sends
only pictures through the live disk. It cannot bind, control the tuner, or
receive DJI O3/O4 directly. The 960×540 feed at 30 fps scales to the full
display with 44% fewer RGB bytes per frame than the 720p file input.
Use for bench viewing only. Latency and stale frames make this unsuitable for piloting.

## Live video

The emulator can show a live picture that this computer already has, where DJI's own live picture would be.

**From a drone, with [Open58](https://github.com/fredericktky/Open58) and its USB adapter (analog or HDZero):** start Open58, watch a channel there, then start the emulator. The picture comes by itself (`live = open58` in `settings.txt`). Close Open58's own page if this computer is slow.

**From an HDMI capture device or any app:** `live = window NAME` shows the window with NAME in its title. `live = screen` shows the main screen, `live = camera NAME` opens a capture device directly (needs ffmpeg).

While the goggles run, type the same after the word `live`: `live window OBS`, `live off`. `live` alone says what is shown and how many pictures a second arrive.

**Decoded in the goggles** (Goggles 3): `live signal 5732` records about a second of raw signal from the adapter with Open58's `kp_live`, and the goggles' own Analog mod decodes it, about 8 times slower than real time because the pretend processor is slow. Then the next second is recorded. `live signal FILE.cs16` plays a recording. It needs Tinkerglass's zip in `mods`, numpy, and Open58 closed, because only one program can have the adapter.

**HDZero, Avatar and Ascent signals, decoded in the goggles** (Goggles 3, new in Update 5). A raw digital signal goes in where the radio's samples would, and the mod's own program has to make a picture of it:

| Type | Decoded by | Recordings it takes |
|---|---|---|
| `live hdzero` | OpenOFDM's zip in `mods`; needs a running Tinkerglass that takes it (newer than 0.4.0) | `.cs16`, OpenOFDM's `.iqp` |
| `live avatar` | Kookaburra's zip in `mods`, or your own `kooka-core...` in `files` | Kookaburra's `.iqp`, `.cs16` |
| `live ascent` | the fpvOS mod's receiver code, included as `signals/ascent-rx` | `.fiq` (the radio's 1 ms pieces), `.cs16` |

Without a file they use a made-up test signal, so you need no drone. With one, `live hdzero FILE.cs16` plays its first half second over and over. A `.cs16` is a recording from Open58 or fpvDROID (its `.json` beside it says the frequency).

**Work on a decoder:** put your own build (`open_ofdm_view`, `kooka-core-goggles`, `ascent-rx`) into the folder `files` and start again. It is used before the mod's, and the terminal says how many times slower than real it runs. That number is for comparing builds on the same computer, not for real goggles.

With `live avatar` and `live ascent`, ffmpeg on this computer decodes the H.265 and sends the picture back. The first Avatar picture takes one to two minutes. BACK closes the menu in front of the picture.

**Avatar video from the mod's own menu** (new in Update 6): put Kookaburra's zip into `mods`, together with a Tinkerglass newer than 0.4.0, and have ffmpeg on this computer. In the goggles: More, Kookaburra, OK. It looks for a transmitter for two to three minutes, while its made-up signal is being made (only the first time), then a Christmas tree moves in slow motion, one to two pictures a second. Kookaburra's menu script, live decoder, on-screen messages and way out are its own, and so is PC Display. Pretended are the two parts that need a radio: `kooka-rx`, which receives, and the calls to the transmitter over the Wi-Fi chip. `avatar.iqp` in the folder `files` is played in the place of the tree.

What it doesn't test: the mods' radio part, the programs they run on the radio's own processor (OpenOFDM and the fpvOS mod normally decode there; here their code for the main processor does it), finding a channel, and Avatar's calls back to the transmitter. The test signals are made by programs, not recorded; no real recording of these three was tried yet.

**A pretend radio: Analog and OpenIPC from their own menus** (new in Update 7, Goggles 3). Until now, mods that load their own receiver into the goggles' main radio stopped there. Now they find a radio: a USB device made by a program, that starts the way the real one does, takes the mod's receiver, lets itself be tuned and sends samples. It holds none of DJI's software and doesn't run the mod's receiver either, it answers in its place.

- `live openipc`: a made-up OpenIPC signal on channel 149 (5745 MHz). Put [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon)'s zip and a Tinkerglass newer than 0.4.0 into `mods`, have ffmpeg on this computer, then in the goggles: More, Falcon, OK. BACK ends it.
- `live radio FILE`: any recording on the pretend radio, `.iq` or `.cs16`, on the frequency it was recorded on. For an analog one: More, Analog FPV, OK, let it search, pick the channel it found. `python3 tools/mkrec.py test.iq` (Linux) makes a test signal on R3.

- `live moonlight` (new in Update 12): a made-up Walksnail Moonlight VTX for [open-avatar](https://github.com/Rockthecasbahh/open-avatar). Put its zip and a Tinkerglass newer than 0.4.0 into `mods`, have ffmpeg on this computer and `slow = yes` in `settings.txt`, then in the goggles: More, open-avatar, Start. The mod loads its own radio program, scans, calls the VTX, links, changes to the 40 MHz channel and shows a Christmas tree, about ten times slower than real. `live off` switches the VTX off, and `live moonlight` on again. To leave the mod, hold BACK, or type `hold BACK 10`. Binding can't be tried: the goggles get a VTX that is bound already.

The first two go 30 to 90 times slower than real. A search takes about half a minute. If it finds nothing, search again: some waits in the mods are too short for a slow computer.

**What this is, honestly:** with `open58`, `window`, `screen` and `camera` the computer receives and decodes, and the goggles only show the finished picture, close to real time. A mod in the goggles is not tested by that. Of HDZero, only the picture comes over, not the flight data that Open58 draws on top; `live window Open58` should bring that too (not tried). With `live signal`, a real recording of an analog drone was decoded by the Analog mod in the goggles. Tried with made-up signals: analog 18, HDZero 11, a video file 25 to 29 pictures a second. Not yet tried on real Windows or with a real adapter plugged in. The emulator only receives.

## As a USB device

New in Update 11. The pretend goggles can be plugged into a computer as a USB device, so that an installer finds them like real ones and you can practise an install, or test your installer, with no risk. It is off at first: set `usb = yes` in `settings.txt` (or start with `--usb`). No real USB port is touched: it goes by USB/IP, a protocol that is part of Linux.

**Unplug your real goggles first**, so that an installer can't pick the wrong ones. The pretend ones show a serial number that begins with `EMULATOR`.

- **Linux:** in a second terminal `sudo modprobe vhci-hcd`, then the `usbcable.py plug` line that the start prints. Ctrl+C takes them out. To use them without root, add a udev rule for `2ca3` (Goggles 2/Integra ADB mode is `2ca3:0021`).
- **Windows:** install [usbip-win2](https://github.com/vadimgrn/usbip-win2) yourself (a driver by someone else, for Windows 10 1903 or newer; its maker recommends a restore point first, and USB devices restart while it installs). After that the emulator plugs itself in. LAP87 plugged the cable part, with a small stand-in for the emulator, into a Windows 11 virtual machine (usbip-win2 0.9.8.1): Windows showed the goggles as working and adb's first message came through. A clean Windows PC may also need the ADB/WinUSB driver. **The full emulator has not been tried this way on Windows yet.**
- **Mac:** we know of no USB/IP program for it.

They come as new ones do, with adb off, and an installer turns it on. Tried on a Linux test computer, 1 January 2027:

- **Tinkerglass's web installer**, built from its public source (7558354) and run in Chrome: it connected, turned adb on, copied its files (1.2 MB, about 60 KB a second), installed, and said that Tinkerglass is running. With "start at power-on" switched on, it was back after a restart and the page connected again by itself. Chrome's own "choose a device" window was skipped by our test.
- **Kookaburra's PC helper** (version 44, its Linux side built from source without its decoder programs): finds the goggles once adb is on. Nothing more of it was tried.
- **Google's adb:** shell and copying files both ways.

**What it is not:** only what an installer needs is there, not the goggles' network, SD card or serial port over USB. The answers on DJI's own interface are ours, made from what Tinkerglass's public source reads, and never compared with real goggles. An install that works here is no proof that it works on real goggles. The pipes in place of the kernel's USB files are an idea from [tgemu](https://github.com/tinkerglass-org/tgemu). Code: `usbcable.py`, `src/usb.c`.

## Bluetooth controllers

New in Update 13 (Goggles 3). For mods that talk to a game controller over the goggles' own Bluetooth, or that read DJI's controller. The goggles get a pretend Bluetooth chip, and three pretend controllers are near them:

| Name | Like | Traps it has |
|---|---|---|
| ELRS Joystick | an ExpressLRS radio as a Bluetooth joystick | no report ID |
| Xbox Wireless Controller | an Xbox controller with Bluetooth LE | its reports have an ID, which Bluetooth LE doesn't send along with the sticks |
| BLE Gamepad | a plain gamepad | random address, another report ID |

DJI's own controller is pretended too: `dji_gfsk_agent` runs and sends what the real one sends, and `/dev/slave_nrf52810_rx` gives about 200 records a second.

**Move them.** Connect a controller to this computer as usual, by cable or Bluetooth, and move a stick: from then on it moves all the pretend ones (`controller = pc` in `settings.txt`). Windows and Linux; not on a Mac yet. Without one they move by themselves. Or type `controller still`, `controller lx=50 a=1`, `controller moving`; `controller away` switches them off and `controller back` on, and `controller forget` makes them lose their pairing. `help` shows all. The controller's sticks and buttons go in, not its radio signal: it stays connected to the computer, and the goggles see one of the three above.

**How a mod sees it:** stop `bt_light_bluez_app`, `insmod /system/lib/modules/sprdbt_tty.ko`, `hciattach -n /dev/ttyBT0 sprd 3000000`, then `hci0` as on any Linux. As on real goggles, LE is off at first (`btmgmt le on`). Inside are `hcitool`, `hciconfig`, `hciattach`, `btmgmt` (BlueZ 5.37, the version the goggles have) and `strace`. The kernel's own Bluetooth does the pairing and the encryption. `g3pad trace`, before Bluetooth is started, writes every message to and from the chip to `/dev/g3/pad/trace`.

![skermiebro's mod in the emulator, with the pretend ELRS joystick](bluetooth-controller.png)

Tried on Linux, 2 January 2027: [skermiebro's controller mod](https://github.com/skermiebroTech/tinkerglass-mod-btcontroller-POC) (its branch `hid-report-map`, built from source, with a Tinkerglass newer than 0.4.0) finds, pairs and shows the ELRS joystick live, and shows DJI's controller live. [Riebart's readers](https://github.com/Riebart/dji-fpv-rc-3) of DJI's controller get every record. What DJI's controller sends comes from the notes of both.

**What it can't show:** range, interference, delay, pairing with a real controller, or what real goggles do with their real chip. Not compared with real goggles. The kernel in here is newer (6.8, the goggles have 5.4). It asks before a pairing without a PIN and the goggles' doesn't; the pretend chip answers that question. The Xbox controller's report follows public descriptions, not a real one. The computer's side was tested with a made-up controller, **not yet with a real one and not on real Windows**. Programs: `src/btchip.c`, `src/pad.c`, `controller.py`; test: `tests/bluetooth.py`.

## What a pass means

**It means:** the mod's real program starts, draws, stops and leaves the start-up files alone; Tinkerglass goes back to the normal menu when a mod crashes or hangs; a dead battery in the middle of an install does not stop the next start.

**It does NOT mean that a mod is safe on real goggles.** This is built from what the mods' authors wrote down about the goggles. It can't show:
- anything the radio chip does: live radio, heat, transmit power. The radio is **pretended**: it always starts, never gets hot and hears a clean signal
- mistakes in DJI's own programs, or how a mod's hooks fit into them. The menu here is a stand-in
- the real flash memory, boot loader, and DJI's checks before Android starts
- speed: the pretend processor is several times slower, so timing and delay mean nothing here

A **fail** is worth more than a pass: it is a reason not to install.

## What is real

| Part | Real or stand-in |
|---|---|
| Processor and system | 64-bit ARM machine (Cortex-A55) in QEMU, Ubuntu's ARM kernel, Google's Android 9 base libraries |
| Tinkerglass and the mods | the real files |
| Start order, read-only /vendor, saved start command | imitated from Tinkerglass's documents (`src/g3init.c`) |
| Files the start depends on | checked at every power-on; a changed one stops it with "BRICK" |
| Screen layers, buttons | stand-in for DJI's library; wrong calls are reported as "HAL MISUSE" |
| Menu | our own (`src/glasses.c`); item names follow DJI's manual |
| Battery, fan, temperature log | made-up readings (`tools/made_up_telemetry.py`) |
| Video chip (H.264, H.265) | stand-in with the calls that Tinkerglass's PC Display uses; ffmpeg on this computer does the decoding (`src/vdec.c`, `videochip.py`) |
| Main radio | pretended on USB, with its start, loading, tuning, gain and samples (`src/sparrow2.c`). Kookaburra still gets its own simpler one, and a pretend transmitter (`etc/radio/`, `src/g3radio.c`) |
| Bluetooth chip, controllers | pretended, no radio behind it (`src/btchip.c`, `src/pad.c`) |
| Wi-Fi chip | missing |
| The goggles' USB socket | pretended by USB/IP, when switched on: DJI's interface for turning adb on, adb, Tinkerglass's link (`usbcable.py`, `src/usb.c`) |
| 2D graphics chip | missing |

## Which mods get how far

A mod can be installed, updated, removed, restarted, opened and closed, and its menus, scripts, logs and error messages can be tried. Tried so far:

- **Analog, Tinkerglass's settings, Black Hole Recorder:** run. Analog also shows a picture from a recording.
- **Kookaburra 0.44.0:** opens from its menu, says "Looking for your VTX", finds the pretend one and shows moving video in slow motion. BACK ends it. See "Avatar video from the mod's own menu".
- **Falcon 0.1.0 (OpenIPC):** opens from its menu, loads the pretend radio, tunes it and shows a made-up signal. Every packet arrives. BACK ends it and the radio goes back to normal.
- **Analog on the pretend radio:** searches the channels, finds a made-up drone on R3 and shows it in colour.
- **[OpenIPC mabur](https://github.com/mikecarr/tinkerglass-mod-openipc-mabur):** no installable mod yet; we built it for a test. It receives a made-up signal through the pretend radio and shows it. BACK ends it.
- **OpenOFDM:** `live hdzero` works. From its own menu it says the radio doesn't start: it runs its receiver on the radio's own processor, which is not in here.
- **PC Display:** shows H.265 pictures sent to it from inside the goggles. Its way over USB can't be tried here.

## Tests

`FOLDER` holds `full/` (install files from `g3install.py`), for some tests also `other/` (a second version) or `crash/` (one with Tinkerglass's own crash test mod).

    tests/start.py good|init|fail|hang|later FOLDER      real restarts with a good mod or a broken one
    tests/powercut.py install|update|remove|start FOLDER SECONDS...    battery pulled that many seconds after the beginning
    tests/snaps.py install|update|remove FOLDER          battery pulled at every moment of it, each result started again (long)
    tests/menus.py FOLDER PICTURES                       opens mods' menus and takes pictures
    tests/recorder.py, recorder_pick.py, replay.py       for the Black Hole Recorder mod
    tests/sdcard.py                                      a pretend SD card with a set speed; see the top of the file
    tests/bluetooth.py                                   pretend Bluetooth, pairing with the three controllers, DJI's controller (needs no mod)
    tests/usbcable.py                                    USB/IP cable: descriptors, mode changes and the ADB tunnel (no root, no QEMU)

`tools/mkrec.py` makes a test signal in Analog's recording format, `tools/iqconv.py` turns a recording from Open58 into it, and `tools/replay.py` plays a goggles video and its log back together. Replay folders and logs can hold serial numbers and pictures of your home: don't share them.
`Emu(slow=True)` slows the clock inside down, so that Analog's picture from a recording is right, in slow motion.

## Licences

- `signals/` has its own list (`signals/README.txt`): `signal-hdzero` and `openipc-tx` are GPL-2.0, `ascent-tx`, `ascent-rx` and `moonlight-tx` are AGPL-3.0-or-later, and so are `src/signals/ascent-*.c`, `moonlight-tx.c`, the folder `open-avatar` and `ar8030_burst_test_data.c`.
- `native/` (decoders you build for this computer): `iq.cpp`, `iqp.h`, `channel.h` (with [fpvDROID](https://github.com/Auburn/fpvDROID)) and `stream.cpp` (with [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv)) are GPL-2.0-only, text in `signals/LICENSE-GPL-2.0.txt`. `native/tg_link.py` is AGPL-3.0-or-later. The rest of `native/` is MIT.
- Everything else here is MIT (`LICENSE-MIT.txt`), except `src/sdcap.c` (builds on [OpenOFDM](https://github.com/OpenOFDM/openofdm)) and `g3install.py` (follows Tinkerglass's installer), both AGPL-3.0-or-later. `bin/` is `src/` compiled with the Android NDK (`build.sh`). `hcitool`, `hciconfig`, `hciattach` and `btmgmt` in it are [BlueZ](http://www.bluez.org) 5.37 (GPL-2.0-or-later, source and our two small changes in `src/bluez`), `strace` is [strace](https://strace.io) 6.12 (LGPL-2.1-or-later, `src/strace`). `src/font.h` is drawn from DejaVu Sans (`FONT-LICENSE.txt`).
- Not in this package, `setup.sh` gets them from their makers: the Android 9 system image from Google, under [its terms](https://developer.android.com/studio/terms), and Ubuntu's kernel 6.8 (GPL-2.0, [source](https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166)).
- [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and the mods in the picture belong to their authors and are not included.

See [continuous IQ and native Avatar and Ascent replay](native/README.md) for G2/G3 host builds and benchmarks.

See [native HDZero and analog IQ](native/CS16.md) for the host decoder, sample sender and latency results.

For recordings, `live file-rate PATH` follows source timestamps at 960×540.
Use `live file PATH` for 1280×720 at 30 fps. The guest can skip pictures if
it falls behind. Native analog IQ accepts an optional display size after
the port, for example `live iq analog 5705 inset`. See [CS16](native/CS16.md).

See [display timing, analog IQP and signal degradation](native/TESTING.md) for `latency 30`, `live iq iqp 5706` and reproducible tests.

See [tgemu flight and camera support](native/FLIGHT.md) for the G2/G3 combined FPV view with live OSD, virtual radio telemetry, link checks, recorded flight replay and visual comparisons.
