# Notes: HDZero, Avatar and Ascent signals in the Goggles 3 emulator

Written 31 December 2026, for Update 5, with Avatar from the mod's own menu added for Update 6 and the pretend radio with OpenIPC for Update 7. For people who work on a decoder and want to know what this can show them and what it can't.

![The three test signals, decoded in the emulator](three-signals.png)

## The idea

A receiver mod does two jobs: it gets raw samples from the radio, and it turns them into a picture. The second job is just a program, so for `live hdzero`, `avatar` and `ascent` the first one is skipped (for the first job there is the pretend radio, see below). So a raw signal goes into the pretend goggles as a file, a small program (`pace`) hands it on at a chosen speed as a radio would, and the mod's own arm64 decoder has to make a picture of it.

    signal file  ->  pace (chosen speed)  ->  the mod's decoder  ->  picture on the goggles' screen
                                                              \->  H.265  ->  ffmpeg on your computer  ->  screen

HDZero takes the upper way: OpenOFDM draws the picture itself. Avatar and Ascent send H.265 video. Real goggles have a chip for that, the emulator doesn't, so ffmpeg on your computer decodes it.

## What decodes what

| Signal | Decoder in the goggles | Test signal made by | Goes in as |
|---|---|---|---|
| HDZero, 720p60 | [OpenOFDM](https://github.com/OpenOFDM/openofdm) 0.2.4, unchanged, `open_ofdm_view --replay` | `kp_gen` of [fpvDROID](https://github.com/Auburn/fpvDROID) (61d856a) | 40 million samples a second |
| Walksnail Avatar | [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv) 44, unchanged, `kooka-core live` | `kooka-core make` | its own `.iqp`, 501 kHz off centre |
| Caddx Ascent | receiver code of the [fpvOS mod](https://github.com/bkleiner/tinkerglass-mod-fpvos) (d21180d), in our small program `ascent-rx` | the same code's transmitter side, `ascent-tx` | 1 ms pieces, as from the radio |

## What was tested

All on Linux, from the finished zips. The three signals below are **made up**. No real recording of these three has been tried.

| Test | Result |
|---|---|
| Each made-up signal, played over and over | a picture for all three |
| Each as a `.cs16` file, as a USB adapter would record it, at 40 million samples a second | a picture for all three; HDZero with some wrong pixels at 25 dB signal to noise |
| Avatar, blocks that arrived intact | 100 % at a speed the emulator can keep up with |
| Real recording of an analog drone, `live signal FILE.cs16`, official Tinkerglass 0.4.0 | clear colour picture with the flight data on it |
| Windows zip | sets itself up and starts in Windows mode on Linux. Later it ran on a real Windows PC with a video file; **these signals were not tried there** |

The real analog recording in the emulator, decoded by Tinkerglass's own Analog mod (Air75 drone, recorded with a USB adapter):

![Christmas tree, decoded from a real analog recording in the emulator](real-analog-recording.png)

## Avatar from the mod's own menu (Update 6)

![Kookaburra opened from the menu, looking for the VTX, and showing video](avatar-from-the-menu.png)

`live avatar` above starts only the mod's decoder. Now the whole mod runs: opened from the menu, Kookaburra 0.44 unpacks its programs, starts Tinkerglass's PC Display, says "Looking for your VTX", connects and shows moving video. BACK ends it and it tidies up.

    made-up signal -> pretend kooka-rx -> kooka-core live -> PC Display -> pretend video chip -> ffmpeg on the PC -> screen

| | |
|---|---|
| The mod's own | menu entry, start and session scripts, on-screen messages, live decoder, way out |
| Tinkerglass's own | PC Display, screen handling, buttons |
| Pretended | the program that gets samples from the radio (`kooka-rx`), the calls to the transmitter over the Wi-Fi chip, the tools `iwnpi` and `ip`, the H.265 chip |

So finding a real transmitter, binding, sending power, range and heat are **not** tested. Kookaburra offers switches for tests (`KOOKA_SH`, `KOOKA_NPI`, `KOOKA_ROOT`); nothing in its package is changed, only the copy it unpacks while it runs. The picture is a clip of an analog drone, turned into a made-up Avatar signal with `kooka-core make`. 100 % of the blocks arrive.

What makes it slow, and ideas: [WHERE-THE-TIME-GOES.md](WHERE-THE-TIME-GOES.md).

## The pretend radio, with OpenIPC and analog (Update 7)

![Analog finds a channel and shows it; Falcon and mabur show OpenIPC](pretend-radio.png)

The goggles' main radio is a computer of its own on USB. A mod resets it, sends it a boot loader, then the radio's programs and its own small receiver (the "hook"), tunes it and asks for samples. `src/sparrow2.c` plays that whole part: boot ROM, fastboot with its console, the running radio, and the answers of the hook. What comes as firmware is only counted, never run. The files the mods read from DJI's folders are made of nothing here.

    made-up signal -> pretend radio on USB -> the mod's own loader, tuner, receiver and picture code -> screen

| Mod | Signal | Result |
|---|---|---|
| [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon) 0.1.0, unchanged, opened from its menu | made-up OpenIPC, 10 MHz wide, 5745 MHz (`openipc-tx`) | loads, tunes, video 1280 x 720, no packet lost; BACK gives the radio back |
| Analog mod of Tinkerglass, unchanged, from its menu | made-up analog, 5732 MHz (`tools/mkrec.py`) | its search finds R3, colour picture |
| [OpenIPC mabur](https://github.com/mikecarr/tinkerglass-mod-openipc-mabur) (cff19db), our own build, started by hand | made-up mabur packets, 20 MHz wide, 5805 MHz, 27 million samples a second | video 1920 x 1080, no packet lost; BACK works |

mabur's own sources had no licence on 31 December 2026, so neither our build nor its test signal is in here.

**open-avatar (Update 12)** starts no radio of DJI's and no hook, but a radio program of its own, USB `1209:5332`, spoken to in its own words. `src/moonlight.h` answers in its place and plays a Moonlight VTX on the other end: it is found by its bursts of noise, 1288.91 µs after each call; it stays 2 s without calls; it follows a change of channel. Its picture comes as the soft values that the mod's DSP program would have read from the air, made from `signals/moonlight-tx`'s bits with some noise. Not the mod's: the radio and DSP programs are only counted, never run. The mod's own: loader, scan, schedule, link, width change, error correction, pictures, messages, way out.

| Checked on Linux, open-avatar 0.9.4 | Result |
|---|---|
| `slow = yes` | every block read at 40 MHz, 64-QAM; picture after about a minute; about 14 of 143 bursts a second |
| VTX off, then on | the mod warns, then the picture comes back |
| without `slow` | often no picture: changing to 40 MHz takes longer than the 10 s the mod trusts a VTX's number |
| once on a real Windows PC, 1 January 2027 | picture, VTX off and on, BACK: all fine, about 10 times slower than real. [Details](../README.md#goggles-3-update-12-with-open-avatar) |

**A signal for it:** 64 bytes of header (`FIQ1`, see `src/sparrow2.c`, `air_open`), then I and Q as signed bytes at 15.36 or 27 million samples a second. `tools/iqconv.py radio REC.cs16 OUT.iq` makes one from a recording.

**Not shown by it:** whether a mod's hook is right (it is not run), real start-up times, heat, reception, sending. A hook for other firmware would pass here.

## Speed


How many times slower than real the decoder runs in the emulator, on our test computer (4 processor cores, no hardware help):

| | Times slower than real |
|---|---|
| Ascent | about 7 |
| Analog | 8 (fixed) |
| Avatar | about 40 to 100 |
| HDZero | about 90 |
| OpenIPC (Falcon), through the pretend radio | about 30 to 70 |
| Analog, through the pretend radio | about 60 |

**These say nothing about real goggles.** The emulator translates every arm64 instruction, and some are far slower here than others (Kookaburra uses half-precision numbers, which are). Use the figure to compare two builds of the same decoder on the same computer: put your build into the folder `files` and the terminal prints it.

## What is missing

- **The real radio.** The pretend one starts, tunes and has a gain, but reception, antennas, heat and dropped samples are not tested.
- **Leaving the Analog mod.** It goes back to DJI video through DJI's aircraft list, which our stand-in menu does not have. Type `cut` instead: that pulls the battery and starts again.
- **The radio's own processor.** OpenOFDM and the fpvOS mod normally do much of the work there. Here their code for the main processor does it.
- **The video chip.** It is pretended since Update 6, after the way PC Display uses it. It forgives mistakes that the real one may not.
- **Avatar's way back.** The transmitter needs to hear the goggles. Here a pretend one always answers.
- **Bad signals.** The test signals are clean, apart from a little noise. Real ones fade, drift and overlap.

## Things that cost us time

- **A looped signal has a seam.** Kookaburra lost its lock at every repeat (35 % good blocks) until the loop was a whole number of bursts and of its counters, and the first frame owned up to the missing samples. Then 100 %.
- **Avatar's pictures are made of slices that depend on each other.** x265 can't write that kind, and half of our first test card came out green. The fault was in our card, not in Kookaburra. `src/signals/mkcard.sh` rewrites the headers.
- **`kooka-core decode` searches for the tuning first**, which takes minutes here. `kooka-core live` with the frequency given (`-f 501`) doesn't.
- **OpenOFDM opens its own page at power-on** and stays in front of the picture until it gives up. BACK closes it.
- **OpenOFDM 0.2.4 and Kookaburra 44 need a Tinkerglass newer than 0.4.0.** The installer says so. `live ascent` needs neither.

- **A test signal that starts on whole samples hides mistakes.** Real packets start anywhere between two samples. With random starts, one receiver missed about 2 in 100 packets of a strong signal that it had always found before.

## What would help most

1. **Short raw recordings of real HDZero, Avatar and Ascent transmitters**, a second or two, as `.cs16` with the `.json` beside it, or in the mod's own format. Record in a place you don't mind showing: the picture and the pilot's name can be in there. Please don't put one here before you've looked at it.
2. Anyone who tries these signals with the Windows zip on a real Windows computer and says what happened.
3. Ideas to make the decoders faster in the emulator.

Programs: `livedigital.py` (starts everything), `src/pace.c`, `src/signals/` (source and build steps), `signals/` (ready to use). Licences: [LICENSES.md](../LICENSES.md).

Unofficial. Thanks to the authors of OpenOFDM, Kookaburra, the fpvOS mod, fpvDROID, Falcon and mabur, whose code does the real work.
