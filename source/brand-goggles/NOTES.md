# Notes: emulators of the HDZero, Ascent and Walksnail goggles, and of AVATAR-SBC-VRX

31 December 2026. These run the goggles' own programs on a computer, separate from the Goggles 3 emulator. Written for people who want to use, check or continue the work.

| Goggles | State |
|---|---|
| HDZero Goggle, Goggle 2, BoxPro | work: HDZero's own public program, unchanged |
| Caddx Ascent Goggles | work with fpvOS, the open replacement. Not with Caddx's own software, which is closed |
| AVATAR-SBC-VRX, an open Avatar receiver | works: its own public screen program, unchanged, with made-up receiver values |
| Walksnail | not possible yet, see below |

![The emulators with test pictures](overview.png)

## How they work

QEMU (`-M virt`, Cortex-A55, which also runs 32-bit programs) starts Ubuntu's arm64 kernel with a small start-up system of ours. One program of ours, `src/hz.c`, is everything around the goggles' program: it starts the system, draws the screen and the buttons, takes the keys and the mouse, and plays the chips on the serial lines. `src/hw.h` is the memory it shares with the goggles' program.

The live picture is mixed in at the very end, under the goggles' menu and flight display, where the video chip of real goggles does it. The goggles' program is told that a picture is there, but never handles it.

### HDZero

- Source: [hd-zero/hdzero-goggle](https://github.com/hd-zero/hdzero-goggle) 9.6.0 (ea1473e), built for 32-bit ARM with musl, all three models. The start script `rc.sh` is theirs too.
- `src/shim.c` is loaded into the program (`LD_PRELOAD`). It answers for the screen driver, the clock and the chips on the three I2C buses, and turns the kernel's 16-byte input events into the 24-byte ones that a newer musl expects.
- Allwinner's closed video libraries are replaced by empty stand-ins, so recording and playback do nothing.
- The two receiver processors (DM5680) are pretend serial lines. In our set-up `/dev/ttyS2` carries the flight display and `/dev/ttyS1` the right button.
- The see-through colour of the flight display is `0x7f7f7f`. The program picks the source in register `0x8C` of the FPGA: 1 HDZero, 2 analog, 4 HDMI.
- The scan asks the receivers "do you see a picture" and reads the answer almost at once. The pretend ones were too slow, so Update 1 often found nothing. Update 2 waits for the answer.

### Ascent with fpvOS

- Source: [kestrel-gnd](https://github.com/gehee/kestrel-gnd) 2e71eae, the goggles program of [fpvOS](https://github.com/gehee/fpvOS), for the board "Gnd401". fpvOS itself calls this board experimental.
- `kestrel-gnd/emulator.cpp` replaces the screen and the video chip, and answers for the key chip on the I2C bus (one voltage per key). `emulator.patch` adds the build option `KESTREL_EMULATOR` and makes the key reader patient, because the emulator pauses longer than real goggles.
- It runs with `--no-radio`. The flight data in the picture are fpvOS's own made-up test flight.
- `pkg/t/HOW-TO-BUILD.txt` has the build commands. The complete source is inside each Ascent zip.

### AVATAR-SBC-VRX (1 January 2027)

- Source: [AVATAR-SBC-VRX](https://github.com/Fire18Parrot/AVATAR-SBC-VRX) f232c7a, folder `view`, unchanged. It is a receiver on a Radxa Cubie A7Z, not a pair of goggles.
- `avatar-sbc/platform.c` takes the place of the display driver and of Allwinner's closed video library. It puts the two see-through layers together and passes on where the picture belongs; `hz.c` mixes the picture in there. Every packet counts as a picture, nothing is decoded.
- `avatar-sbc/radio.c` takes the place of the receiver: made-up signal, binding, air unit values, analog mode. None of the receiver's own code runs.
- The buttons arrive as a keyboard, which the program also knows. Its own code for the board's buttons is not tried.
- Tested on Linux, QEMU 8.2: the buttons beside the picture with the mouse except Left, and the keys, menu pages, a choice moves one step per press, channel change, analog and back, binding, scaling, heat warning, lost picture, report on the card, settings after a pulled battery, own `view` on the card, switching off in the menu. The Linux zip was started fresh with the real download. The Windows zip: only its Python part in its Windows mode, on Linux.
- Building the three programs again from the source in the zip gives the same files.
- Not tested: real Windows, a Mac, the link test, restart of the device, comparing with the real board.
- Making it: `avatar-sbc/build.sh`, `avatar-sbc/mkroot.sh`, `pkg/pack-avatar-sbc.sh`. Library steps in `pkg/t/HOW-TO-BUILD-avatar-sbc.txt`.

## What was tested

HDZero and Ascent, 31 December 2026. After the changes for AVATAR-SBC-VRX both still start with picture, menu and keys (HDZero Goggle and Ascent); their zips are unchanged.

On Linux, with QEMU 8.2:

- Both Linux zips unpacked fresh and started with the real download from Ubuntu (HDZero: Update 1. Update 2 was started fresh with the download already there).
- HDZero, all three models: menu, dial, scan, picture with flight display. Changing to R2 loses the picture, as it should with the transmitter on R1. A build of our own on the SD card, started through `develop.sh`, on Goggle 2 and BoxPro.
- Ascent: all eight buttons reach the program, menu pages, idle screen, zoom into the picture, flight display. A `kestrel-gnd` of our own on the SD card is started.
- Files from the computer appear on the SD card, and files made in the goggles come back.
- A real analog recording from a small drone, 2 seconds long: decoded on the computer first, then shown as a video with `live file`. That shows that the picture path works. It says nothing about a digital receiver.
- Windows zips (HDZero Update 2, Ascent Update 1): the Python part under Wine, with Linux's QEMU. The START files up to the start of QEMU. Later, on 31 December 2026, both ran for an hour on a real Windows PC that was busy with other long tests. [Results](../../README.md#real-windows-pc-what-ran-and-how-fast).

![A real analog recording as the picture in both emulators](christmas-tree.png)

## What does not work

- No radio. No HDZero or Ascent signal is decoded here. For that see the [signal notes](../SIGNAL-NOTES.md) of the Goggles 3 emulator.
- No recording or playback. HDZero may show "REC", but nothing is saved.
- No heat, Wi-Fi, ExpressLRS, pairing or firmware update.
- Slow: 5 to 15 pictures a second here.
- Not looked at: HDZero's analog and HDMI pages with a picture; Open58, windows and capture devices as sources in these two emulators.
- Never compared with real HDZero or Ascent goggles.

**Something that works here can still go wrong on real goggles.**

## Walksnail: what stands in the way

The goggles' software is closed. We may not give it out, and we have not run any of it. What follows is from the documents of [Walksnail-Open](https://github.com/Walksnail-Open/Walksnail-Open) (as of ba11331), who did try this with the first Walksnail goggles:

- Many of the goggles' small programs run under `qemu-arm-static`.
- The menu program starts and opens a pretend screen, but draws nothing. It waits for answers from the radio chip (`/dev/baseband`).
- The whole system boots on their own QEMU machine until late in the kernel's start. There it waits for a second processor that isn't there.

So the missing piece is a stand-in that answers those radio messages. Their `analysis/baseband-interface.md` lists the known commands and is the place to start. If it exists one day, an emulator could be shared without the firmware, and each user would add a copy of their own.

## Making them again

The scripts expect the clones and toolchains in `~/w`: `hdzero-goggle`, `asc/kg` (kestrel-gnd with the patch), `ar_libre`, and Ubuntu's musl and busybox packages unpacked in `debs`, with GCC's 32-bit musl libraries in `rt`. Order: `build-hdzero.sh` per model, `build.sh`, `mkroot.sh` per model, `pkg/pack.sh hdzero|ascent UPDATE`. This was done on one computer only, so expect to adjust paths.

## What would help most

1. Somebody who starts the Windows zips on a real PC and says what happens.
2. Owners of HDZero or Ascent goggles who compare the menus.
3. Short raw recordings of real digital signals, for the signal work.
