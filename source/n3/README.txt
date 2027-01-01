GOGGLES N3 EMULATOR FOR WINDOWS, UPDATE @U@

A pretend pair of DJI Goggles N3 in a window. Try Tinkerglass mods here before they go on real goggles.
Nothing here touches real goggles. There is none of DJI's software in it. Unofficial, free and open source.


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
You can also click the menu itself, and Tinkerglass's pages.
Home screen: OK or right = menu, up = camera settings, down = shortcuts, left = Tinkerglass.
Ctrl+Alt+G gives the mouse back if the window holds it.


MODS
Put zips into the folder "mods", without unpacking them, and start again:
1. Tinkerglass built for Goggles N3, firmware 01.00.1500. On 30 December 2026
   there is no finished release of it (0.4.0 does not know these goggles).
   Whoever can build it runs this in Tinkerglass's newest source:
     pnpm tg dev build --platform=zv300
   The normal tinkerglass-0.4.0.zip is for Goggles 3 and is refused here.
2. Mods made for Goggles N3. Others are refused with a message.
The mods are there about a minute after "Ready": the top line changes to "Tinkerglass is running", and
"tinkerglass" stands at the top of the menu (Goggles N3 have no More menu).
Wait for that before you press BACK: BACK during start-up skips the mods, as on real goggles.
Tried so far: Tinkerglass's source of 30 December 2026 with its Background mod.
Start over with new goggles: delete the folder "my-goggles".


AS A USB DEVICE (new in Update 4, NOT TRIED ON REAL WINDOWS YET)
The pretend goggles can show up on this PC as a plugged-in USB device, for programs that use adb.
Tinkerglass's own installer finds them but stops: it needs a file of DJI's that is not in here. Use our Goggles 3 emulator for that.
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


YOUR OWN PROGRAMS AND RECORDINGS
Put files into the folder "files". At the next start they are in /tmp/inbox inside the goggles.
Type commands in the black window.


WHAT IS CONFIRMED, WHAT IS NOT
There were no Goggles N3 here to compare with. "Confirmed" = Tinkerglass's authors measured it on real ones.
- Confirmed: Android version, model names, button codes, where mods are installed, how they start at
  power-on, that there is no More menu.
- From DJI's manual: names in the menu, the gestures, 60 Hz. The look of the menu is our own, and several
  settings inside the pages are carried over from Goggles 3.
- Stand-in: the changed SELinux policy that Tinkerglass loads. A real problem with it can't show here.
- Carried over from our Goggles 3 emulator, not checked for Goggles N3: details of the start-up and of the
  screen library.
- Different: 2 GB of memory, a newer kernel, much slower.
- Missing: radio, video decoder chip, head tracking, USB, sound. So live video comes from outside, and mods with their own
  radio program (analog, HDZero and others) can't receive anything here.
- Not imitated: the older firmware 01.00.0900, where Tinkerglass installs differently.
A mod that works here is NOT proven safe on real goggles.
A mod that fails here is a good reason not to install it.


IN THE BLACK WINDOW you can type
  shot picture.png   saves the screen (into this folder)
  key BACK           BACK button; also OK UP DOWN LEFT RIGHT
  cut                pulls the battery and switches on again
  off                switches off
  anything else      is run inside the goggles as a command


WHOSE IS WHAT
Our own files: MIT licence, except emulator\g3install.py: AGPL-3.0-or-later (it follows Tinkerglass's installer).
The sources of the programs inside the disks are in the folder "source".
Downloaded from their makers, not in this zip: QEMU (GPL-2.0), Python, Android 9 system image from Google
(https://developer.android.com/studio/terms), Ubuntu's kernel (GPL-2.0,
https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166).
Facts about Goggles N3: Tinkerglass's source and documents, DJI's manual.
Tinkerglass and the mods belong to their authors.
