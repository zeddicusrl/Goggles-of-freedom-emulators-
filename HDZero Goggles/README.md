# HDZero Goggles emulator, Update 2

![Windows real: yes](../source/tags/windows-real.svg) Update 2 ([what this tag means](../README.md#emulators))

A pretend HDZero Goggle, Goggle 2 and BoxPro in a window on your computer. No goggles needed, and nothing is sent to real ones.

## What it is

The real HDZero goggles program (their public source, version 9.6.0, not changed) runs inside a small pretend computer, with pretend chips around it: screen, dial, buttons, receiver, battery, SD card. You can use the menus, scan, "receive" a picture with a flight display on top, and try your own changes to the goggles' program.

## Start

Unpack the zip. Windows: double-click one of the START files. Mac (new): in Terminal, `bash` and the file `START HDZero Goggle.command`, see its README.txt. Linux: `sh start.sh goggle` (or `goggle2`, `boxpro`).
The first time it downloads Linux (about 100 MB, from Ubuntu). Later starts take about 10 to 20 seconds.
The goggles scan by themselves and find a pretend transmitter on channel R1.

```
Up, Down or mouse wheel   turn the dial
Enter                     press the dial; hold it to go between menu and picture
Space                     right button
```

The buttons beside the picture do the same. In the black window, type  help  for more commands, and  off  to switch off.
Changing the channel to R2 gives no picture. That is right: the pretend transmitter is on R1 (settings.txt).

## Your own picture

settings.txt says how to show Open58, a capture device, a window or a video instead of the test picture. If the goggles scanned before your picture was there, go to Scan Now in the menu and press the dial to scan again.

## Your own version of the goggles program

The folder sd-card is the goggles' SD card. As on real goggles, a file develop.sh on it is run instead of the built-in program. Put your HDZGOGGLE (built for the goggles, as their README says) and this develop.sh there:

```
#!/bin/sh
/mnt/extsd/HDZGOGGLE &
```

Files that the goggles write to the card come back into the folder when you type  off  (not when you just close the window).

## What it can't do

- No radio: the pictures don't come from a real or decoded signal.
- No recording and no playback. "REC" can show, but nothing is saved.
- No heat, WiFi, ExpressLRS or firmware update.
- It is slow: expect 5 to 15 pictures a second.
- Something that works here can still go wrong on real goggles. If it fails here, don't put it on real ones.
- Tested on Linux, and for an hour on a real Windows PC: 12 to 15 pictures a second on its own, about 6 next to two other emulators. That PC was busy with other long tests, so an idle one may be faster. [Results](../README.md#real-windows-pc-what-ran-and-how-fast).

## Thanks

HDZero (Divimath) for publishing their goggles' source: https://github.com/hd-zero/hdzero-goggle
This is a hobby project, not made or checked by HDZero. Licences: see the folder licenses.
