# Goggles of Freedom: emulators and tools

**Emulators:** a pretend pair of goggles on your computer: DJI Goggles 3, Goggles 2, N3 and now [FPV Goggles V2](#fpv-goggles-v2-new), and [HDZero and Ascent goggles](#hdzero-and-ascent-goggles-new). Try a mod in it before it goes on real goggles: install it, start it, pull the battery, see what happens.

**Tools:** [Black Hole Tools](Black%20Hole%20Tools/) and the [Goggles Input Analyzer](Goggles%20Input%20Analyzer/) for recordings, logs and antennas, [further down](#tools).

Unofficial. Not made, checked or supported by DJI, HDZero, Caddx, fpvOS or by the authors of any mod. There is no DJI software in here.

![The Goggles 3 emulator](source/emulator-overview.png)

## Emulators

The newest version for each pair of DJI goggles, each in its own folder:

| | Windows | Mac (new) | Linux | Version | How to |
|---|---|---|---|---|---|
| [Goggles 3](Goggles%203/) | [Windows](Goggles%203/Goggles%203%20Emulator%20-%20Windows%20-%20Update%207.zip) | [Mac](Goggles%203/Goggles%203%20Emulator%20-%20Mac%20-%20Update%207.zip) | [Linux](Goggles%203/Goggles%203%20Emulator%20-%20Linux%20-%20Update%207.zip) | Update 7, pretend radio: OpenIPC and analog mods from their own menus; Avatar, HDZero, Ascent, live video | [readme](source/README.md) |
| [Goggles 2](Goggles%202/) | [Windows](Goggles%202/Goggles%202%20Emulator%20-%20Windows%20-%20Update%207.zip) | [Mac](Goggles%202/Goggles%202%20Emulator%20-%20Mac%20-%20Update%207.zip) | [Linux](Goggles%202/Goggles%202%20Emulator%20-%20Linux%20-%20Update%207.zip) | Update 7, live video, pretend radio | [readme](source/g2/README.md) |
| [Goggles N3](Goggles%20N3/) | [Windows](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Windows%20-%20Update%203.zip) | [Mac](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Mac%20-%20Update%203.zip) | [Linux](Goggles%20N3/Goggles%20N3%20Emulator%20-%20Linux%20-%20Update%203.zip) | Update 3, live video | [readme](source/n3/README.md) |
| [FPV Goggles V2](FPV%20Goggles%20V2/) (new) | [Windows](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Windows%20-%20Update%201.zip) | [Mac](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Mac%20-%20Update%201.zip) | [Linux](FPV%20Goggles%20V2/FPV%20Goggles%20V2%20Emulator%20-%20Linux%20-%20Update%201.zip) | Update 1, pretend radio, runs Tinker V2 | [readme](source/v2/README.md) |

On the page that opens, press the download button. Unpack the zip, then start `START.bat` on Windows, `bash START.command` in Terminal on a Mac, or `sh start.sh` on Linux. The first start downloads about 530 MB (FPV Goggles V2: 350 MB) from Google and Ubuntu, on Windows also QEMU and Python. Put mods' zips into the folder `mods`.

### Mac versions (new, please try them)

All six started on GitHub's own Macs (M1, macOS 15 and 26), drew their picture and came back after a pulled battery. Those Macs can't run the fast mode, so **the fast mode, clicking and live video have not been tried on a Mac.** Please tell us what happens, good or bad.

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
- **Not tested:** real Windows, real OpenIPC recordings. Short raw ones would help. [Notes](source/SIGNAL-NOTES.md)

### Avatar video from the mod's own menu (Goggles 3)

Open [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv) from the goggles' menu. It looks for the VTX, connects and shows moving video:

![Kookaburra opened from the menu, looking for the VTX, and showing video](source/avatar-from-the-menu.png)

- **Pretended:** the signal, the radio, the VTX and the video chip. The mod's menu, messages and decoder are its own. It says nothing about range, heat or real goggles.
- **Slow motion:** 1 to 2 pictures a second, about 40 times slower than real. [Where the time goes, and ideas](source/WHERE-THE-TIME-GOES.md). Yours are welcome.
- You need Kookaburra's zip, a Tinkerglass newer than 0.4.0 (both have to be built from source for now) and ffmpeg. The first picture takes two to three minutes, later ones less.
- PC Display and other mods can now show H.265 video too, through the pretend video chip.

**Other people's projects**, with links and credit: [RELATED.md](RELATED.md). Lots of people are at it.

### FPV Goggles V2 (new)

The older DJI goggles for Air Unit, Vista and FPV Drone, with WTFOS's mod loader inside. The first mod in them is [Tinker V2](https://github.com/neonlightzz/tinkerv2) by NeonLightzz: analog video with the goggles' own radio, no extra hardware.

![Tinker V2 in the FPV Goggles V2 emulator, with our test picture](source/v2/emulator-overview.png)

- Tinker V2's zip runs unchanged: installer, menu entry, channel scan, colour picture on PAL and NTSC. Two pretend transmitters send a test picture. Get the zip from its page, it is not in here.
- Leaving, a crash, a hang and a pulled battery were tried: the goggles' menu came back each time.
- **Not tested on a real Windows PC yet**, and never compared with real goggles.
- **Tinker V2's kernel module is replaced by ours**, because it fits only DJI's kernel. A fault in it would not show here.
- **Slow motion:** about 5 times slower than real.
- [What is real in it and what is not](source/v2/README.md)

### HDZero and Ascent goggles (new)

Emulators of the goggles themselves, running their own open programs:

| | Windows | Mac (new) | Linux | Version | How to |
|---|---|---|---|---|---|
| [HDZero Goggle, Goggle 2, BoxPro](HDZero%20Goggles/) | [Windows](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Windows%20-%20Update%202.zip) | [Mac](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Mac%20-%20Update%202.zip) | [Linux](HDZero%20Goggles/HDZero%20Goggles%20Emulator%20-%20Linux%20-%20Update%202.zip) | Update 2 | [readme](HDZero%20Goggles/README.md) |
| [Ascent Goggles with fpvOS](Ascent%20Goggles/) | [Windows](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Windows%20-%20Update%201.zip) | [Mac](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Mac%20-%20Update%201.zip) | [Linux](Ascent%20Goggles/Ascent%20Goggles%20Emulator%20-%20Linux%20-%20Update%201.zip) | Update 1 | [readme](Ascent%20Goggles/README.md) |

![HDZero and Ascent goggles in the emulator](source/brand-goggles/overview.png)

- Menus, buttons and a test picture work. You can run your own build of the goggles' program.
- **Not tested on a real Windows PC yet**, and never compared with real goggles.
- No radio, no recording, no heat. Slow: 5 to 15 pictures a second.
- The Ascent one runs fpvOS, not the software Caddx sells the goggles with.
- The first start downloads about 100 MB from Ubuntu, on Windows also QEMU and Python.
- [Notes: how they work, what was tested, what doesn't work, and why there is no Walksnail one yet](source/brand-goggles/NOTES.md)

![A real recording from a small analog drone in both emulators](source/brand-goggles/christmas-tree.png)

The picture is a real analog recording, decoded on a computer and shown with `live file`. [Try it with the sample video](Sample%20video/).

### HDZero, Avatar and Ascent signals (Goggles 3)

Raw HDZero, Walksnail Avatar and Caddx Ascent signals can be fed into the pretend goggles, where a mod's own decoder has to make a picture of them. For people who build or improve a decoder: no goggles, radio or drone needed.

![HDZero, Avatar and Ascent test signals decoded in the emulator](source/three-signals.png)

- Type `live ascent`, `live hdzero` or `live avatar` while the emulator runs. Ascent works by itself (needs ffmpeg on your computer). HDZero needs OpenOFDM's zip, Avatar needs Kookaburra's program.
- **Slow motion:** Ascent about 7 times slower than real, Avatar 60 to 100, HDZero about 90.
- **Only made-up signals so far**, no real recording of these three. The radio part of a mod is not tested.
- [Notes: how it works, what was tested, what is missing](source/SIGNAL-NOTES.md). Short real recordings would help most.

### Pretend radio for Goggles 2 (new)

A USB device inside the goggles that answers the way the Goggles 2 radio does, for testing mods that load their own receiver over USB. Built from Naco's description of the radio, published with Naco's OK. None of Naco's code and none of DJI's files are in it. It was tested with Naco's analog mod in Update 5; Update 7 has the same radio, and only its start and reset were checked again. [How to use it](source/g2/README.md#the-pretend-radio).

### Live video (Goggles 3, Goggles 2 and N3)

The goggles can show a live picture that your computer receives: from [Open58](https://github.com/fredericktky/Open58) with its USB adapter (analog or HDZero), from the window of an HDMI capture device, or the whole screen. Start Open58, watch a channel, start the emulator.

- **Untested with a real adapter running live and on real Windows.** Made-up signals gave 18 pictures a second for analog and 11 for HDZero on Linux.
- Your computer decodes the signal, the goggles show the finished picture. So this doesn't test a mod.
- On Goggles 3, `live signal` feeds the raw analog signal to the goggles' own Analog mod instead. It decodes in slow motion, about 8 times slower than real. Tried with a [real recording of a drone](source/real-analog-recording.png).

### What you should know

- **A mod that works here is not proven safe on real goggles.** A mod that fails here is a good reason not to install it.
- There is no real radio and no Wi-Fi chip. On Goggles 3 the radio and the video chip are pretended (your computer decodes the video). Heat can't be shown.
- Everything is several times slower than on real goggles.
- An early Goggles 3 version opened on a real Windows PC. The Windows zips here have only been tried on Linux with Wine.
- Goggles 2 and N3 were never compared with real ones. Their readmes say what is confirmed and by whom.

The emulators' code is in [source](source/); [WORKING-ON-IT.md](source/WORKING-ON-IT.md) says how to change it and make new zips.

## Tools

| Tool | What it does | State |
|---|---|---|
| [Black Hole Analyzer](Black%20Hole%20Tools/analyzer/) | One offline page for raw radio recordings, goggles readings and video. [Get the page](Black%20Hole%20Tools/analyzer/Black%20Hole%20Analyzer.html) | Tested only by us, in Chrome on a computer |
| [Black Hole Recorder](Black%20Hole%20Tools/recorder/) | Tinkerglass mod that records battery, fan, temperatures and antenna strengths that other mods hand in | **Emulator only. Never run on real goggles. Don't fly with it** |
| [Goggles Input Analyzer](Goggles%20Input%20Analyzer/) | One offline page that shows how many dB a new antenna gained or lost. [Get the page](Goggles%20Input%20Analyzer/Goggles%20Input%20Analyzer.html) | No real antenna swap tested yet |
| [Live look](Black%20Hole%20Tools/live-look/) | Windows script for a live look at signals with a TP-Link adapter and Open58. Receives only | **Never run** |
| [Log format](Black%20Hole%20Tools/log-format/) | The CSV format the tools share, an example and a checker | Tested on a computer |

The two pages: download the `.html` file and open it in Chrome or Edge. Your files stay on your computer.

## Licences and thanks

MIT, except the recorder and some files of the emulator (AGPL-3.0-or-later, GPL-2.0 or GPL-3.0): [LICENSES.md](LICENSES.md).
