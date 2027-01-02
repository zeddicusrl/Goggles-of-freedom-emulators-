# Licences and credits

| Part | Licence |
|---|---|
| everything in `source/`, except the lines below | MIT, [LICENSE-MIT.txt](LICENSE-MIT.txt) |
| `source/native/tg_link.py` | AGPL-3.0-or-later, [text](source/LICENSE-AGPL-3.0.txt). Uses a separate [tgemu](https://github.com/tinkerglass-org/tgemu) checkout. |
| `source/src/sdcap.c`, `source/g3install.py` | AGPL-3.0-or-later, [source/LICENSE-AGPL-3.0.txt](source/LICENSE-AGPL-3.0.txt) |
| `source/signals/ascent-tx`, `ascent-rx`, `source/src/signals/ascent-*.c`, `ar8030_burst_test_data.c` | AGPL-3.0-or-later, with code of the [fpvOS mod](https://github.com/bkleiner/tinkerglass-mod-fpvos) by bkleiner (d21180d) |
| `source/signals/moonlight-tx`, `source/src/signals/moonlight-tx.c`, `source/src/signals/open-avatar/` | AGPL-3.0-or-later; the folder is a part of [open-avatar](https://github.com/Rockthecasbahh/open-avatar) by Rockthecasbahh and contributors (234f181), unchanged |
| `source/signals/avatar-tree.hevc`, `moonlight.hevc` | MIT, a clip of our own sample video |
| `source/signals/openipc-tx`, `source/src/signals/openipc-tx.c`, `source/src/signals/falcon-link/` | [GPL-2.0](source/src/signals/falcon-link/LICENSE-GPL-2.0.txt), our sender of the made-up OpenIPC signal; `falcon-link` is code of [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon) (6511e51), unchanged |
| `source/signals/signal-hdzero` | [GPL-2.0](source/signals/LICENSE-GPL-2.0.txt), `kp_gen` of [fpvDROID](https://github.com/Auburn/fpvDROID), unchanged; its source is there, at 61d856a |
| `source/native/iq.cpp`, `source/native/iqp.h`, `source/native/channel.h`, `source/native/stream.cpp` | [GPL-2.0-only](source/signals/LICENSE-GPL-2.0.txt), by mishanw; built with code of [fpvDROID](https://github.com/Auburn/fpvDROID) (61d856a) and [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv) (c9c5c51), which is not in here |
| `source/brand-goggles/kestrel-gnd/` | GPL-3.0, [text](source/brand-goggles/kestrel-gnd/LICENSE-GPL-3.0.txt), our addition to [kestrel-gnd](https://github.com/gehee/kestrel-gnd) of fpvOS |
| `HDZero Goggles/` | our files MIT; inside also [HDZero's goggles program](https://github.com/hd-zero/hdzero-goggle) (MIT) and BusyBox (GPL-2.0); the list is in each zip, folder `licenses` |
| `Ascent Goggles/` | our files MIT; inside also kestrel-gnd (GPL-3.0, with its source), ar_libre (GPL-2.0 or later) and BusyBox (GPL-2.0); the list is in each zip, folder `licenses` |
| `source/brand-goggles/avatar-sbc/` | [GPL-2.0-only](source/signals/LICENSE-GPL-2.0.txt), our stand-ins for the board of AVATAR-SBC-VRX |
| `AVATAR-SBC-VRX Receiver/` | our files MIT and GPL-2.0; inside also the screen program of [AVATAR-SBC-VRX](https://github.com/Fire18Parrot/AVATAR-SBC-VRX) (GPL-2.0, with its source), cairo and other libraries, two fonts and BusyBox; the list is in each zip, folder `licenses` |
| `source/v2/wtfos/` | programs of others, with their licences beside them: [wtfos-modloader](https://github.com/fpv-wtf/wtfos-modloader) (MIT), [dinit](https://github.com/davmac314/dinit) (Apache-2.0), [inih](https://github.com/benhoyt/inih) (BSD), BusyBox (GPL-2.0, [where its source is](source/v2/wtfos/BUSYBOX.txt)) |
| `source/v2/src/sdrring.c`, `source/v2/bin/sdrring-emulator.ko` | GPL-2.0 |
| `source/src/bluez/` and, built from it, `hcitool`, `hciconfig`, `hciattach`, `btmgmt` in `source/bin/` | the needed part of [BlueZ](http://www.bluez.org) 5.37, GPL-2.0-or-later and LGPL-2.1-or-later, [text](source/src/bluez/COPYING); two small changes of ours are marked "emulator:" |
| `source/bin/strace` | [strace](https://strace.io) 6.12, LGPL-2.1-or-later, unchanged; [where its source is](source/src/strace/build.sh) |
| `source/src/font.h` | drawn from DejaVu Sans, [source/FONT-LICENSE.txt](source/FONT-LICENSE.txt) |
| `Goggles 3/`, `Goggles 2/`, `Goggles N3/`, `Goggles Integra/`, `FPV Goggles V2/` | the same files, packed; the licences are inside each zip |
| `Black Hole Tools/` | MIT, except `recorder/` |
| `Black Hole Tools/recorder/` | [AGPL-3.0-or-later](Black%20Hole%20Tools/recorder/LICENSE.AGPL-3.0) with [Tinkerglass's notice](Black%20Hole%20Tools/recorder/TINKERGLASS-NOTICE.txt); `source/black_hole_client.h` is MIT, so that any mod can copy it |
| `Goggles Input Analyzer/` | MIT |
| `OBS Goggles View/` | MIT, no code of OBS or Open58 |

The emulator's setup downloads the Android 9 system image (FPV Goggles V2: Android 6) from Google and the kernel from Ubuntu. They are not in here and have their own terms, see the readmes.

## Thanks to

- HDZero (Divimath) for their open goggles program
- gehee and the fpvOS makers for kestrel-gnd, fpvOS and ar_libre
- Fire18Parrot for AVATAR-SBC-VRX, whose screen program runs in its own emulator here
- Walksnail-Open, whose documents our Walksnail notes are based on
- [Tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and its documents, and LAP87 for the Goggles 2 proposal
- toolya (https://toolya.dev) and natartos by grom-labs, on which Tinkerglass is based
- [OpenOFDM](https://github.com/OpenOFDM/openofdm), also for the .iqp format and how to read the goggles' log
- Naco (nacofpv) for facts about Goggles 2
- [OpenDJI](https://github.com/LAP87/OpenDJI) for facts about the Goggles Integra, and LAP87 for the USB modes of the Goggles 2 and N3 and the USB cable test (pull request 10)
- NeonLightzz for [Tinker V2](https://github.com/neonlightzz/tinkerv2), whose code shows how the FPV Goggles V2 work (none of it is in here)
- the fpv.wtf team for [WTFOS](https://github.com/fpv-wtf/wtfos) and [dji-moonlight-shim](https://github.com/fpv-wtf/dji-moonlight-shim)
- the Analog mod, fpvOS, OpenDJI and Open58
- [Kookaburra](https://github.com/lyrebird-fpv/kookaburra-fpv), the [fpvOS mod](https://github.com/bkleiner/tinkerglass-mod-fpvos) and [fpvDROID](https://github.com/Auburn/fpvDROID), whose decoders and test signals the emulator uses
- [open-avatar](https://github.com/Rockthecasbahh/open-avatar) by Rockthecasbahh and contributors, from whose public source our pretend radio learned how the mod's radio program talks
- [Falcon](https://github.com/djedenn/Tinkerglass-Mod-Falcon) by djedenn, whose OpenIPC link code our made-up signal uses, and [OpenIPC mabur](https://github.com/mikecarr/tinkerglass-mod-openipc-mabur) by mikecarr, which was a second check of it (none of it is in here)
- skermiebro (9dtr) for the [controller mod](https://github.com/skermiebroTech/tinkerglass-mod-btcontroller-POC) and its notes on the goggles' Bluetooth, and Riebart for [the format of DJI's controller](https://github.com/Riebart/dji-fpv-rc-3): our pretend ones follow what they found out (none of their code is in here)
- MH1412 and RUB-SysSec, whose public recordings were used for checking (not included)

Written with the help of Claude and ChatGPT.
