#!/bin/sh
# Builds hcitool, hciconfig, hciattach and btmgmt into bin/ with Android's NDK: NDK=/path/to/android-ndk-r27c sh src/bluez/build.sh
# The files here are the needed part of BlueZ 5.37 (the version the Goggles 3 have), GPL-2.0-or-later and LGPL-2.1-or-later (COPYING, COPYING.LIB). Two are changed, see "emulator:" in
# tools/hciattach.c (the type sprd) and tools/btmgmt.c (kernel 6.8 asks about "Just Works" pairings). shim/ is ours (MIT): stand-ins for two libraries that only btmgmt's own prompt uses.
set -e; cd "$(dirname "$0")"; C="${NDK:?}/toolchains/llvm/prebuilt/linux-x86_64/bin/clang --target=aarch64-linux-android28 -O2 -s -w -include strings.h -D_GNU_SOURCE -DHAVE_CONFIG_H -Ishim -I. -Ilib"; B=${OUT:-../../bin}
L="lib/bluetooth.c lib/hci.c"
$C -o $B/hcitool tools/hcitool.c src/oui.c $L
$C -o $B/hciconfig tools/hciconfig.c tools/csr.c src/textfile.c $L lib/sdp.c lib/uuid.c
$C -o $B/hciattach tools/hciattach.c tools/hciattach_*.c $L
$C -o $B/btmgmt tools/btmgmt.c src/uuid-helper.c $L lib/sdp.c lib/uuid.c src/shared/io-mainloop.c src/shared/timeout-mainloop.c src/shared/mainloop.c src/shared/util.c src/shared/queue.c src/shared/mgmt.c client/display.c
