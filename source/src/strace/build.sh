#!/bin/sh
# bin/strace is strace 6.12 (LGPL-2.1-or-later, https://strace.io), unchanged, linked with Ubuntu's glibc (LGPL-2.1) into one file. The goggles have a strace of their own, which mods use.
# Its complete source: https://github.com/strace/strace/releases/tag/v6.12   glibc's: https://launchpad.net/ubuntu/+source/glibc
# To build it again or with another glibc:  sudo apt install gcc-aarch64-linux-gnu;  sh src/strace/build.sh strace-6.12.tar.xz
set -e; T=$(realpath "$1"); B=$(cd "$(dirname "$0")/../../bin" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cd "$W"; tar xJf "$T" --strip-components=1
./configure -q --host=aarch64-linux-gnu --enable-mpers=no --disable-gcc-Werror LDFLAGS=-static; make -s -j"$(nproc)"; aarch64-linux-gnu-strip -o "$B/strace" src/strace
