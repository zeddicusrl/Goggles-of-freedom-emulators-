#!/bin/sh
# Makes the emulator's disks. Run once: sh setup.sh        No root needed.
# It downloads about 530 MB, checks them, and takes what it needs:
#   from Google:  the Android 9 arm64 system image (Android's shell, tools and base libraries). Its terms: https://developer.android.com/studio/terms
#   from Ubuntu:  the arm64 kernel and its modules (GPL-2.0)
# Files you already have: put them into downloads/ under the same names. KEEP=1 keeps the unpacked 2.6 GB image.
set -e; cd "$(dirname "$0")"; umask 022; D=${OUT:-disks}; mkdir -p downloads tmp "$D"
for p in curl unzip ar tar mke2fs debugfs sha256sum; do command -v $p >/dev/null || { PATH=$PATH:/sbin:/usr/sbin; command -v $p >/dev/null; } || { echo "missing: $p   (Ubuntu: sudo apt install curl unzip binutils e2fsprogs qemu-system-arm python3)"; exit 1; }; done
V=6.8.0-166; N=generic_$V.166_arm64.deb; U1=https://ports.ubuntu.com/ubuntu-ports/pool/main/l/linux; U2=http://snapshot.ubuntu.com/ubuntu/20261229T000000Z/pool/main/l/linux
get() { # NAME SHA256 URL...
    f=downloads/$1; sum=$2; shift 2
    for u in "" "$@"; do
        [ -z "$u" ] || { echo "downloading $u"; curl -fL --retry 3 -o "$f" "$u" || continue; }
        [ -f "$f" ] && echo "$sum  $f" | sha256sum -c - >/dev/null 2>&1 && return 0
    done; echo "could not get $f, or it is not the file expected"; exit 1; }
I=linux-image-unsigned-$V-$N; M=linux-modules-$V-$N
if [ $(cat MODEL) = v2 ]; then . v2/setup.sh; else
A=arm64-v8a-28_r02.zip
get $A 86844d2edf6ba7c7f11261f6be3fb37788c985cfcf3b8924cfe9f57a1ccbc0a9 https://dl.google.com/android/repository/sys-img/android/$A
get $I a2555fb0fb40377bb0335f7acb283c74cfc5f2a3270747d3b5c7554ed02cd829 $U1/$I $U2/$I       # Ubuntu's usual server drops old versions, the second one keeps them
get $M e5d6ee18f8bb4c84623c274c9c60b771704983e01865d7e58382a86b1f5d38f3 $U1/$M $U2/$M
# the pretend radio needs two more modules, for USB devices made by a program. Of the package they are in (123 MB) only that piece is fetched
X=linux-modules-extra-$V-$N; P=usbip-modules-$V.part; PC="curl -r 98268352-98345213"
[ -f downloads/$P ] || for u in $U1/$X $U2/$X; do $PC -fsSL --retry 3 -o downloads/$P "$u" && break; done
get $P c06182d4223cbf29274570cc41ea90f80e1568dc50f9f139befa0b350014dd31
# the pretend Bluetooth: the kernel's own Bluetooth and its serial-line driver, two more pieces of the same package
if [ $(cat MODEL) = g3 ]; then
    BU=bluetooth-uart-$V.part; BR="curl -r 2616512-3000963"; BK=bluetooth-$V.part; KR="curl -r 107873984-108259065"
    for p in "$BU|$BR" "$BK|$KR"; do [ -f downloads/${p%%|*} ] || for u in $U1/$X $U2/$X; do ${p#*|} -fsSL --retry 3 -o downloads/${p%%|*} "$u" && break; done; done
    get $BU 0d3baabd874f12d6fc8a5e4c0c0a5e2e0be1b48cad6a2237f53cdd9a7fd55b4f
    get $BK 9bc362442d5499858489c4e7aee5b13b9a011cb20ea41d8422c25539dcd4633f
fi
echo "unpacking"; rm -rf tmp/root tmp/vendor tmp/k tmp/a; mkdir -p tmp/k tmp/a
ar p downloads/$I data.tar | tar -x -C tmp/k; ar p downloads/$M data.tar | tar -x -C tmp/k
[ -f tmp/arm64-v8a/system.img ] || unzip -q -o downloads/$A arm64-v8a/system.img arm64-v8a/NOTICE.txt -d tmp
R=tmp/root; mkdir -p $R/system/bin $R/system/lib64 $R/system/lib/modules $R/system/etc/g3 $R/sbin
for d in dev proc sys tmp vendor data cache blackbox cali; do mkdir -p $R/$d; done
S="tmp/arm64-v8a/system.img?offset=1048576"; dbg() { debugfs -R "$1" "$S" 2>/dev/null; }     # the partition starts 1 MiB into the image; no mounting
for f in bin/linker64 bin/sh bin/toybox bin/toolbox lib64/libc.so lib64/libdl.so lib64/libm.so lib64/libc++.so lib64/liblog.so lib64/libselinux.so lib64/libcutils.so lib64/libcrypto.so lib64/libz.so lib64/libpcre2.so lib64/libpackagelistparser.so lib64/libbase.so; do dbg "dump /system/$f $R/system/$f"; [ -s $R/system/$f ] || [ ${f#lib64/libpackage} != "$f" ] || { echo "not found in Google's image: $f"; exit 1; }; done
find $R/system/lib64 -size 0 -delete; for t in $(cat etc/toybox); do ln -s toybox $R/system/bin/$t; done; for t in getprop getevent; do ln -s toolbox $R/system/bin/$t; done
cp bin/g3boot $R/sbin/; G=$(cat MODEL); for f in g3init g3shell g3adbd g3usb g3panel g3syslog g3play g3live g3radio g3sparrow dji_glasses; do cp bin/$f $R/system/bin/; done; cp bin/*.so $R/system/lib64/; chmod 755 $R/system/bin/* $R/sbin/* 2>/dev/null || true
: > $R/system/lib/modules/order
head -c 14455 downloads/$P > tmp/k/lib/modules/usbip-core.ko.zst; tail -c 25662 downloads/$P > tmp/k/lib/modules/vhci-hcd.ko.zst
for m in usbip-core vhci-hcd virtio_dma_buf drm_shmem_helper virtio-gpu virtio_input; do f=$(find tmp/k/lib/modules -name "$m.ko.zst"); [ -n "$f" ] || continue; cp "$f" $R/system/lib/modules/; echo $m.ko.zst >> $R/system/lib/modules/order; done
if [ $G = g3 ]; then      # Bluetooth, controllers, and DJI's program for its own controller: src/pad.c, src/btchip.c, src/bluez, strace
    for f in g3pad hcitool hciconfig hciattach btmgmt strace; do cp bin/$f $R/system/bin/; chmod 755 $R/system/bin/$f; done; rm -f $R/system/bin/insmod; for f in insmod dji_gfsk_agent bt_light_bluez_app; do ln -s g3pad $R/system/bin/$f; done
    printf "emulator stand-in for DJI's driver of the Bluetooth chip: insmod of this file makes /dev/ttyBT0\n" > $R/system/lib/modules/sprdbt_tty.ko;
    for m in btbcm:0:13231 btintel:13824:29096 btqca:157696:17021 btrtl:194560:19486 hci_uart:304640:79812; do n=${m#*:}; tail -c +$((${n%:*} + 1)) downloads/$BU | head -c ${n#*:} > $R/system/lib/modules/${m%%:*}.ko.zst; done; cp downloads/$BK $R/system/lib/modules/bluetooth.ko.zst
    for m in ecc ecdh_generic cmac; do cp "$(find tmp/k/lib/modules -name $m.ko.zst)" $R/system/lib/modules/; done; for m in ecc ecdh_generic cmac bluetooth btbcm btintel btqca btrtl hci_uart; do echo $m.ko.zst; done > $R/system/lib/modules/order-bt
fi
cp etc/init.rc etc/props etc/telemetry.csv $R/system/etc/g3/; cp MODEL $R/system/etc/g3/model
[ $G != g3 ] || { sed -i '/^service dji_gfsk_agent/d' $R/system/etc/g3/init.rc; cat etc/init-bluetooth.rc >> $R/system/etc/g3/init.rc; }
r=$R/system/etc/g3/radio; mkdir -p $r/root/sys/class/net/wlan0; cp etc/radio/* signals/avatar-tree.hevc $r/; ln -s /system/bin/g3radio $r/ip; ln -s /system/bin/g3radio $r/iwnpi; chmod 755 $r/sh
F=$G; [ $G = integra ] && F=g2       # the Integra is built as Goggles 2: the same radio chip, screen and Android
if [ $F = g2 ]; then cp etc/init-g2.rc $R/system/etc/g3/init.rc; cp etc/props-$G $R/system/etc/g3/props; cp bin/g2tools $R/sbin/busybox; rm -f $R/system/bin/runcon; cp bin/g2tools $R/system/bin/runcon; chmod 755 $R/sbin/busybox $R/system/bin/runcon
    cp bin/g2radio $R/system/bin/; ln -s g2radio $R/system/bin/radio; ln -s g2radio $R/system/bin/fastboot
    mkdir -p $R/cali/sdr/nvram; for f in rta7_nvram_r2 rf_nvram amt; do echo "emulator stand-in for /cali/sdr/nvram/$f.bin" > $R/cali/sdr/nvram/$f.bin; done
    grep usbip-core $R/system/lib/modules/order > $R/system/lib/modules/order-usb; grep vhci-hcd $R/system/lib/modules/order >> $R/system/lib/modules/order-usb; grep -v "usbip-core\|vhci-hcd" $R/system/lib/modules/order > tmp/order; mv tmp/order $R/system/lib/modules/order; fi
if [ $G = n3 ]; then cp etc/props-n3 $R/system/etc/g3/props; fi
cp $R/system/etc/g3/props $R/system/build.prop
# a vendor partition with stand-ins for files the real start-up needs; the emulator checks them at every power-on
RF=modem_firmware/sparrow2/za530_pro; [ $F = g2 ] && RF=modem_firmware/pigeon
W=tmp/vendor; mkdir -p $W/etc/selinux $W/firmware $W/$RF $W/lib64 $W/bin
for f in etc/selinux/precompiled_sepolicy etc/selinux/vendor_file_contexts firmware/wifi_board_ww.ini $RF/stand-in.bin lib64/libstand_in.so bin/stand_in; do printf 'emulator stand-in for /vendor/%s\n' $f > $W/$f; done
if [ $F != g2 ]; then      # what a mod loads into the radio chip: any bytes do, the pretend radio only counts them
    mkdir -p $R/cali/sdr/nvram; for f in $W/modem_firmware/sparrow2/bootarea.img $(for n in scp.img share_info.bin pwr.bin cp_nvram.bin ipc.bin dsp.img l1c.img cp.img ap.img; do echo $W/$RF/$n; done) $R/cali/sdr/nvram/amt.bin $R/cali/sdr/nvram/rf_nvram.bin; do printf 'emulator stand-in, not firmware\n' > $f; done
fi
[ $F != g2 ] || { yes 'emulator stand-in for bootarea.img' | head -c 188416 > $W/$RF/bootarea.img; }        # the size of the real one, nothing of its content
(cd $W && find . -type f | sort | xargs sha256sum | sed 's|\./|/vendor/|') > $R/system/etc/g3/vendor.sha256
fi
mk() { rm -f "$D/$1.img"; truncate -s $2 "$D/$1.img"; mke2fs -q -F -t ext4 -O ^metadata_csum -L $1 ${3:+-d $3} "$D/$1.img"; }
echo "making the disks"; mk system 160M $R; mk vendor 128M $W; mk data 512M; mk cache 64M; mk blackbox 256M
K=$(ls tmp/k/boot/vmlinuz-*); gzip -dc "$K" > "$D/kernel" 2>/dev/null || cp "$K" "$D/kernel"
[ -n "$KEEP" ] || rm -rf tmp; echo "ready. Next: python3 g3emu.py /tmp/my-goggles"
