# Goggles N3 emulator, Update @U@

A pretend pair of DJI Goggles N3 on a computer. Try a Tinkerglass mod in it before it goes on real goggles. Nothing here touches real goggles, and there is **none of DJI's software** in it.

Unofficial. Not made, checked or supported by DJI or by the authors of any mod.

![Tinkerglass running in the Goggles N3 emulator](emulator-overview.png)

## Start it

You need Linux (tried on Ubuntu 24.04), about 4 GB of free space and one download of 530 MB.

    sudo apt install qemu-system-arm qemu-system-gui e2fsprogs binutils unzip curl python3
    sh start.sh

The first time it gets Google's and Ubuntu's files, checks them and makes the disks. Then a window opens with a menu, also without any mods. `sh start.sh --big` makes the window larger.

| Goggles N3 | Mouse | Keys |
|---|---|---|
| 5D button | the round pad beside the picture | arrow keys, Enter = OK |
| Back button | BACK | Esc |
| Power | hold Power for 2 seconds: off | type `off` in the terminal |

Home screen: OK or right = menu, up = camera settings, down = shortcuts, left = Tinkerglass. The menu and Tinkerglass's pages can be clicked too.

`my-goggles` is one pretend pair of goggles and keeps what you install; delete it for new ones. In the terminal you can type shell commands that run inside, or `key BACK`, `shot picture.png`, `cut` (pulls the battery), `off`.

## Mods

Put zips into the folder `mods`, packed as they are, and run `sh start.sh` again:

1. **Tinkerglass built for Goggles N3, firmware 01.00.1500.** On 30 December 2026 there is no finished release of it (0.4.0 does not know these goggles). Whoever can build it runs `pnpm tg dev build --platform=zv300` in its newest source, which makes the zip in `out/`. The normal `tinkerglass-0.4.0.zip` is for Goggles 3 and is refused here.
2. **Mods made for Goggles N3** (their zip lists `zv300`). Others are refused with a message.

The mods are there about a minute after "Ready": the top line changes to "Tinkerglass is running", and "tinkerglass" stands at the top of the main menu (Goggles N3 have no "More" menu). Wait for that before you press BACK: **BACK during start-up skips the mods**, as on real goggles.

Tried so far: Tinkerglass's source of 30 December 2026 (225afd6) with its Background mod.

**Mods that bring their own radio program** (analog, HDZero, Walksnail receivers and others) need the radio chip. There is none here. They may open, but they can't receive anything, and none has been tried on this N3 version.

## As a USB device

New in Update 4. The pretend goggles can be plugged into a computer as a USB device, so that an installer finds them like real ones and you can practise an install, or test your installer, with no risk. It is off at first: set `usb = yes` in `settings.txt` (or start with `--usb`). No real USB port is touched: it goes by USB/IP, a protocol that is part of Linux.

**Unplug your real goggles first**, so that an installer can't pick the wrong ones. The pretend ones show a serial number that begins with `EMULATOR`.

- **Linux:** in a second terminal `sudo modprobe vhci-hcd`, then the `usbcable.py plug` line that the start prints. Ctrl+C takes them out. To use them without root, add a udev rule for `2ca3` (Goggles 2/Integra ADB mode is `2ca3:0021`).
- **Windows:** install [usbip-win2](https://github.com/vadimgrn/usbip-win2) yourself (a driver by someone else, for Windows 10 1903 or newer; its maker recommends a restore point first, and USB devices restart while it installs). After that the emulator plugs itself in. In a Windows 11 virtual machine (usbip-win2 0.9.8.1, platform-tools 37.0.3, QEMU 11.2.0), the full Goggles N3 emulator built from this source with `usb = yes` passed: it came up as `2ca3:0020` with `rndis,mass_storage,bulk,acm,adb`, Windows showed the ADB/BULK interfaces as OK, and `adb devices -l` and `adb shell` worked (`sys.usb.state` = `rndis,mass_storage,bulk,acm,adb`, `ro.product.device` = `e3t_zv300`). A clean Windows PC may also need the ADB/WinUSB driver.
- **Mac:** we know of no USB/IP program for it.

They come with adb already on, which is simpler than on real ones. Tried on a Linux test computer, 1 January 2027: the computer sees them, and Google's adb opens a shell and copies files both ways. **Tinkerglass's installer finds them but can't install yet:** on an N3 it first loads a changed copy of the goggles' own SELinux policy, and that file is DJI's, so it is not in here. It stops there and changes nothing. Over USB, use the Goggles 3 emulator to practise; here, put the zips into `mods`.

**What it is not:** only what an installer needs is there, not the goggles' network, SD card or serial port over USB. The answers on DJI's own interface are ours, made from what Tinkerglass's public source reads, and never compared with real goggles. An install that works here is no proof that it works on real goggles. The pipes in place of the kernel's USB files are an idea from [tgemu](https://github.com/tinkerglass-org/tgemu). Code: `usbcable.py`, `src/usb.c`.

## Live video

The emulator can show a live picture that this computer already has, where DJI's own live picture would be.

**From a drone, with [Open58](https://github.com/fredericktky/Open58) and its USB adapter (analog or HDZero):** start Open58, watch a channel there, then start the emulator. The picture comes by itself (`live = open58` in `settings.txt`). Close Open58's own page if this computer is slow.

**From an HDMI capture device or any app:** `live = window NAME` shows the window with NAME in its title. `live = screen` shows the main screen, `live = camera NAME` opens a capture device directly (needs ffmpeg).

While the goggles run, type the same after the word `live`: `live window OBS`, `live off`. `live` alone says what is shown and how many pictures a second arrive.

**What this is, honestly:** with `open58`, `window`, `screen` and `camera` the computer receives and decodes, and the goggles only show the finished picture, close to real time. A mod in the goggles is not tested by that. Of HDZero, only the picture comes over, not the flight data that Open58 draws on top; `live window Open58` should bring that too (not tried). Tried with made-up signals: analog 18, HDZero 11, a video file 25 to 29 pictures a second. Not yet tried on real Windows or with a real adapter plugged in. The emulator only receives.

## Your own programs and recordings

Put files into the folder `files`. At the next start they are in `/tmp/inbox` inside the goggles (read-only; copy a program to `/data/local/tmp` and `chmod 755` it). Type commands in the terminal.

## What is confirmed for Goggles N3, and what is not

There were no Goggles N3 here to compare with. "Confirmed" means that Tinkerglass's authors measured it on real ones and wrote it down.

| Part | State |
|---|---|
| Android 9, 64-bit ARM, model names, firmware build 10.00.69.07 (01.00.1500) | confirmed by Tinkerglass |
| Button codes, install under /vendor, start through the saved command | confirmed by Tinkerglass |
| Start at power-on loads a changed SELinux policy instead of writing to memory | the order of steps is confirmed by Tinkerglass; the policy file itself is a stand-in, so a real policy problem can't show here |
| No More menu, "tinkerglass" at the top of the main menu | confirmed by Tinkerglass |
| Menu names and gestures on the home screen | from DJI's manual. Look and order are our own, and several settings inside the pages are carried over from Goggles 3 |
| 60 Hz | from DJI's data sheet; the exact panel numbers are guessed |
| How the saved command is read and deleted, files the start depends on, screen library | carried over from our Goggles 3 emulator, not checked for Goggles N3 |
| Memory, kernel, speed | different: 2 GB here, kernel 6.8, much slower |
| Radio, video decoder chip, head tracking, USB, sound | missing |
| Older firmware 01.00.0900, where Tinkerglass installs differently | not imitated |
| Battery, fan and temperature readings | made up |

**A mod that works here is NOT proven safe on real goggles.** A mod that fails here is a good reason not to install it.

## Tests

`python3 g3install.py FILES/full ZIP...` makes the install files, then `python3 tests/start.py good FILES` installs them, starts twice with the battery pulled in between and holds BACK at power-on. The programs are called g3... because they are shared with our Goggles 3 emulator.

## Licences

- Everything here is MIT (`LICENSE-MIT.txt`), except `src/sdcap.c` (builds on [OpenOFDM](https://github.com/OpenOFDM/openofdm)) and `g3install.py` (follows Tinkerglass's installer), both AGPL-3.0-or-later. `bin/` is `src/` compiled with the Android NDK (`build.sh`). `src/font.h` is drawn from DejaVu Sans (`FONT-LICENSE.txt`).
- Not in this package, `setup.sh` gets them from their makers: the Android 9 system image from Google, under [its terms](https://developer.android.com/studio/terms), and Ubuntu's kernel 6.8 (GPL-2.0, [source](https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166)).
- Facts about Goggles N3 come from [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and DJI's manual. Thank you. None of their code is in here, except that `g3install.py` follows Tinkerglass's installer.
