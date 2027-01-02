# AVATAR-SBC-VRX emulator, Update 1

![Windows real: not yet](../source/tags/windows-real-not-yet.svg) ([what this tag means](../README.md#emulators))

A pretend AVATAR-SBC-VRX receiver in a window on your computer. No board, goggles or radio needed, and nothing is sent to real ones.

## What it is

AVATAR-SBC-VRX by Fire18Parrot is a free, open receiver for Walksnail Avatar and analog video, on a small computer board (Radxa Cubie A7Z). Its real screen program (menu, flight display, picture placing; public source, not changed) runs inside a small pretend computer. The screen and the video chip are pretend. Its receiver does not run: our own small program hands over made-up values instead.
This is NOT the menu of Walksnail's own goggles. That software is closed and is not in here.

## Start

Unpack the zip. Windows: double-click START.bat. Linux: `sh start.sh`.
The first time it downloads Linux (about 100 MB, from Ubuntu). Later starts take about 10 to 20 seconds.

```
  Arrow keys   move            Enter   OK (opens the menu)
  Esc          back            Space   record button
```

The buttons beside the picture do the same. In the black window, type  help  for more commands, and  off  to switch off.
In the menu, OK changes a choice by one step. Restart, switch off and a new channel want a second OK.
After a few seconds a test picture comes, with a made-up flight display on top.

## Try

```
  Settings, Video system: Analog     the picture becomes 4:3, as with an analog transmitter
  Transmission, Bind an air unit     a made-up binding, step by step
  Settings, Debug, Save a report     the report is in sd-card/reports after you type  off
  set temp 85   (black window)       the heat warning
  live off      (black window)       the picture is lost
```

## Your own picture

settings.txt says how to show Open58, a capture device, a window or a video instead of the test picture.

## Your own version of the screen program

Change view.c or menu.c, build it as source/HOW-TO-BUILD.txt says, and put the file  view  into the folder sd-card. It then runs instead of the built-in one. A view built for the real board does not run here: it needs the board's closed video library.

## What it can't do

- No radio: the picture is not received or decoded. Signal, binding, channels and air unit values are made up, so this says nothing about the receiver itself.
- No recording and no playback. The record button only writes a line into the log.
- The board's own buttons, its video chip, heat and network video are not tried here.
- It is slow: 5 to 8 pictures a second on our server. The menu can take a second or two to open, and can show half drawn for a moment.
- Something that works here can still go wrong on the real board.
- Tested on Linux only. The Windows version has not been tried on a real Windows PC yet.

## Thanks

Fire18Parrot: https://github.com/Fire18Parrot/AVATAR-SBC-VRX
This is a hobby project, not made or checked by Fire18Parrot, Walksnail or Caddx. Licences: see the folder licenses.
