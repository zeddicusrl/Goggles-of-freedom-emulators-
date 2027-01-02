# Ascent Goggles emulator, Update 1

![Windows real: yes](../source/tags/windows-real.svg) Update 1 ([what this tag means](../README.md#emulators))

Pretend Caddx Ascent goggles with fpvOS in a window on your computer. No goggles needed, and nothing is sent to real ones.

## What it is

fpvOS is a free, open replacement for the software on Caddx Ascent receivers and goggles. Its real goggles program (kestrel-gnd) runs inside a small pretend computer. Only the screen, the video chip and the key chip are pretend. This is NOT the software that Ascent goggles are sold with: that one is closed and is not in here. fpvOS itself calls its Ascent goggles version experimental.

## Start

Unpack the zip. Windows: double-click START.bat. Mac (new): in Terminal, `bash` and the file `START.command`, see its README.txt. Linux: `sh start.sh`.
The first time it downloads Linux (about 100 MB, from Ubuntu). Later starts take about 10 to 20 seconds.

```
Arrow keys   move            Enter   OK (opens the menu)
Esc          back (without a menu: the gallery)
Space        record button   L       pair button
```

The buttons beside the picture do the same. In the black window, type  help  for more commands, and  off  to switch off.
After a few seconds a test picture comes, with the flight display on top. The flight data are made up, by the fpvOS makers.

## Your own picture

settings.txt says how to show Open58, a capture device, a window or a video instead of the test picture.

## Your own version of the goggles program

Build kestrel-gnd with our small addition (folder source: -DKESTREL_EMULATOR=ON, see HOW-TO-BUILD.txt), and put the file kestrel-gnd into the folder sd-card. It then runs instead of the built-in one.
Files that the goggles write to the card come back into the folder when you type  off  (not when you just close the window).

## What it can't do

- No radio: the pictures don't come from a real or decoded signal, and pairing finds nothing.
- No recording and no playback.
- No heat and no firmware update.
- It is slow: expect 5 to 15 pictures a second.
- Something that works here can still go wrong on real goggles. If it fails here, don't put it on real ones.
- Tested on Linux, and for an hour on a real Windows PC: 8 to 10 pictures a second on its own, about 6 next to two other emulators. That PC was busy with other long tests, so an idle one may be faster. [Results](../README.md#real-windows-pc-what-ran-and-how-fast).

## Thanks

The fpvOS makers: https://github.com/gehee/fpvOS
This is a hobby project, not made or checked by Caddx or fpvOS. Licences: see the folder licenses.
