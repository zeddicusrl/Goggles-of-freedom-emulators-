GOGGLES 3 EMULATOR FOR WINDOWS

A pretend pair of DJI Goggles 3 in a window. Try Tinkerglass mods here before they go on real goggles.
Nothing here touches real goggles. There is none of DJI's software in it. Unofficial, free and open source.


START
1. Unzip the whole folder. It needs 4 GB of free space.
2. Double-click START.bat. If Windows warns about it: More info, Run anyway.
   The first time it gets what it needs: QEMU (Windows asks for permission once), Python (only into this
   folder) and 530 MB from Google and Ubuntu. After that it starts in under a minute.
3. A window with the pretend goggles opens, after some seconds with a menu, also without any mods.
New version of the emulator: unzip it over the old folder. Your mods and settings stay.


BUTTONS
   Round pad beside the picture, or arrow keys = the goggles' multifunction button (Enter = OK)
   BACK, or Esc                                = the BACK button
   Power, held for 2 seconds                   = off
You can also click the menu itself, and Tinkerglass's pages.
Home screen: OK or right = menu, up = camera settings, down = shortcuts, left = Tinkerglass.
Ctrl+Alt+G gives the mouse back if the window holds it.


MODS
1. Put these zips into the folder "mods", without unpacking them:
   - Tinkerglass itself: tinkerglass-0.4.0.zip from
     https://github.com/tinkerglass-org/tinkerglass/releases
   - the mods' own zips from their release pages, usually called tinkerglass-mod.zip
     (rename them if two have the same name)
2. Start again. New zips are installed by themselves. The mods are there about a minute after
   "Ready": the top line changes to "Tinkerglass is running". Then open More.

With only Tinkerglass's zip you get the mods it switches on by itself, and Analog FPV.
Some mods are built for a newer Tinkerglass than 0.4.0 (Kookaburra 0.44, for example). The black
window then says so and installs nothing: they need a zip built from Tinkerglass's newest source.
Start over with new goggles: delete the folder "my-goggles".


LIVE VIDEO
The goggles can show a live picture that this PC already has, where DJI's own live picture would be.
From a drone (analog or HDZero), with a USB adapter and Open58 (https://github.com/fredericktky/Open58):
1. Start Open58-Web.bat and watch a channel there.
2. Start the emulator. The picture comes by itself (settings.txt says  live = open58).
From an HDMI capture device or any other app: type  live window NAME  in the black window. NAME is a part
of the title of that app's window. Or  live screen  for the whole screen,  live off  to stop.
Decoded in the goggles instead of the PC:  live signal 5732  records about a second of raw analog signal
(close Open58 first), and the goggles' own Analog mod decodes it, 8 times slower than real. It needs
Tinkerglass's zip in "mods". The first time it fetches numpy (about 15 MB).  live signal FILE.cs16  plays a recording.
HDZero, Avatar and Ascent signals (new in Update 5), decoded in the goggles by the mods' own code, in slow motion:
   live hdzero   needs the zip of the mod OpenOFDM in "mods", and a Tinkerglass newer than 0.4.0 that runs it
   live avatar   needs the zip of the mod Kookaburra in "mods", or its program kooka-core-goggles in "files"
   live ascent   needs nothing more
Each uses a made-up test signal, so no drone is needed.  live hdzero FILE.cs16  (or avatar, ascent) plays a recording.
Avatar and Ascent also need ffmpeg:  winget install Gyan.FFmpeg  in a new black window, then start again.
Mod builders: your own build of the decoder in the folder "files" is used first, and its speed is shown.
Close the menu with BACK to see the picture. The first Avatar picture takes one to two minutes.
What open58, window and screen are: the PC receives and decodes, the goggles only show the finished picture. A mod is not tested by it.
New in Update 6: AVATAR VIDEO FROM THE MOD'S OWN MENU. Put Kookaburra's zip and a Tinkerglass newer than 0.4.0 into "mods",
and install ffmpeg as above. In the goggles: More, Kookaburra, OK. After two to three minutes a Christmas tree
moves in slow motion, one to two pictures a second. It is a made-up signal: nothing is received or sent.

New in Update 7: A PRETEND RADIO for mods that use the goggles' own radio.
OpenIPC: put the zip of the mod Falcon (https://github.com/djedenn/Tinkerglass-Mod-Falcon) and a Tinkerglass newer
than 0.4.0 into "mods", install ffmpeg as above, type  live openipc , then in the goggles: More, Falcon, OK.
Any recording:  live radio FILE  (.cs16 or .iq). For analog: More, Analog FPV, OK, let it search and pick the channel.
All in slow motion, 30 to 90 times slower than real. If a search finds nothing, search again.

New in Update 12: WALKSNAIL AVATAR WITH OPEN-AVATAR. The mod open-avatar (https://github.com/Rockthecasbahh/open-avatar)
loads its own radio program, calls a made-up Moonlight VTX, links with it and shows its picture.
Put its zip and a Tinkerglass newer than 0.4.0 into "mods", install ffmpeg as above, put  slow = yes  into settings.txt,
start, type  live moonlight , then in the goggles: More, open-avatar, Start. The picture takes about a minute and
runs about ten times slower than real.  live off  switches the VTX off,  hold BACK 10  leaves the mod.
It says nothing about real reception, range or heat, and binding a VTX can't be tried. Not tried on real Windows yet.

Of HDZero, the flight data that Open58 draws on top is missing;  live window Open58  should bring it (not tried).
Tried with made-up signals only: analog 18, HDZero 11 pictures a second. Not yet tried on real Windows.

New in Update 9: the THEMES mod works. Memory is as big as on real goggles, about 450 MB (it was 2 GB), but more of it is free,
because DJI's own programs are not in here: a mod that fits here can still be too big for real goggles. If a mod ends by itself
or a picture never comes, try "memory = 2048" in settings.txt. The menu stays on when Tinkerglass itself is killed.
The newest Analog mod (0.9) works too.

New in Update 10: a mod that cancels large USB reads no longer crashes a Mac in fast mode (found by Naco). adb keeps its port
after a quick restart on Mac and Linux.


BLUETOOTH CONTROLLERS (new in Update 13, NOT TRIED ON REAL WINDOWS YET)
For mods that use a game controller over the goggles' Bluetooth, or that read DJI's controller. Three pretend controllers
are near the goggles: an ELRS joystick, an Xbox controller and a plain gamepad. DJI's own controller is pretended too.
Connect a real controller to this PC as usual, by cable or Bluetooth, and move a stick: it then moves all the pretend ones.
Only its sticks and buttons go in, not its radio signal. Without one they move by themselves.
In the black window:  controller  says what is going on,  controller still,  controller lx=50 a=1,  controller moving,
controller away  and  back  (switched off and on),  controller forget  (they lose their pairing).
An Xbox controller should fit at once. With others, sticks and buttons may be in another order.
No real Bluetooth is involved: it says nothing about range, delay or pairing with a real controller.


AS A USB DEVICE (new in Update 11, NOT TRIED ON REAL WINDOWS YET)
The pretend goggles can show up on this PC as a plugged-in USB device, for installers such as Tinkerglass's web page.
1. Unplug your real goggles, so that nothing can pick the wrong ones.
2. Install the free program USBip (usbip-win2), made by someone else: https://github.com/vadimgrn/usbip-win2/releases
   It is a driver. Its maker recommends a restore point first. USB devices restart while it installs.
3. Put  usb = yes  into settings.txt and start again. The goggles plug themselves in.
Their serial number begins with EMULATOR. An install that works here is no proof that it works on real goggles.


WHAT IT CAN'T DO
- The radio is pretended: it always starts, never gets hot and hears a clean signal. There is no Wi-Fi chip.
  The video chip is pretended too: ffmpeg on this computer does its work.
- The menu is our own, not DJI's system: the same five buttons, but most settings are only remembered.
- Everything is several times slower than on real goggles.
- A mod that works here is NOT proven safe on real goggles.
  A mod that fails here is a good reason not to install it.


IN THE BLACK WINDOW you can type
  shot picture.png   saves the screen (into this folder)
  key BACK           presses a button: BACK OK UP DOWN LEFT RIGHT
  cut                pulls the battery and switches on again
  off                switches off
  anything else      is run inside the goggles as a command


WHOSE IS WHAT
Our own files: MIT licence, except emulator\g3install.py: AGPL-3.0-or-later (it follows Tinkerglass's installer),
and the signal programs, see emulator\signals\README.txt (GPL-2.0 and AGPL-3.0-or-later).
The sources of the programs inside the disks are in the folder "source". The Bluetooth tools are BlueZ 5.37 (GPL-2.0-or-later,
source\src\bluez), strace is strace 6.12 (LGPL-2.1-or-later, source\src\strace).
Downloaded from their makers, not in this zip: QEMU (GPL-2.0), Python, Android 9 system image from Google
(https://developer.android.com/studio/terms), Ubuntu's kernel (GPL-2.0,
https://launchpad.net/ubuntu/+source/linux/6.8.0-166.166).
Tinkerglass and the mods belong to their authors.
