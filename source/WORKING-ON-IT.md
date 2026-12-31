# Working on the emulator

One source for every model. The file `MODEL` says which one is built: `g3`, `g2`, `n3` or `v2`.

| Place | What |
|---|---|
| `README.md`, `win/`, `UPDATE` | Goggles 3: readme, Windows files, number of the last version given out |
| `g2/`, `n3/` | the same for Goggles 2 and Goggles N3 |
| `v2/` | FPV Goggles V2: the same, and its own programs (`v2/src`, 32-bit, `v2/build.sh`), WTFOS's programs (`v2/wtfos`) and `v2/setup.sh`. `tests/v2.py ZIP` tests a mod |
| `src/`, `bin/` | the emulator's own programs and their builds (`build.sh`, Android NDK r27) |
| `g3emu.py`, `g3install.py`, `g3setup.py`, `setup.sh`, `etc/` | shared by all models |

**Change the model:** `echo g2 > MODEL`, `cp etc/settings-g2.txt settings.txt`, delete `disks` (built for the other model), use a new `my-goggles`, then `sh start.sh`.

**Make the zips:** raise the update number, then `KEEP=1 sh setup.sh; python3 tools/mkpack.py; sh pack.sh g3`. Every version given out gets a new number and is never overwritten.

**The Mac zips:** `python3 mac/pack.py "OUR WINDOWS ZIP"` makes the Mac zip of the same number out of a Windows zip, for every model. The disks stay the same; `g3emu.py`, `live.py` and the others come from this folder. `mac/START.command` starts it. On an Apple chip `g3emu.py` uses `-accel hvf -cpu host` and falls back to the pretend processor. FPV Goggles V2 and HDZero can't: their programs are 32-bit. Tests: `mac/fake-mac-qemu` (on Linux) and `mac/try.sh` (on a Mac).

**State on 31 December 2026:** the zips in the folders are Goggles 3 Update 7, Goggles 2 Update 7, Goggles N3 Update 3 and FPV Goggles V2 Update 1. Goggles 2 Update 7 is made from this source, the others from slightly older ones; with this source all four still start. Tried from the packed zips on Linux: Goggles 3 and N3 start; Goggles 3 decodes made-up HDZero, Avatar and Ascent signals and a real analog recording, shows Avatar video when Kookaburra is opened from its menu, and OpenIPC video from Falcon and analog video from the Analog mod over the pretend radio ([SIGNAL-NOTES.md](SIGNAL-NOTES.md)). The Windows zips ran in Windows mode on Linux, not on real Windows.

The pretend video chip: `src/vdec.c` (inside), `videochip.py` (the computer's side, ffmpeg). The pretend main radio on USB, for mods that load their own receiver: `src/sparrow2.c`; its state is in `/dev/g3/radio/state` inside, its messages in `dmesg`. It takes 15.36 million samples a second, or 27 as OpenOFDM's IQ stream uses them. The Goggles 2 radio is another one: `src/radio.c` and `src/radioexec.c`, after Naco's description. The older one for Kookaburra: `src/g3radio.c`, `etc/radio/`. What makes it slow: [WHERE-THE-TIME-GOES.md](WHERE-THE-TIME-GOES.md).

Live video: `live.py` (sources on the computer), `livesignal.py` (raw signal), `src/live.c` (the program inside), `livedigital.py` and `signals/` (HDZero, Avatar, Ascent, OpenIPC; `src/signals/` makes the programs and test cards).

`tests/start.py` reads the status text of newer Tinkerglass versions. With 0.4.0, which answers in JSON, it prints `healthy=False attempts=?` although the start was fine.

**Never commit:** recordings, logs or replay folders from real goggles (they can hold serial numbers and pictures of a home), DJI's files, other people's mods.
