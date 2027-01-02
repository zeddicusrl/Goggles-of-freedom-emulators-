# Goggles Integra emulator, Update @U@

A pretend pair of DJI Goggles Integra on a computer. Try a mod in it before it goes on real goggles. Nothing here touches real goggles, and there is **none of DJI's software** in it.

Unofficial. Not made, checked or supported by DJI or by the authors of any mod.

**First version, for people who port mods.** It is our Goggles 2 emulator with the Integra's names, buttons and menu. Several facts about the Integra are not public; [the list](#what-is-confirmed-and-what-is-a-guess) says which are guesses. No mod has been tried in it yet.

![The menu of the Goggles Integra emulator](emulator-overview.png)

## Start it

You need Linux (tried on Ubuntu 24.04), about 4 GB of free space and one download of 530 MB.

    sudo apt install qemu-system-arm qemu-system-gui e2fsprogs binutils unzip curl python3
    sh start.sh

The first time it gets Google's and Ubuntu's files, checks them and makes the disks. Then a window opens with a menu, also without any mods. `sh start.sh --big` makes the window larger.

| Goggles Integra | Mouse | Keys |
|---|---|---|
| 5D button | the round pad beside the picture | arrow keys, Enter = OK |
| Back button | BACK | Esc |
| Power | hold Power for 2 seconds: off | type `off` in the terminal |

Home screen: OK or right = menu, up = camera settings, down = shortcuts (as in DJI's manual); left = Tinkerglass, if it is installed (our choice). The menu can be clicked too.

`my-goggles` is one pretend pair of goggles and keeps what you install; delete it for new ones. In the terminal you can type shell commands that run inside, or:

| Command | What it does |
|---|---|
| `key BACK` | a button; also OK, UP, DOWN, LEFT, RIGHT |
| `hold 3` | holds OK for 3 seconds; `hold BACK 3` holds that button |
| `push FILE /data/x`, `pull /data/x FILE` | copies a file in or out while the goggles run |
| `shot picture.png` | saves the picture |
| `radio` | says what the pretend radio is doing |
| `cut` | pulls the battery and puts it back |
| `off` | switches off |

## Settings

The file `settings.txt` is read at every start:

- `build = 10.00.81.98`: the number in `ro.dji.build.version`. Nobody has published the Integra's. If your mod checks it, put the right one here.
- `adb = yes`: the adb program of this computer reaches the pretend goggles, as `emulator-5554` (the start says which). `shell`, `push`, `pull`, `exec-out` and `forward` to tcp ports are there; `reboot` and `remount` are not. Only this computer can connect, and there is no password. Name the target, for example `adb -s emulator-5554 shell`, so that a script never picks real goggles on the USB cable. `getprop ro.serialno` says `EMULATOR-INTEGRA`.
- `live = ...`: live video, see below.
- `slow = yes`: a second in the goggles lasts as long as this computer needs for it. Heavy video programs then keep up, and everything takes longer.

## Mods

- **Your own programs and installers:** use `push`, adb, or put files into the folder `files`; at the next start they are in `/tmp/inbox` inside the goggles (read-only; copy a program to `/data/local/tmp` and `chmod 755` it).
- **Tinkerglass:** on 31 December 2026 there is none for the Integra. If somebody builds one for the platform `zv901`, its zip goes into the folder `mods`, together with mods whose zips list `zv901`. Others are refused with a message. We assume that it would install into `/data`, as on Goggles 2.
- **HaloOS** has an Integra version for testers. We don't have it, so it was not tried.

## The pretend radio

A USB device inside the goggles (`2ca3:5002`, shell on interface 6, samples on interface 10) that behaves like the radio of **Goggles 2** as Naco described it. The Integra has the same kind of radio, called Pigeon, with files of the same names and layout. That its commands and timing are the same is our assumption.

It needs none of DJI's files: **any bytes are taken as firmware**, and nothing of them is run. Never put real radio images in here. On a real Integra the radio's files are locked with another key than on Goggles 2, so **a radio image made for Goggles 2 can't be expected to work there. That does not show here.**

| Command | What it does |
|---|---|
| `radio channel 5917` | the MHz the signal is on (5917 = R8 at power-on). On other channels there is noise |
| `radio signal /data/x.bin` | plays a recording in Naco's format, in a loop; `radio signal made-up` goes back to the test picture |
| `radio antennas 26 22 15 off` | how strong each of the four antennas is, in dB over the noise; only for programs that use `pigeon_raw4` |
| `radio quick on` | reset and loading wait a tenth of the time; `off` = as on Goggles 2 |

A recording that is there at every start: put it into `files` as `radio-5732.bin`; the number is its MHz. `tools/iqconv.py radio-g2` makes one from a TP-Link recording (needs numpy). **New in Update 2:** `pigeon_raw4` sends the raw samples of all four antennas, as Naco built it for Goggles 2. At full speed only on a Mac in the fast mode (Naco, Goggles 2); in the slow mode at a bit under half of real speed. `pigeon_tune`, `pigeon_iq_direct` and `pigeon_raw4` in the radio's shell are our own stand-ins: uploaded ones must be there, but are not run.

## As a USB device

New in Update 3. The pretend goggles can be plugged into a computer as a USB device, so that an installer finds them like real ones and you can practise an install, or test your installer, with no risk. It is off at first: set `usb = yes` in `settings.txt` (or start with `--usb`). No real USB port is touched: it goes by USB/IP, a protocol that is part of Linux.

**Unplug your real goggles first**, so that an installer can't pick the wrong ones. The pretend ones show a serial number that begins with `EMULATOR`.

- **Linux:** in a second terminal `sudo modprobe vhci-hcd`, then the `usbcable.py plug` line that the start prints. Ctrl+C takes them out. To use them without root, add a udev rule for `2ca3` (Goggles 2/Integra ADB mode is `2ca3:0021`).
- **Windows:** install [usbip-win2](https://github.com/vadimgrn/usbip-win2) yourself (a driver by someone else, for Windows 10 1903 or newer; its maker recommends a restore point first, and USB devices restart while it installs). After that the emulator plugs itself in. In a Windows 11 virtual machine (usbip-win2 0.9.8.1, platform-tools 37.0.3, QEMU 11.2.0), the full simulated Goggles Integra emulator built from this source with `usb = yes` passed: it came up as `2ca3:0021` with `uvc,bulk,adb`, Windows showed the ADB/BULK interfaces as OK, and `adb devices -l` and `adb shell` worked (`sys.usb.state` = `uvc,bulk,adb`, `ro.product.device` = `e3t_zv901`). A clean Windows PC may also need the ADB/WinUSB driver.
- **Mac:** we know of no USB/IP program for it.

They come with adb already on, which is simpler than on real ones. Tried on a Linux test computer, 1 January 2027: the computer sees them, and Google's adb opens a shell and copies files both ways. Tinkerglass's web installer went through on our Goggles 3 emulator; **it has not been tried on these**, and its public version only knows the Goggles 3 and N3.

**What it is not:** only what an installer needs is there, not the goggles' network, SD card or serial port over USB. The answers on DJI's own interface are ours, made from what Tinkerglass's public source reads, and never compared with real goggles. An install that works here is no proof that it works on real goggles. The pipes in place of the kernel's USB files are an idea from [tgemu](https://github.com/tinkerglass-org/tgemu). Code: `usbcable.py`, `src/usb.c`.

## Live video

The emulator can show a live picture that this computer already has, where DJI's own live picture would be.

**From a drone, with [Open58](https://github.com/fredericktky/Open58) and its USB adapter (analog or HDZero):** start Open58, watch a channel there, then start the emulator. The picture comes by itself (`live = open58` in `settings.txt`).

**From an HDMI capture device or any app:** `live = window NAME` shows the window with NAME in its title. `live = screen` shows the main screen, `live = camera NAME` opens a capture device directly (needs ffmpeg). While the goggles run, type the same after the word `live`: `live window OBS`, `live off`.

The computer receives and decodes, and the goggles only show the finished picture. A mod in the goggles is not tested by that.

## What is confirmed, and what is a guess

There was no Integra here to compare with. "Confirmed" means that somebody else read it from a real one and wrote it down.

| Part | State |
|---|---|
| Model `e3t_zv901`, Android 9 (SDK 28), Android build 39158, firmware 01.11.0000 | confirmed, read from a real Integra (OpenDJI's notes) |
| Radio: Pigeon, files in `/vendor/modem_firmware/pigeon`, size of `bootarea.img` | confirmed, same source |
| 5D button and Back button, no touchpad; what they do on the home screen; names in the menu, no More menu | DJI's manual. Settings inside the pages are carried over from Goggles 2, the look is our own |
| 1920x1080, up to 100 Hz | DJI's data sheet. The exact panel numbers (100.08 Hz) are those of Goggles 2 |
| `ro.dji.build.version` 10.00.81.98 | **guess**: Goggles 2's number with the same Android build |
| Button codes (BACK 158, OK 28 on event0; up 108, down 103, left 106, right 105 on event3) | **guess**: those of Goggles 3 and N3, which have the same button |
| Where mods install (`/data`), the start through the saved command, DJI's service names, menu layer 5 and video layer 4, screen library | **guess**: as on Goggles 2 |
| Radio's USB numbers, commands, timing and its four antenna streams | **guess**: as on Goggles 2 |
| Address of the kernel's SELinux word | not known, so that memory reads 0. A mod that uses the Goggles 2 address finds nothing there |
| Memory (2 GB here), kernel (6.8 here), speed | different from real ones. Much slower |
| Video decoder chip, head tracking, sound | missing |
| Battery and temperature readings | made up |

**A mod that works here is NOT proven safe on real goggles.** A mod that fails here is a good reason not to install it.

Tried on 1 January 2027 (Update 2), on Linux: start, buttons and menu, the radio's start and reset, and four battery pulls during start-up, after which the goggles started with clean disks. `python3 tests/integra.py PICTURES_FOLDER` repeats it (needs a screen).

**Do you have an Integra?** What helps most: `getprop ro.dji.build.version`, `getevent -lp`, and which code each button sends. The whole list, with the commands: [checklist](https://github.com/zeddicusrl/goggles-of-freedom-emulators-/blob/main/Goggles%20Integra/REAL-INTEGRA-CHECKLIST.md).

## Licences

- Everything here is MIT (`LICENSE-MIT.txt`), except `src/sdcap.c` (builds on [OpenOFDM](https://github.com/OpenOFDM/openofdm)) and `g3install.py` (follows Tinkerglass's installer), both AGPL-3.0-or-later. `bin/` is `src/` compiled with the Android NDK (`build.sh`). `src/font.h` is drawn from DejaVu Sans (`FONT-LICENSE.txt`). The licences of the test programs in `signals/` are in that folder.
- Not in this package, `setup.sh` gets them from their makers: the Android 9 system image from Google, under [its terms](https://developer.android.com/studio/terms), and Ubuntu's kernel 6.8 and six of its modules (GPL-2.0, [source](https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166)).
- Facts about the Integra come from [OpenDJI](https://github.com/LAP87/OpenDJI)'s notes and DJI's manual; facts about Goggles 2 from LAP87's pull request 266 to [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and the notes of Naco (nacofpv). Thank you. None of their code is in here, except that `g3install.py` follows Tinkerglass's installer.
