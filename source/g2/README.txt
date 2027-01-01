GOGGLES 2 EMULATOR FOR WINDOWS, UPDATE @U@

A pretend pair of DJI Goggles 2 in a window. Try Tinkerglass mods here before they go on real goggles.
Nothing here touches real goggles. There is none of DJI's software in it. Unofficial, free and open source.


START
1. Unzip the whole folder. It needs 4 GB of free space.
2. Double-click START.bat. If Windows warns about it: More info, Run anyway.
   The first time it gets what it needs: QEMU (Windows asks for permission once), Python (only into this
   folder) and 530 MB from Google and Ubuntu. After that it starts in under a minute.
3. A window with the pretend goggles opens, after some seconds with a menu, also without any mods.


BUTTONS
   Drag on the grey pad beside the picture, or its arrows, or arrow keys = swipe on the touchpad
   Click the middle of the pad, or Enter                                 = tap = OK
   Right-click                                                           = tap with two fingers = back
   BACK, or Esc                                                          = the BACK button
   Power, held for 2 seconds                                             = off
You can also click the menu itself. On Tinkerglass's pages the whole picture is the touchpad.
Home screen: right = menu, up = camera settings, down = shortcuts, BACK = Tinkerglass.
Ctrl+Alt+G gives the mouse back if the window holds it.


MODS
Put zips into the folder "mods", without unpacking them, and start again:
1. Tinkerglass built for Goggles 2. On 30 December 2026 there is no finished release of it. It is an open
   proposal by LAP87, for goggles firmware 01.12.0000:
   https://github.com/tinkerglass-org/tinkerglass/pull/266
   Whoever can build it runs:  pnpm tg dev build --platform=zv900
   The normal tinkerglass-0.4.0.zip is for Goggles 3 and is refused here.
2. Mods made for Goggles 2. Others are refused with a message.
The mods are there about a minute after "Ready": the top line changes to "Tinkerglass is running".
Wait for that before you press BACK: BACK during start-up skips the mods, as on real goggles.
Tried so far: that proposal with its Background and Sounds mods, in Update 4 (not again in Update 5).
Start over with new goggles: delete the folder "my-goggles".


SETTINGS
Open settings.txt with Notepad. It is read at every start.
  firmware = 01.12   for the Tinkerglass proposal above;  01.14  for Naco's mod. Only the numbers differ here.
  adb = yes          the adb program of this computer reaches the goggles as emulator-5554. No password, but
                     only this computer can connect. Name the target:  adb -s emulator-5554 shell
  slow = yes         time in the goggles runs only as fast as this computer keeps up with. For video programs.


YOUR OWN PROGRAMS AND RECORDINGS
Put files into the folder "files". At the next start they are in /tmp/inbox inside the goggles.


THE PRETEND RADIO
A USB device inside the goggles that behaves like the radio of Goggles 2 as Naco described it. It takes any bytes
as firmware and runs none of them, so it needs none of DJI's files. Never put real radio images in here.
It answers only what Naco's analog mod asks. Naco (0.5.31, unchanged) was installed with its own install.sh over
adb, with placeholder files in place of the radio images, and started and stopped. For that: firmware = 01.14 and
adb = yes in settings.txt, and no Tinkerglass zip in "mods".
In the black window:
  radio                    says what the radio is doing
  radio channel 5917       the MHz the signal is on (5917 = R8 at power-on); other channels have noise
  radio signal /data/x.bin plays a recording in Naco's format; "radio signal made-up" goes back
  radio antennas 26 22 15 off   how strong each of the four antennas is, in dB over the noise (only for mods that use
                           all four, see below)
  radio quick on           reset and loading wait a tenth of the time; "off" = as on real goggles
A recording for every start: put it into "files" as radio-5732.bin; the number is its MHz.
A start takes one to two minutes here instead of 32 seconds, and the picture is slower than real time.
The radio programs that Naco uploads are not run: the radio has its own. Mistakes in them, and wrong radio
images, can't show here.
Two kinds of samples: pigeon_iq_direct sends the signal of the better antenna, already as FM steps. pigeon_raw4 sends
the raw samples of all four antennas, 246 MB a second, and the goggles add them up. A recording of that kind (it starts
with RAW4) can be played too.
New in Update 9: the raw samples of four antennas, by Naco. Here, in the slow mode, they come at a bit under half of real
speed; on a Mac in fast mode Naco got full speed.
New in Update 8: stopping a mod that reads more than 16 KB at a time no longer crashes a Mac in fast mode (found and
fixed by Naco), and the radio loses fewer samples when the emulator is held up for a moment.


AS A USB DEVICE (new in Update 10, NOT TRIED ON REAL WINDOWS YET)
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
There were no Goggles 2 here to compare with. "Confirmed" = somebody else measured it on real ones.
- Confirmed (by the proposal above): Android version, model names, touchpad and BACK button, where mods are
  installed, how they start at power-on, screen layers.
- Confirmed (by Naco): the screen's timing, 100.08 Hz.
- From DJI's manual: names in the menu and the gestures. The look of the menu is our own.
- Carried over from our Goggles 3 emulator, not checked for Goggles 2: details of the start-up and of the
  screen library.
- Different: 2 GB of memory (real ones have 512 MB), a newer kernel, much slower.
- Pretend: the radio, for Naco's analog mod only (see above). It receives nothing real.
- Missing: Wi-Fi chip, video decoder chip, head tracking, sound. Mods with another radio program (HDZero, HaloOS,
  OpenDJI and others) can't receive anything here.
A mod that works here is NOT proven safe on real goggles.
A mod that fails here is a good reason not to install it.


IN THE BLACK WINDOW you can type
  shot picture.png   saves the screen (into this folder)
  key BACK           BACK button; also OK (tap) and UP DOWN LEFT RIGHT (swipes)
  tap, tap2          a tap, a tap with two fingers
  swipe left         a swipe; also right, up, down
  hold 3             a finger rests on the touchpad for 3 seconds; hold BACK 3 holds that button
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
Facts about Goggles 2: LAP87's proposal, the notes of Naco (nacofpv), DJI's manual.
Tinkerglass and the mods belong to their authors.
