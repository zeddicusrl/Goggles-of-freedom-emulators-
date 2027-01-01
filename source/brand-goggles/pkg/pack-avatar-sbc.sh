#!/bin/sh
# sh pack-avatar-sbc.sh AVATAR-SBC-VRX-FOLDER BUILT SD.IMG.XZ DOCS UPDATE : makes the Windows and the Linux zip of the AVATAR-SBC-VRX emulator into out
# BUILT: what ../avatar-sbc/mkroot.sh made (app.img, base.cpio). SD.IMG.XZ: the empty card, as in the other zips. DOCS: usr/share/doc of the unpacked library packages
set -e; cd "$(dirname "$0")"; S=$1; BT=$2; SD=$3; DOC=$4; U=$5; O=${OUT:-out}; E=..; N="AVATAR-SBC-VRX Emulator"; D=avatar-sbc-vrx-emulator; Z=$(mktemp -d); C=$Z/common; P=$C/emulator/parts/avatar-sbc
mkdir -p $P $C/licenses/libraries $C/source/src $C/sd-card "$O"; cp "$SD" $C/emulator/parts/sd.img.xz; for f in app.img base.cpio; do xz -T1 -9 -c "$BT/$f" > $P/$f.xz & done; wait
cp $E/emu.py $E/live.py $E/cpio.py run.py disks.py $C/emulator/; echo $U > $C/emulator/UPDATE; echo "This folder is the receiver's SD card. Put files here before you start the emulator." > $C/sd-card/put-files-here.txt
cp $E/src/hw.h $E/src/hz.c $E/src/font.h $E/src/gfx.h $E/src/start-avatar-sbc.sh $C/source/src/; cp -r $E/avatar-sbc $E/cpio.py $C/source/; cp t/HOW-TO-BUILD-avatar-sbc.txt $C/source/HOW-TO-BUILD.txt
tar cJf $C/source/avatar-sbc-vrx.tar.xz --sort=name --owner=0 --group=0 --transform 's|^|avatar-sbc-vrx/|' -C "$S" LICENSE THIRD_PARTY_NOTICES.md shared.h view
cp "$S/LICENSE" $C/licenses/GPL-2.0.txt; cp "$S/THIRD_PARTY_NOTICES.md" $C/licenses/AVATAR-SBC-VRX-NOTICES.txt; cp "$S/view/fonts/Exo2-OFL.txt" $C/licenses/EXO-2.txt; cp "$S/view/fonts/SourceSans3-OFL.txt" $C/licenses/SOURCE-SANS-3.txt
for p in libcairo2-dev libpixman-1-dev libfontconfig-dev libfreetype-dev libpng-dev libexpat1-dev libbrotli-dev zlib1g-dev; do cp "$DOC/$p/copyright" $C/licenses/libraries/$p.txt; done; cp /usr/share/doc/libbz2-1.0/copyright $C/licenses/libraries/bzip2.txt; cp /usr/share/doc/libc6-dev-arm64-cross/copyright $C/licenses/libraries/glibc.txt
cp ../../LICENSE-MIT.txt $C/licenses/MIT.txt; cp ../../FONT-LICENSE.txt $C/licenses/FONT.txt; sed -e '/@THEIRS@/{r t/avatar-sbc.txt' -e 'd}' -e '/^musl/d' -e 's/^BusyBox 1.36.1-6ubuntu3 /BusyBox 1.36.1-6ubuntu3.1 /;s/1:1.36.1-6ubuntu3$/1:1.36.1-6ubuntu3.1/' -e 's/^Our own files (emulator, source\/src)/Our own files (emulator, source\/src, source\/cpio.py)/' t/LICENSES.txt > $C/licenses/LICENSES.txt
crlf() { sed 's/\r*$/\r/' "$1"; }
L=$Z/l/$D-linux; W=$Z/w/$D-windows; mkdir -p $Z/l $Z/w; cp -r $C $L; cp -r $C $W
sed "s/@U@/$U/;s#@START@#In this folder: sh start.sh#" t/README-avatar-sbc.txt > $L/README.txt; sed "s/@U@/$U/;s#@START@#Unpack the zip, then double-click START.#" t/README-avatar-sbc.txt | crlf - > $W/README.txt
cp t/settings-avatar-sbc.txt $L/settings.txt; crlf t/settings-avatar-sbc.txt > $W/settings.txt; sed 's/ @MODELS@/ /' start.sh > $L/start.sh; sed "s/@U@/$U/" run.bat | crlf - > $W/emulator/run.bat; printf '@call "%%~dp0emulator\\run.bat" avatar-sbc\r\n' > $W/START.bat
for k in Linux:l Windows:w; do F="$O/$N - ${k%:*} - Update $U.zip"; [ ! -e "$F" ] || { echo "exists: $F"; exit 1; }; (cd $Z/${k#*:}; zip -q -X -r $Z/x.zip *); cp $Z/x.zip "$F"; rm $Z/x.zip; ls -l "$F"; done; rm -rf $Z
