# Other people's work on open FPV goggles

As of 31 December 2026. Lots of people are at it. We read these pages; unless it says "run here", we haven't tried them. What the authors claim is theirs to claim.

## Used by the emulators

| Project | By | Licence | What we use |
|---|---|---|---|
| [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass) | tinkerglass-org | AGPL-3.0 | the mod platform that runs in the emulator. You download it yourself. Our pretend video chip follows how its PC Display talks to the real one |
| [Kookaburra FPV](https://github.com/lyrebird-fpv/kookaburra-fpv) | Lyrebird FPV | GPL-2.0, parts AGPL-3.0 | run here: shows Avatar video from its own menu. Its test hooks made that possible, and its own test's stand-in for the receiver gave us the idea for ours |
| [OpenOFDM](https://github.com/OpenOFDM/openofdm) | OpenOFDM | AGPL-3.0 | run here: decodes a made-up HDZero signal |
| [fpvOS mod](https://github.com/OpenOFDM/tinkerglass-mod-fpvos) | bkleiner | AGPL-3.0 | receiver and transmitter code for the Ascent signal |
| [fpvDROID](https://github.com/Auburn/fpvDROID) | Auburn | GPL-2.0 | makes the HDZero test signal |
| [tgemu](https://github.com/tinkerglass-org/tgemu) | tinkerglass-org | AGPL-3.0 | the Tinkerglass team's own emulator of the Goggles 3, for Linux. Run here: its fault tests showed three gaps in ours, closed in Goggles 3 Update 9. Its way of standing in for the goggles' USB files with pipes gave us the idea for ours. It also flies a simulated drone; this repository's `native/FLIGHT.md` connects to that |
| [usbip-win2](https://github.com/vadimgrn/usbip-win2) | vadimgrn | see there | the driver that lets Windows plug in the pretend goggles. You install it yourself; not tried by us yet; LAP87 used it with the cable part in a Windows 11 virtual machine |
| [Open58](https://github.com/fredericktky/Open58) | fredericktky | see there | live picture from a USB adapter |
| [fpvOS](https://github.com/gehee/fpvOS) | gehee | GPL-3.0 | runs in the Ascent goggles emulator |

## Walksnail Avatar

- [open-avatar](https://github.com/Rockthecasbahh/open-avatar) (AGPL-3.0): Avatar on Goggles 3 without extra hardware, bench only. Runs in Goggles 3 Update 12 with a made-up VTX, picture included.
- [AVATAR-OPENRF](https://github.com/Fire18Parrot/AVATAR-OPENRF) (GPL-2.0): Avatar with a USB adapter on Android and Linux. It can now also make an Avatar signal from any video.
- [AVATAR-SBC-VRX](https://github.com/Fire18Parrot/AVATAR-SBC-VRX) (GPL-2.0): a small stand-alone Avatar and analog receiver. **Run here:** its screen program, unchanged, in [an emulator of its own](AVATAR-SBC-VRX%20Receiver/). Not its receiver.
- [g3-walksnail](https://github.com/wdunn001/g3-walksnail) (AGPL-3.0): Avatar on Goggles 3, no live video yet; good notes on the radio's timing.

## Other mods and tools for DJI goggles

- [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon) and [OpenIPC mabur](https://github.com/mikecarr/tinkerglass-mod-openipc-mabur) (both AGPL-3.0): OpenIPC video on Goggles 3. **Run here:** both start in the Goggles 3 emulator (Update 7) and show a made-up OpenIPC signal, in our own builds. mabur needs two more repositories to build, and we found no licence in them, so nothing of it is in here.
- [Bluetooth controller mod](https://github.com/skermiebroTech/tinkerglass-mod-btcontroller-POC) (AGPL-3.0) by skermiebro: an ELRS radio or a gamepad on the goggles over Bluetooth, and DJI's controller read along. A proof of concept, for the bench. **Run here:** in the Goggles 3 emulator (Update 13) with pretend controllers.
- [dji-fpv-rc-3](https://github.com/Riebart/dji-fpv-rc-3) by Riebart: what DJI's controller sends to the goggles, with readers for it. **Run here:** its readers, on the pretend controller.
- [Tinker V2](https://github.com/neonlightzz/tinkerv2) (GPL-3.0): analog on the DJI FPV Goggles V2.
- [Analog mod](https://github.com/tinkerglass-org/tinkerglass-mod-analog) (AGPL-3.0) and [Shramko Analog FPV Link](https://github.com/AndriiShramko/shramko-analog-fpv-link) (AGPL-3.0): analog with the goggles' own radio. **Run here:** the Analog mod, search and picture, on the pretend radio.
- [Second Sight](https://github.com/earlynerd/second-sight) (MIT): a mod-friendly second system on the SD card.
- [HaloOS](https://halo.racecopter.io/): analog on Goggles 2. We found no source code.

Something missing or wrong? Open an issue.
