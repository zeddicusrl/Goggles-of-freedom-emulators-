# Goggles View for OBS

Brings the picture of your goggles tools into [OBS Studio](https://obsproject.com/), so that you can record or stream it, and puts a big red **SIGNAL LOST** over it when the picture stops.

**For the bench and for recording. Not for flying:** the whole delay from camera to OBS was never measured, and the warning only comes half a second after the last picture.

![In OBS: the sample video arriving, and three seconds after it stopped](in-obs.png)

## Start it

1. Unpack the zip. Windows: start `START.bat` (the first time it gets Python into its folder, 15 MB). Linux and Mac: `python3 obsview.py`.
2. In OBS: **Sources**, **+**, **Browser**, OK. Tick **Local file** and choose `goggles-view.html` in the folder `obs`. Width 1920, height 1080. OK.
3. To see it work without a drone, type `test` into the black window: a made-up picture that goes away for 5 of every 15 seconds.

The order doesn't matter: start OBS or Goggles View first, they find each other.

## Where the picture comes from

Write it into `settings.txt`, or type it while it runs:

| Type | Picture |
|---|---|
| `open58` | what [Open58](https://github.com/fredericktky/Open58) shows (analog or HDZero, with its USB adapter) |
| `receiver 5600` | a receiver program on the same computer that sends MPEG-TS video (H.264 or H.265) to `udp://127.0.0.1:5600`. Needs ffmpeg |
| `camera NAME` | an HDMI capture device. Needs ffmpeg |
| `window NAME`, `screen` | a window or the whole screen |
| `test` | made up |

**Open58 has its own page for OBS**, with the flight data of HDZero on it, which is missing here. Ours adds the warning: with its usual setting, Open58's page keeps showing the last picture. You can have both: its page, and our `warning-only.html` on top of it.

**From an emulator:** in the source, not in the emulators' zips yet. `obs = yes` in `settings.txt`, and OBS gets the live picture that goes into the goggles. To show the goggles' whole screen with menus, take the emulator's window with OBS's own Window Capture and put `warning-only.html` above it. That one also says when the goggles themselves stopped.

## What it says

| In OBS | Means |
|---|---|
| **SIGNAL LOST**, old picture grey | no new picture for half a second, or Goggles View stopped or hangs (one second) |
| **SIGNAL LOST** below a moving picture | Open58 has no lock any more and shows snow |
| **GOGGLES STOPPED** | the emulator takes no pictures any more |
| **NO PICTURE** | Goggles View is not running |
| yellow: picture has not changed | exactly the same picture for two seconds. Some receivers and capture devices repeat the last one; a still menu looks the same |

**It can't know:** snow that comes through a capture device, a window or `receiver` looks like a picture. A receiver that draws its own moving clock or menu over a dead picture also looks alive. Signals that a mod decodes inside the pretend goggles are not checked, and it says so.

## Tried, and not

- **Tried:** OBS 32.2.2 on a Linux server, with this page as its Browser source: every line of the table except "goggles stopped", with a stand-in for Open58 and with H.265 over UDP, and recorded to a file with the warning in it. "Goggles stopped" was tried with the Goggles 3 emulator, without OBS. `python3 tests/obsview.py` (in the source) checks the rules.
- **Speed:** that server has no graphics card and OBS itself dropped pictures; about 11 new pictures a second were in the recording. Goggles View took in 720p at 55 to 60.
- **Real Windows 11, Update 2** (1 January 2027): in OBS 33.1.0 (portable), 1920 x 1080 at 60 a second, recorded: 29.7 and 29.9 different pictures a second of the 30 made up ones, and the warning about 0.5 to 0.6 s after the last movement, gone again when the picture came back. This bench by ChatGPT. `window`, looked at without OBS: full size on a screen set to 150 %, also behind another window, about 30 a second. `screen`: about 19.
- **`receiver`, on Linux:** hands over each picture 70 ms after its data came in (Update 1: 269), with made-up 720p video at 30 a second. That is this program's part, without radio, OBS or screen.
- **Not tried:** a real receiver or adapter, a capture device, `receiver` on Windows, several screens with different zoom, a Mac.

It only reads. It answers on this computer only, port 5780, and refuses other web pages in your browser.

No code of OBS or Open58 is in here. MIT.
