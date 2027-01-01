#!/bin/sh
# sh mkroot.sh AVATAR-SBC-VRX-FOLDER BUSYBOX BUILT OUT : base.cpio (the small system) and app.img (the programs) from what build.sh and hz made in BUILT
# BUSYBOX: Ubuntu's static one for arm64. Needs qemu-aarch64-static, mke2fs, python3
set -e; cd "$(dirname "$0")"; S=$1; BB=$2; B=$3; O=$4; R=$(mktemp -d); A=$(mktemp -d); umask 022; mkdir -p "$O" $R/bin $R/sbin $R/etc $R/lib/modules $R/usr/local/bin $A/bin $A/vrx
cp "$B/hz" $R/init; ln -s ../../../init $R/usr/local/bin/hz; cp "$BB" $R/bin/busybox; chmod 755 $R/bin/busybox $R/init
for t in $(qemu-aarch64-static $R/bin/busybox --list); do [ $t = busybox ] || ln -s busybox $R/bin/$t; done
echo avatar-sbc > $R/etc/model; echo 'root:x:0:0:root:/root:/bin/sh' > $R/etc/passwd; echo 'root:x:0:' > $R/etc/group; cp ../src/start-avatar-sbc.sh $R/etc/start.sh
python3 ../cpio.py $R "$O/base.cpio"
cp "$B/view" "$B/radio" $A/bin/; chmod 755 $A/bin/*; cp -r "$S/view/fonts" "$S/view/osd" $A/vrx/; rm -f "$O/app.img"; truncate -s 48M "$O/app.img"; mke2fs -q -F -t ext4 -O ^metadata_csum -E root_owner=0:0 -L app -d $A "$O/app.img"; rm -rf $R $A; ls -la "$O"
