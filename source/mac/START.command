#!/bin/bash
# Starts the emulator on a Mac: double-click, or in Terminal:  bash START.command
cd "$(dirname "$0")" || exit 1
export PATH="/opt/homebrew/bin:/usr/local/bin:/opt/local/bin:$PATH"
echo; echo "  @TITLE@ emulator, Update @U@. Type  off  to switch the goggles off, or  help  for more."; echo
end() { echo; [ -t 0 ] && read -r -p "Press Enter to close. " _; exit "${1:-0}"; }
# an Apple chip? "uname -m" gives the wrong answer in a Terminal that runs with Rosetta
A=; [ "$(sysctl -n hw.optional.arm64 2>/dev/null)" = 1 ] && A="arch -arm64"
[ -n "$A" ] || echo "This Mac has an Intel chip. The emulator should run, but slowly."

# --- QEMU, the program that pretends to be the goggles' computer
if ! command -v qemu-system-aarch64 >/dev/null; then
  if ! command -v brew >/dev/null; then
    echo "QEMU is missing, the free program that the emulator runs in. The usual way to get it is Homebrew:"
    echo "  1. Install Homebrew: https://brew.sh shows one line to paste into Terminal."
    echo "  2. Start this again. It then gets QEMU by itself."
    end 1
  fi
  echo "QEMU is missing, the free program that the emulator runs in. Homebrew can install it now:  brew install qemu"
  [ -n "$A" ] || echo "On an Intel Mac this can take hours, because Homebrew has no ready-made QEMU for it."
  if [ -t 0 ]; then read -r -p "Press Enter to install it, or Control+C to stop. " _; fi
  $A brew install qemu </dev/null || { echo "Homebrew could not install QEMU. The lines above say why."; end 1; }
fi

# --- Python: the Mac's or Homebrew's own, with a folder "python" here for anything extra. Nothing else is changed
P=python/bin/python3
if ! "$P" -c 'import lzma, ssl' 2>/dev/null; then
  B=
  for p in python3 python3.14 python3.13 python3.12 /usr/bin/python3; do
    p=$(command -v "$p") || continue
    [ "$p" = /usr/bin/python3 ] && ! xcode-select -p >/dev/null 2>&1 && continue      # without Apple's tools this is only a window that offers them
    "$p" -c 'import sys, lzma, ssl, venv; sys.exit(sys.version_info < (3, 9))' 2>/dev/null && { B=$p; break; }
  done
  if [ -z "$B" ]; then
    command -v brew >/dev/null || { echo "Python 3.9 or newer is missing. Get it from https://www.python.org/downloads/ and start this again."; end 1; }
    echo "Getting Python from Homebrew"; $A brew install python </dev/null || end 1; B=$(command -v python3)
  fi
  rm -rf python; "$B" -m venv python || { echo "Python could not make its folder here."; end 1; }
fi
"$P" -I -X utf8 emulator/@RUN@.py @MODELARG@"$@"
end $?
