#!/bin/sh
# Compiles the emulator's own programs from src/ into bin/. Only needed after changing them: bin/ comes ready. Needs the Android NDK (r27 was used): NDK=... sh build.sh
set -e; cd "$(dirname "$0")"; mkdir -p bin signals; S=src
C="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang --target=aarch64-linux-android28 -O2 -std=gnu11 -Wall -Wno-unused-result -s"
$C -static -nostdlib -ffreestanding -fno-stack-protector -o bin/g3boot $S/g3boot.c; $C -o bin/g3init $S/g3init.c -ldl
$C -o bin/g3shell $S/g3shell.c; $C -o bin/g3adbd $S/adbd.c; $C -o bin/g3usb $S/usb.c; $C -O3 -o bin/g3panel $S/panel.c -lm; $C -o bin/g3syslog $S/syslog.c; $C -o bin/g3play $S/play.c; $C -o signals/pace $S/pace.c; $C -w -o signals/moonlight-tx $S/signals/moonlight-tx.c -lm; $C -O3 -o bin/g3live $S/live.c; $C -o bin/g2tools $S/g2tools.c
$C -o bin/g2radio $S/radio.c -lm; $C -shared -fPIC -Wl,-soname,libg2radio.so -o bin/libg2radio.so $S/radioexec.c
$C -o bin/g3radio $S/g3radio.c; $C -O3 -Wno-misleading-indentation -Wno-parentheses -Wno-empty-body -o bin/g3sparrow $S/sparrow2.c -lm
$C -Wno-misleading-indentation -Wno-empty-body -o bin/g3pad $S/pad.c $S/btchip.c -lm      # hcitool, hciconfig, hciattach, btmgmt: src/bluez/build.sh; strace: src/strace/build.sh
$C -shared -fPIC -fvisibility=hidden -Wl,-soname,libduml_hal.so -o bin/libduml_hal.so $S/hal.c $S/vdec.c
$C -shared -fPIC -fvisibility=hidden -Wl,-soname,libduml_vcodec.so -o bin/libduml_vcodec.so $S/vcodec.c -Lbin -lduml_hal
$C -shared -fPIC -fvisibility=hidden -Wl,-soname,libduml_fb.so -o bin/libduml_fb.so $S/fb.c -Lbin -lduml_hal
$C -shared -fPIC -fvisibility=hidden -Wl,-soname,libg2ashmem.so -o bin/libg2ashmem.so $S/ashmem.c
$C -shared -fPIC -fvisibility=hidden -Wl,-soname,libew_gls.so -o bin/libew_gls.so $S/ew.c
$C -o bin/dji_glasses $S/glasses.c -Lbin -lduml_hal -lew_gls -lm; ls -l bin
