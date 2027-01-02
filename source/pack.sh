#!/bin/sh
# Makes both zips for one model into out/: sh pack.sh g3   (or g2, n3, v2, integra)
# First, on Linux, with MODEL set to that model: KEEP=1 sh setup.sh; python3 tools/mkpack.py   (writes disks.pack and parts.json for Windows)
set -e; cd "$(dirname "$0")"; M=$1; N=${M#g}; NN=$(echo $N | tr a-z A-Z); case $M in g3) T=win; U=$(cat UPDATE); PIC=emulator-overview.png; RM=README.md; EX=sdcard.py;; g2|n3) T=$M; U=$(cat $M/UPDATE); PIC=$M/emulator-overview.png; RM=$M/README.md; EX=;; v2) T=v2; U=$(cat v2/UPDATE); PIC=v2/emulator-overview.png; RM=v2/README.md; EX=v2; N=-v2; NN=V2;; integra) T=$M; U=$(cat $M/UPDATE); PIC=$M/emulator-overview.png; RM=$M/README.md; EX=; N=-integra; NN=Integra;; *) echo "usage: sh pack.sh g3|g2|n3|v2|integra"; exit 1;; esac
[ "$(cat MODEL)" = "$M" ] || { echo "MODEL says $(cat MODEL), not $M. Change it, then make the disks and disks.pack again"; exit 1; }
[ -f disks.pack ] && [ -f parts.json ] || { echo "disks.pack is missing, see the top of this file"; exit 1; }
S=goggles$N-emulator; Z=$(mktemp -d); trap 'rm -rf "$Z"' EXIT; TITLE="Goggles $NN"; [ $M = v2 ] && TITLE='FPV Goggles V2'; mkdir -p out "$Z/l/$S-linux/mods" "$Z/l/$S-linux/files" "$Z/w/$S-windows/mods" "$Z/w/$S-windows/files" "$Z/w/$S-windows/emulator" "$Z/w/$S-windows/source/tools"
L=$Z/l/$S-linux; W=$Z/w/$S-windows
cp -r build.sh setup.sh start.sh g3emu.py obsview.py obs usbcable.py live.py hostdecode.py livesignal.py livedigital.py videochip.py g3install.py LICENSE-MIT.txt LICENSE-AGPL-3.0.txt FONT-LICENSE.txt MODEL $EX bin etc src tests tools signals "$L/"
[ $M != g3 ] || { cp controller.py bluetooth-controller.png "$L/"; cp controller.py "$W/emulator/"; }
cp $PIC "$L/"; echo $U > "$L/UPDATE"; sed "s/@U@/$U/" $RM > "$L/README.md"; cp $T/mods.txt "$L/mods/put-zips-here.txt"; cp files/put-files-here.txt "$L/files/"
[ $M = g3 ] || find "$L/tests" -name '*.py' ! -name common.py ! -name start.py ! -name "$M.py" -exec rm {} +
# Only ship source. Local native/ can contain checkout trees and Mac executables.
case "$M" in
    g2|g3)
        mkdir -p "$L/native" "$W/emulator/native"
        for dst in "$L/native" "$W/emulator/native"; do
            cp native/build_tg_camera.sh native/flight.py native/fpv.py native/tg_link.py native/FLIGHT.md "$dst/"
        done
        cp native/display_probe.py "$W/emulator/native/"
        cp native/fpvbench.py native/flightbench.py native/camerabench.py "$L/native/"
        cp native/channel.h native/iqp.h native/channelbench.py native/display_probe.py native/guestbench.py native/TESTING.md "$L/native/"
        cp native/README.md native/avatar.sh native/build.sh native/picture.sh native/stream.cpp native/picture.c native/bench.py native/streambench.py "$L/native/"
        cp native/CS16.md native/CMakeLists.txt native/iq.cpp native/iqbench.py native/send_iq.py "$L/native/"
        cp tests/flight_test.py tests/channel.py tests/display_modes.py tests/stream_recovery.py tests/direct_picture.py tests/native_replay.py tests/receiver.py "$L/tests/"
        ;;
esac
[ $M = v2 ] && { find "$L/tests" -name '*.py' -exec rm {} +; cp tests/v2.py "$L/tests/"; rm -rf "$L/signals" "$L/v2/bin/UPDATE"; find "$L/bin" -type f ! -name g3boot -exec rm {} +; cp -r v2 "$W/source/"; rm -f "$W"/source/v2/README* "$W/source/v2/emulator-overview.png"; }
[ $M = g3 ] || { rm -rf "$L/src/bluez" "$L/src/strace"; for f in g3pad hcitool hciconfig hciattach btmgmt strace; do rm -f "$L/bin/$f"; done; }
crlf() { sed 's/\r*$/\r/' "$1"; }
sed "s/Goggles 3 emulator/$TITLE emulator, Update $U/" win/START.bat > "$W/START.bat"; sed "s/@U@/$U/" $T/README.txt | crlf - > "$W/README.txt"; crlf $T/mods.txt > "$W/mods/put-zips-here.txt"; cp files/put-files-here.txt "$W/files/put-files-here.txt"
cp -r g3emu.py obsview.py obs usbcable.py live.py hostdecode.py livesignal.py livedigital.py videochip.py $([ $M = v2 ] || echo signals) tools/iqconv.py g3setup.py g3install.py disks.pack parts.json win/windows.py MODEL LICENSE-MIT.txt LICENSE-AGPL-3.0.txt FONT-LICENSE.txt "$W/emulator/"; echo $U > "$W/emulator/UPDATE"
cp -r src etc bin build.sh setup.sh MODEL "$W/source/"; [ $M = g3 ] || { rm -rf "$W/source/src/bluez" "$W/source/src/strace"; for f in g3pad hcitool hciconfig hciattach btmgmt strace; do rm -f "$W/source/bin/$f"; done; }; cp tools/mkpack.py tools/made_up_telemetry.py "$W/source/tools/"
cp etc/settings-$M.txt "$L/settings.txt"; crlf etc/settings-$M.txt > "$W/settings.txt"; rm -f "$L"/etc/settings-*.txt "$W"/source/etc/settings-*.txt
find "$Z" -name __pycache__ -prune -exec rm -rf {} +
O=$PWD/out; for k in Linux:l Windows:w; do F="$O/$TITLE Emulator - ${k%:*} - Update $U.zip"; [ ! -e "$F" ] || { echo "exists already, raise the update number: $F"; exit 1; }; (cd "$Z/${k#*:}"; zip -q -X -r "$F" *); ls -l "$F"; done
