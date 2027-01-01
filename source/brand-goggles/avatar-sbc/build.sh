#!/bin/sh
# sh build.sh AVATAR-SBC-VRX-FOLDER LIBRARIES OUT : the receiver's screen program for the emulator. view.c and menu.c stay as they are.
# LIBRARIES: a folder with include and lib of cairo, freetype and what they need, for arm64, static (see HOW-TO-BUILD.txt)
set -e; cd "$(dirname "$0")"; S=$1; L=$2; O=$3; C="aarch64-linux-gnu-gcc -O2 -mcpu=cortex-a55 -mno-outline-atomics -static -s"; mkdir -p "$O"
$C -w -I stand-ins -I "$L/include" -I "$L/include/cairo" -I "$L/include/freetype2" -Ddlopen=emu_dlopen -Ddlsym=emu_dlsym -Ddlerror=emu_dlerror "$S/view/view.c" "$S/view/menu.c" -x c platform.c -x none -o "$O/view" -L "$L/lib" -Wl,--start-group -lcairo -lpixman-1 -lfontconfig -lfreetype -lpng16 -lexpat -lbrotlidec -lbrotlicommon -lbz2 -lz -Wl,--end-group -lpthread -lm
$C -Wall -Wno-stringop-overflow -I "$S" radio.c -o "$O/radio" -lm
