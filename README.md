# Goggles of Freedom: emulators and tools

*No rush here. We go at the speed of discovery.*

**Emulators:** a pretend pair of goggles on your computer: DJI Goggles 3, Goggles 2, N3, Integra and [FPV Goggles V2](#fpv-goggles-v2-new), and [HDZero and Ascent goggles](#hdzero-and-ascent-goggles-new). Also an open [Avatar receiver](#avatar-sbc-vrx-receiver-new-first-version). Try a mod in it before it goes on real goggles: install it, start it, pull the battery, see what happens.

**Tools:** [Black Hole Tools](Black%20Hole%20Tools/) and the [Goggles Input Analyzer](Goggles%20Input%20Analyzer/) for recordings, logs and antennas, [further down](#tools).

Unofficial. Not made, checked or supported by DJI, HDZero, Caddx, fpvOS or by the authors of any mod. There is no DJI software in here.

![The Goggles 3 emulator](source/emulator-overview.png)

## Emulators

**The WINDOWS REAL tag** says what has really run on a real Windows PC, and which update that was:

- ![Windows real: yes](source/tags/windows-real.svg) the zip you download here ran on one.
- ![Windows real: an older update](source/tags/windows-real-older.svg) an older update ran on one. The newest has not yet.
- ![Windows real: not yet](source/tags/windows-real-not-yet.svg) only tried on Linux so far.

It means: started, and showed its menu, a video file or a mod, on one Windows 11 PC. It does not mean every feature was tried there. [What ran, and how fast](#real-windows-pc-what-ran-and-how-fast)

The newest version for each pair of DJI goggles, each in its own folder:

| | Windows | Ran on a real Windows PC | Mac (new) | Linux | Version | How to |
|---|---|---|---|---|---|---|
| [Goggles 3](Goggles%203/) | [Windows](Goggles%203/Goggles%203%20Emulator%20-%20Windows%20-%20Update%2013.zip) | ![Windows real: an older update](source/tags/windows-real-older.svg) Update 12 | [Mac](Goggles%203/Goggles%203%20Emulator%20-%20Mac%20-%20Update%2013.zip) | [Linux](Goggles%203/Goggles%203%20Emulator%20-%20Linux%20-%20Update%2013.zip) | Update 13: [Bluetooth controllers](#bluetooth-controllers-new-in-goggles-3-update-13), pretend ones and your own. Since Update 12: [Walksnail Avatar with open-avatar](#walksnail-avatar-with-open-avatar-new-in-goggles-3-update-12) on the pretend radio. Since Update 11: shows up as a [USB device](#plug-the-pretend-goggles-into-a-computer-new), so that installers can be practised. Since Update 10: cancelling large radio transfers no longer crashes a Mac in fast mode; flight data and camera from tgemu. Since Update 9: Themes and the newest Analog mod run, memory like real goggles; OpenIPC, Avatar, HDZero, Ascent, live video | [readme](source/README.md) |
| [Goggles 2](Goggles%202/) | [Windows](Goggles%202/Goggles%202%20Emulator%20-%20Windows%20-%20Update%2010.zip) | ![Windows real: an older update](source/tags/windows-real-older.svg) Update 7 | [Mac](Goggles%202/Goggles%202%20Emulator%20-%20Mac%20-%20Update%2010.zip) | [Linux](Goggles%202/Goggles%202%20Emulator%20-%20Linux%20-%20Update%2010.zip) | Update 10, now also as a [USB device](#plug-the-pretend-goggles-into-a-computer-new); live video, pretend radio with the raw samples of four antennas (by Naco), flight data and camera from tgemu | [readme](source/g2/README.md) |
| [Goggles N3](Goggles%20N3/) | [Windows](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Windows%20-%20Update%204.zip) | ![Windows real: an older update](source/tags/windows-real-older.svg) Update 3 | [Mac](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Mac%20-%20Update%204.zip) | [Linux](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Linux%20-%20Update%204.zip) | Update 4, now also as a [USB device](#plug-the-pretend-goggles-into-a-computer-new); live video | [readme](source/n3/README.md) |
| [Goggles Integra](Goggles%20Integra/) (new, first version) | [Windows](Goggles%20Integra/Goggles%20Integra%20Emulator%20-%20Windows%20-%20Update%203.zip) | ![Windows real: not yet](source/tags/windows-real-not-yet.svg) | [Mac](Goggles%20Integra/Goggles%20Integra%20Emulator%20-%20Mac%20-%20Update%203.zip) | [Linux](Goggles%20Integra/Goggles%20Integra%20Emulator%20-%20Linux%20-%20Update%203.zip) | Update 3, now also as a [USB device](#plug-the-pretend-goggles-into-a-computer-new); pretend radio (also four antennas, by Naco), live video; for people who port mods, no mod tried in it yet | [readme](source/integra/README.md) |
| [FPV Goggles V2](FPV%20Goggles%20V2/) (new) | [Windows](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Windows%20-%20Update%201.zip) | ![Windows real: yes](source/tags/windows-real.svg) Update 1, menu only | [Mac](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Mac%20-%20Update%201.zip) | [Linux](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Linux%20-%20Update%201.zip) | Update 1, pretend radio, runs Tinker V2 | [readme](source/v2/README.md) |

On the page that opens, press the download button. Unpack the zip, then start `START.bat` on Windows, `bash START.command` in Terminal on a Mac, or `sh start.sh` on Linux. The first start downloads about 530 MB (FPV Goggles V2: 350 MB) from Google and Ubuntu, on Windows also QEMU and Python. Put mods' zips into the folder `mods`.

### Plug the pretend goggles into a computer (new)

Set `usb = yes` in `settings.txt`, and the computer sees a pair of goggles on USB. Practise an install, or test your own installer, with no goggles at risk.

![Tinkerglass's web installer, built from its public source, after installing on the pretend Goggles 3](source/usb-web-install.png)

| Tried on a Linux test computer | Goggles 3 | N3 | Goggles 2, Integra |
|---|---|---|---|
| The computer sees the goggles, adb works | yes | yes | yes |
| [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass)'s web installer, built from source | installs, starts, and is back after a restart | no: stops at a step that needs a file of DJI's | not supported by it yet |
| [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv)'s PC helper, built from source | finds the goggles; no more was tried | not tried | not tried |

- **Linux:** most kernels have what it needs (`vhci-hcd`). **Windows:** needs the driver [usbip-win2](https://github.com/vadimgrn/usbip-win2), by someone else. LAP87 got the cable part working in a Windows 11 virtual machine; **the full emulator has not been tried this way on Windows yet.** **Mac:** we know of no program for it.
- Unplug real goggles first. A good install here is no proof for real goggles.
- [How to, and what is pretended](source/README.md#as-a-usb-device)

### Mac versions (new, please try them)

All except the Integra one started on GitHub's own Macs (M1, macOS 15 and 26), drew their picture and came back after a pulled battery. Those Macs can't run the fast mode, so **the fast mode, clicking and live video have not been tried on a Mac.** Please tell us what happens, good or bad.

- **Apple chip, macOS 15 or newer:** the goggles' programs run on the Mac's own processor. Naco found that this works: Goggles 2 started in 3 seconds. If it fails, the emulator changes to the slow mode by itself. FPV Goggles V2 and HDZero always use the slow mode.
- **Before the first start:** [Homebrew](https://brew.sh). The emulator then gets QEMU with it, after asking you.
- **How:** open Terminal, type `bash` and a space, drag `START.command` into the window, press Enter. macOS blocks a double-click until you allow it.
- **Missing:** `live window` (use `live screen` or `live open58`).
- The same goggles as in the Windows zip with that number, byte for byte.

### Pretend radio: OpenIPC and analog mods (new, Goggles 3)

Mods that receive with the goggles' own radio can now run from start to picture. They reset the radio, load their receiver into it, tune, search and decode:

![The Analog mod finds and shows a made-up drone; Falcon and OpenIPC mabur show a made-up OpenIPC signal](source/pretend-radio.png)

- **OpenIPC:** type `live openipc`, then open [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon) in the menu. The made-up signal comes with the emulator. [OpenIPC mabur](https://github.com/mikecarr/tinkerglass-mod-openipc-mabur) showed it too, in our own build.
- **Analog:** `live radio FILE` puts a recording on the air. The [Analog mod](https://github.com/tinkerglass-org/tinkerglass-mod-analog) finds the channel in its search and shows the picture.
- **Pretended:** the radio and the signal. What a mod loads into the radio's own processor is only counted, never run. So it says nothing about range, heat or a wrong radio image.
- **Slow motion:** 30 to 90 times slower than real.
- **Not tested:** this on real Windows, real OpenIPC recordings. Short raw ones would help. [Notes](source/SIGNAL-NOTES.md)

### Bluetooth controllers (new in Goggles 3 Update 13)

For mods that use a game controller over the goggles' own Bluetooth, or that read DJI's controller. The pretend goggles get a Bluetooth chip with three pretend controllers near it: an ELRS joystick, an Xbox controller and a plain gamepad. DJI's own controller is pretended too.

![skermiebro's controller mod in the emulator, with the pretend ELRS joystick](source/bluetooth-controller.png)

- **Your own controller moves them:** connect it to the computer as usual, by cable or Bluetooth, start the emulator, move a stick. Windows and Linux. Without one they move by themselves, or type `controller lx=50 a=1`.
- **Runs here:** [skermiebro's controller mod](https://github.com/skermiebroTech/tinkerglass-mod-btcontroller-POC), a proof of concept: it searches, pairs and shows the sticks. Also [Riebart's readers](https://github.com/Riebart/dji-fpv-rc-3) of DJI's controller.
- **Pretended:** the chip and the controllers. Nothing is sent over the air, so it says nothing about range, delay, or pairing with a real controller.
- **Not tested:** a real controller on the computer (only a made-up one), real Windows, a comparison with real goggles. [How it works](source/README.md#bluetooth-controllers)

### Walksnail Avatar with open-avatar (new in Goggles 3 Update 12)

[open-avatar](https://github.com/Rockthecasbahh/open-avatar) by Rockthecasbahh brings its own radio program for the goggles' radio. The emulator now answers it and plays a Walksnail Moonlight VTX on the other end. The mod scans, calls the VTX, links, changes to the 40 MHz channel and shows the picture:

![open-avatar's page in the menu, and the picture of the made-up VTX](source/open-avatar.png)

- **How:** its zip and a Tinkerglass newer than 0.4.0 in `mods`, ffmpeg on this computer, `slow = yes` in `settings.txt`. Type `live moonlight`, then More, open-avatar, Start. About a minute to the first picture, then about ten times slower than real. `hold BACK 10` leaves it.
- **Try a lost signal:** `live off` switches the VTX off, `live moonlight` on again.
- **Pretended:** the radio, the VTX and the video chip. The mod's radio and DSP programs are counted, never run. So it says nothing about real reception, range, heat or sending, and binding can't be tried.
- Ran on a real Windows PC ([result](#goggles-3-update-12-with-open-avatar)). **Not tested:** this on a Mac.

### Avatar video from the mod's own menu (Goggles 3)

Open [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv) from the goggles' menu. It looks for the VTX, connects and shows moving video:

![Kookaburra opened from the menu, looking for the VTX, and showing video](source/avatar-from-the-menu.png)

- **Pretended:** the signal, the radio, the VTX and the video chip. The mod's menu, messages and decoder are its own. It says nothing about range, heat or real goggles.
- **Slow motion:** 1 to 2 pictures a second, about 40 times slower than real. [Where the time goes, and ideas](source/WHERE-THE-TIME-GOES.md). Yours are welcome.
- You need Kookaburra's zip, a Tinkerglass newer than 0.4.0 (both have to be built from source for now) and ffmpeg. The first picture takes two to three minutes, later ones less.
- PC Display and other mods can now show H.265 video too, through the pretend video chip.

**Other people's projects**, with links and credit: [RELATED.md](RELATED.md). Lots of people are at it.

### Goggles Integra (new, first version)

![The menu of the Goggles Integra emulator](source/integra/emulator-overview.png)

Made from our Goggles 2 emulator, because the Integra has the same kind of radio (Pigeon), the same screen and the same Android inside. It has the 5D button instead of a touchpad.

- Confirmed on a real Integra by [OpenDJI](https://github.com/LAP87/OpenDJI): model name, Android build, firmware 01.11, kind of radio.
- **Guessed, as on other goggles:** the build number, the codes the buttons send, where mods install, how the radio answers. [The whole list](source/integra/README.md#what-is-confirmed-and-what-is-a-guess)
- **A radio image made for Goggles 2 can't be expected to work on a real Integra**: its files are locked with another key. That does not show here.
- Started and tested on Linux only. No mod has been tried in it yet.
- **Have a real Integra?** [This checklist](Goggles%20Integra/REAL-INTEGRA-CHECKLIST.md) only reads, and shows us where we guessed wrong.

### FPV Goggles V2 (new)

The older DJI goggles for Air Unit, Vista and FPV Drone, with WTFOS's mod loader inside. The first mod in them is [Tinker V2](https://github.com/neonlightzz/tinkerv2) by NeonLightzz: analog video with the goggles' own radio, no extra hardware.

![Tinker V2 in the FPV Goggles V2 emulator, with our test picture](source/v2/emulator-overview.png)

- Tinker V2's zip runs unchanged: installer, menu entry, channel scan, colour picture on PAL and NTSC. Two pretend transmitters send a test picture. Get the zip from its page, it is not in here.
- Leaving, a crash, a hang and a pulled battery were tried: the goggles' menu came back each time.
- Ran for an hour on a real Windows PC ([results](#real-windows-pc-what-ran-and-how-fast)): the menu, not Tinker V2. Never compared with real goggles.
- **Tinker V2's kernel module is replaced by ours**, because it fits only DJI's kernel. A fault in it would not show here.
- **Slow motion:** about 5 times slower than real.
- [What is real in it and what is not](source/v2/README.md)

### HDZero and Ascent goggles (new)

Emulators of the goggles themselves, running their own open programs:

| | Windows | Ran on a real Windows PC | Mac (new) | Linux | Version | How to |
|---|---|---|---|---|---|---|
| [HDZero Goggle, Goggle 2, BoxPro](HDZero%20Goggles/) | [Windows](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Windows%20-%20Update%202.zip) | ![Windows real: yes](source/tags/windows-real.svg) Update 2 | [Mac](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Mac%20-%20Update%202.zip) | [Linux](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Linux%20-%20Update%202.zip) | Update 2 | [readme](HDZero%20Goggles/README.md) |
| [Ascent Goggles with fpvOS](Ascent%20Goggles/) | [Windows](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Windows%20-%20Update%201.zip) | ![Windows real: yes](source/tags/windows-real.svg) Update 1 | [Mac](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Mac%20-%20Update%201.zip) | [Linux](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Linux%20-%20Update%201.zip) | Update 1 | [readme](Ascent%20Goggles/README.md) |

![HDZero and Ascent goggles in the emulator](source/brand-goggles/overview.png)

- Menus, buttons and a test picture work. You can run your own build of the goggles' program.
- Ran for an hour on a real Windows PC ([results](#real-windows-pc-what-ran-and-how-fast)). Never compared with real goggles.
- No radio, no recording, no heat. Slow: 5 to 15 pictures a second.
- The Ascent one runs fpvOS, not the software Caddx sells the goggles with.
- The first start downloads about 100 MB from Ubuntu, on Windows also QEMU and Python.
- [Notes: how they work, what was tested, what doesn't work, and why there is no Walksnail one yet](source/brand-goggles/NOTES.md)

![A real recording from a small analog drone in both emulators](source/brand-goggles/christmas-tree.png)

The picture is a real analog recording, decoded on a computer and shown with `live file`. [Try it with the sample video](Sample%20video/).

### AVATAR-SBC-VRX receiver (new, first version)

[AVATAR-SBC-VRX](https://github.com/Fire18Parrot/AVATAR-SBC-VRX) by Fire18Parrot is a free, open receiver for Walksnail Avatar and analog video on a small computer board. This emulator runs its real screen program, unchanged: menu, flight display and picture placing, without the board.

![The receiver's menu, and a real analog recording as its picture](source/brand-goggles/avatar-sbc-overview.png)

[Windows](AVATAR-SBC-VRX%20Receiver/AVATAR-SBC-VRX%20Emulator%20-%20Windows%20-%20Update%201.zip) | [Linux](AVATAR-SBC-VRX%20Receiver/AVATAR-SBC-VRX%20Emulator%20-%20Linux%20-%20Update%201.zip) | Update 1 | [readme](AVATAR-SBC-VRX%20Receiver/README.md) | ![Windows real: not yet](source/tags/windows-real-not-yet.svg)

- **This is not the menu of Walksnail's own goggles.** That one is closed.
- **No radio:** signal, binding and channels show made-up values. Nothing is received or decoded. No recording.
- You can change the menu's code and run your own build in it.
- Slow: 5 to 8 pictures a second. Tested on Linux only, **not yet on a real Windows PC.**

### HDZero, Avatar and Ascent signals (Goggles 3)

Raw HDZero, Walksnail Avatar and Caddx Ascent signals can be fed into the pretend goggles, where a mod's own decoder has to make a picture of them. For people who build or improve a decoder: no goggles, radio or drone needed.

![HDZero, Avatar and Ascent test signals decoded in the emulator](source/three-signals.png)

- Type `live ascent`, `live hdzero` or `live avatar` while the emulator runs. Ascent works by itself (needs ffmpeg on your computer). HDZero needs OpenOFDM's zip, Avatar needs Kookaburra's program.
- **Slow motion:** Ascent about 7 times slower than real, Avatar 60 to 100, HDZero about 90.
- **Only made-up signals so far**, no real recording of these three. The radio part of a mod is not tested.
- [Notes: how it works, what was tested, what is missing](source/SIGNAL-NOTES.md). Short real recordings would help most.

### Pretend radio for Goggles 2 (new)

A USB device inside the goggles that answers the way the Goggles 2 radio does, for testing mods that load their own receiver over USB. Built from Naco's description of the radio, published with Naco's OK. None of Naco's code and none of DJI's files are in it. It was tested with Naco's analog mod in Update 5; Naco ran a newer version of it in Update 7 on an M2 Mac: picture, menu, scan and tuning work. Update 8 has Naco's fix for a crash when that mod stops ([pull request 6](https://github.com/zeddicusrl/Goggles-of-freedom-emulators-/pull/6)). Update 9 can also send the signal of all four antennas as raw samples ([pull request 7](https://github.com/zeddicusrl/Goggles-of-freedom-emulators-/pull/7), by Naco). [How to use it](source/g2/README.md#the-pretend-radio).

### Live video (Goggles 3, Goggles 2 and N3)

The goggles can show a live picture that your computer receives: from [Open58](https://github.com/fredericktky/Open58) with its USB adapter (analog or HDZero), from the window of an HDMI capture device, or the whole screen. Start Open58, watch a channel, start the emulator.

- **Untested with a real adapter running live and on real Windows.** Made-up signals gave 18 pictures a second for analog and 11 for HDZero on Linux.
- Your computer decodes the signal, the goggles show the finished picture. So this doesn't test a mod.
- On Goggles 3, `live signal` feeds the raw analog signal to the goggles' own Analog mod instead. It decodes in slow motion, about 8 times slower than real. Tried with a [real recording of a drone](source/real-analog-recording.png).

### Real Windows PC: what ran, and how fast

**These speeds were measured while the PC was busy.** Other long tests kept its processor close to 100 % the whole time, so an idle PC may be faster. Take them as "at least this", not as the best it can do.

One Windows 11 PC (Intel i9-12900KS), 31 December 2026 and 1 January 2027. A recorded video file was played with `live file`: the PC decodes it, the goggles show it. Pictures a second:

| Emulator | On its own, next to the other tests | One hour or more | At the same time |
|---|---|---|---|
| Goggles 3 Update 7 | 22 to 28 | passed, typically 24 | nothing else of ours |
| Goggles 3 Update 9 | 22 to 26 | passed, ran 17 hours 46 minutes without an error | nothing else of ours |
| Goggles 2 Update 7 | 22 to 26 | passed, typically 19 | Goggles N3 |
| Goggles N3 Update 3 | 22 to 26 | passed, typically 13 | Goggles 2 |
| HDZero Update 2 (Goggle 2) | 12 to 15 | passed, typically 6 | Ascent, FPV Goggles V2 |
| Ascent Update 1 | 8 to 10 | passed, typically 6 | HDZero, FPV Goggles V2 |
| FPV Goggles V2 Update 1 | menu only, no video | passed | HDZero, Ascent |

#### Goggles 3 Update 12 with open-avatar

Passed on a real Windows 11 PC on 1 January 2027, one run of about 3.5 minutes with the zip you download here. The PC was about half busy with other programs (53 %).

- First start with its downloads through `START.bat`, then Tinkerglass (built from source) and open-avatar 0.9.4 installed.
- open-avatar opened from its menu: picture about 30 seconds after Start, with `slow = yes`.
- The pretend VTX switched off for 15 seconds and on again: picture back in about 10 seconds. BACK leaves the mod, and the normal radio is back.
- Speed: about 10 times slower than real.
- Not tried there: a long run, without `slow = yes`, analog or OpenIPC on the pretend radio.

#### Newest updates waiting for their Windows test

| Update | On a real Windows PC | Result |
|---|---|---|
| Goggles 3 Update 13 | ![Windows real: older](source/tags/windows-real-older.svg) Update 12 | |
| Goggles 2 Update 10 | ![Windows real: not yet](source/tags/windows-real-not-yet.svg) | |
| Goggles N3 Update 4 | ![Windows real: not yet](source/tags/windows-real-not-yet.svg) | |
| Goggles Integra Update 3 | ![Windows real: not yet](source/tags/windows-real-not-yet.svg) | |
| AVATAR-SBC-VRX Update 1 | ![Windows real: not yet](source/tags/windows-real-not-yet.svg) | |

About the finished tests above:

- The emulators that shared an hour shared that busy processor too, which makes those numbers lower still.
- No errors, and `START.bat` worked from a fresh folder. First start: 17 to 38 seconds.
- **Not tried on real Windows:** the newest updates in the list above, other signals on the pretend radios than open-avatar's, raw HDZero, Avatar and Ascent signals, a live USB adapter, most mods.
- **All other speeds on these pages are not from that PC**, unless they say so. They come from a small Linux server (4 cores, 2.6 GHz) or from the Mac of whoever is named there. Don't compare them with this table.

### What you should know

- **A mod that works here is not proven safe on real goggles.** A mod that fails here is a good reason not to install it.
- There is no real radio and no Wi-Fi chip. On Goggles 3 the radio and the video chip are pretended (your computer decodes the video). Heat can't be shown.
- Everything is several times slower than on real goggles.
- Six of the emulators ran for an hour on a real Windows PC, some in an older version than here. [Results and speeds](#real-windows-pc-what-ran-and-how-fast). Goggles 3 Update 12 had a short run there. The newest Goggles 3, Goggles 2, N3, Integra and AVATAR-SBC zips were only tried on Linux.
- Goggles 2, N3 and Integra were never compared with real ones. Their readmes say what is confirmed and by whom.

The emulators' code is in [source](source/); [WORKING-ON-IT.md](source/WORKING-ON-IT.md) says how to change it and make new zips.

## Tools

| Tool | What it does | State |
|---|---|---|
| [Black Hole Analyzer](Black%20Hole%20Tools/analyzer/) | One offline page for raw radio recordings, goggles readings and video. [Get the page](Black%20Hole%20Tools/analyzer/Black%20Hole%20Analyzer.html) | Tested only by us, in Chrome on a computer |
| [Black Hole Recorder](Black%20Hole%20Tools/recorder/) | Tinkerglass mod that records battery, fan, temperatures and antenna strengths that other mods hand in | **Emulator only. Never run on real goggles. Don't fly with it** |
| [Goggles Input Analyzer](Goggles%20Input%20Analyzer/) | One offline page that shows how many dB a new antenna gained or lost. [Get the page](Goggles%20Input%20Analyzer/Goggles%20Input%20Analyzer.html) | No real antenna swap tested yet |
| [Goggles View for OBS](OBS%20Goggles%20View/) (new) | Brings the picture of Open58, a receiver program or a capture device into OBS, with a big SIGNAL LOST when it stops. For recording, not for flying. [Get the zip](OBS%20Goggles%20View/Goggles%20View%20for%20OBS%20-%20Update%202.zip) | ![Windows real: yes](source/tags/windows-real.svg) Update 2, in OBS with a made-up picture. Not with a real receiver |
| [Live look](Black%20Hole%20Tools/live-look/) | Windows script for a live look at signals with a TP-Link adapter and Open58. Receives only | **Never run** |
| [Log format](Black%20Hole%20Tools/log-format/) | The CSV format the tools share, an example and a checker | Tested on a computer |

The two pages: download the `.html` file and open it in Chrome or Edge. Your files stay on your computer.

## Licences and thanks

MIT, except the recorder and some files of the emulator (AGPL-3.0-or-later, GPL-2.0 or GPL-3.0): [LICENSES.md](LICENSES.md).
