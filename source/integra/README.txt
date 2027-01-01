GOGGLES INTEGRA EMULATOR FOR WINDOWS, UPDATE @U@

A pretend pair of DJI Goggles Integra in a window. Try mods here before they go on real goggles.
Nothing here touches real goggles. There is none of DJI's software in it. Unofficial, free and open source.
FIRST VERSION, for people who port mods: our Goggles 2 emulator with the Integra's names, buttons and menu.
Some of it is guessed, see WHAT IS CONFIRMED. No mod has been tried in it yet.


START
1. Unzip the whole folder. It needs 4 GB of free space.
2. Double-click START.bat. If Windows warns about it: More info, Run anyway.
   The first time it gets what it needs: QEMU (Windows asks for permission once), Python (only into this
   folder) and 530 MB from Google and Ubuntu. After that it starts in under a minute.
3. A window with the pretend goggles opens, after some seconds with a menu, also without any mods.


BUTTONS
   Round pad beside the picture, or arrow keys = the goggles' 5D button (Enter = OK)
   BACK, or Esc                                = the back button
   Power, held for 2 seconds                   = off
You can also click the menu itself.
Home screen: OK or right = menu, up = camera settings, down = shortcuts, left = Tinkerglass (if installed).
Ctrl+Alt+G gives the mouse back if the window holds it.


MODS
- Your own programs and installers: use  push  or adb, or the folder "files" (see below).
- Tinkerglass: on 31 December 2026 there is none for the Integra. If somebody builds one for the platform zv901,
  its zip goes into the folder "mods", with mods whose zips list zv901. Others are refused with a message.
- HaloOS has an Integra version for testers. We don't have it, so it was not tried.
Start over with new goggles: delete the folder "my-goggles".


SETTINGS
Open settings.txt with Notepad. It is read at every start.
  build = 10.00.81.98  the goggles' build number. Nobody has published the Integra's, this one is a guess.
                     If your mod checks it, put the right one here.
  adb = yes          the adb program of this computer reaches the goggles as emulator-5554. No password, but
                     only this computer can connect. Name the target:  adb -s emulator-5554 shell
  slow = yes         time in the goggles runs only as fast as this computer keeps up with. For video programs.


YOUR OWN PROGRAMS AND RECORDINGS
Put files into the folder "files". At the next start they are in /tmp/inbox inside the goggles.


THE PRETEND RADIO
A USB device inside the goggles that behaves like the radio of Goggles 2 as Naco described it. The Integra has the
same kind of radio (Pigeon); that its commands and timing are the same is our assumption.
It takes any bytes as firmware and runs none of them. Never put real radio images in here. On a real Integra the
radio's files are locked with another key than on Goggles 2, so a radio image made for Goggles 2 can't be expected
to work there. That does not show here.
In the black window:
  radio                    says what the radio is doing
  radio channel 5917       the MHz the signal is on (5917 = R8 at power-on); other channels have noise
  radio signal /data/x.bin plays a recording in Naco's format; "radio signal made-up" goes back
  radio antennas 26 22 15 off   how strong each antenna is, dB over the noise (only for programs that use pigeon_raw4)
  radio quick on           reset and loading wait a tenth of the time; "off" = as on Goggles 2
A recording for every start: put it into "files" as radio-5732.bin; the number is its MHz.
New in Update 2: pigeon_raw4 sends the raw samples of all four antennas, by Naco for Goggles 2. Here at a bit under half
of real speed; on a Mac in fast mode Naco got full speed.


AS A USB DEVICE (new in Update 3, NOT TRIED ON REAL WINDOWS YET)
The pretend goggles can show up on this PC as a plugged-in USB device, for programs that use adb.
Tinkerglass's public installer does not know these goggles yet.
1. Unplug your real goggles, so that nothing can pick the wrong ones.
2. Install the free program USBip (usbip-win2), made by someone else: https://github.com/vadimgrn/usbip-win2/releases
   It is a driver. Its maker recommends a restore point first. USB devices restart while it installs.
3. Put  usb = yes  into settings.txt and start again. The goggles plug themselves in.
Their serial number begins with EMULATOR. An install that works here is no proof that it works on real goggles.


LIVE VIDEO
The goggles can show a live picture that this PC already has, where DJI's own live picture would be.
From a drone (analog or HDZero), with a USB adapter and Open58 (https://github.com/fredericktky/Open58):
1. Start Open58-Web.bat and watch a channel there.
2. Start the emulator. The picture comes by itself (settings.txt says  live = open58).
From an HDMI capture device or any other app: type  live window NAME  in the black window. NAME is a part
of the title of that app's window. Or  live screen  for the whole screen,  live off  to stop.
What this is: the PC receives and decodes, the goggles only show the finished picture. A mod is not tested by it.
Of HDZero, the flight data that Open58 draws on top is missing;  live window Open58  should bring it (not tried).
Tried with made-up signals only: analog 18, HDZero 11 pictures a second. Not yet tried on real Windows.


WHAT IS CONFIRMED, WHAT IS NOT
There was no Integra here to compare with. "Confirmed" = somebody else read it from a real one.
- Confirmed (OpenDJI's notes): model e3t_zv901, Android 9, Android build 39158, firmware 01.11.0000, radio Pigeon.
- From DJI's manual and data sheet: 5D button and back button, no touchpad, names in the menu, 1920x1080, 100 Hz.
- GUESSED, as on Goggles 2: the build number, where mods install and how they start at power-on, DJI's service
  names, screen layers and exact screen timing, the radio's commands, timing and four antenna streams.
- GUESSED, as on Goggles 3 and N3: the codes the buttons send.
- Not known: the address of the kernel's SELinux word. That memory reads 0 here.
- Different: 2 GB of memory, a newer kernel, much slower.
- Missing: video decoder chip, head tracking, sound. The radio receives nothing real.
A mod that works here is NOT proven safe on real goggles.
A mod that fails here is a good reason not to install it.


IN THE BLACK WINDOW you can type
  shot picture.png   saves the screen (into this folder)
  key BACK           BACK button; also OK UP DOWN LEFT RIGHT
  hold 3             holds OK for 3 seconds; hold BACK 3 holds that button
  push file /data/x  copies a file into the running goggles;  pull /data/x file  gets one out
  cut                pulls the battery and switches on again
  off                switches off
  anything else      is run inside the goggles as a command


WHOSE IS WHAT
Our own files: MIT licence, except emulator\g3install.py: AGPL-3.0-or-later (it follows Tinkerglass's installer).
The sources of the programs inside the disks are in the folder "source".
Downloaded from their makers, not in this zip: QEMU (GPL-2.0), Python, Android 9 system image from Google
(https://developer.android.com/studio/terms), Ubuntu's kernel (GPL-2.0,
https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166).
Facts about the Integra: OpenDJI's notes, DJI's manual. About Goggles 2: LAP87, Naco (nacofpv).
Tinkerglass and the mods belong to their authors.
