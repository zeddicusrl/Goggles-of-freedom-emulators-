#!/bin/bash
# Unpacks every Mac zip and starts it as a person would, but with typed commands: a picture, a pulled battery, off. On a real Mac: bash source/mac/try.sh FOLDER [part of a name]
cd "$(dirname "$0")/../.." || exit 1; T=$1; R=$T/result; mkdir -p "$R"; bad=0
sw_vers; sysctl -n machdep.cpu.brand_string hw.optional.arm64; command -v python3 && python3 -V
for z in */*" - Mac - "*"$2"*.zip; do
  n=$(basename "$z" .zip | tr ' ' '-'); d=$T/$n; mkdir -p "$d"; ditto -x -k "$z" "$d"; cd "$d"/* || exit 1; s=$(ls *.command | head -1); w=15; case $n in HDZero*) w=30;; esac
  echo "::group::$n"; ls -l *.command
  ( sleep 1; printf 'sleep %s\nshot %s\nuname -m; grep -m1 part /proc/cpuinfo\n' $w "$R/$n.png"; for i in $(seq 90); do sleep 5; [ -s "$R/$n.png" ] && { screencapture -x "$R/$n-desktop.png"; break; }; done; printf 'cut\necho still here\noff\n' ) | "./$s" 2>&1 | tr '\r' '\n' | grep -v ' of [0-9]* MB $' | tee "$R/$n.txt"
  echo "::endgroup::"; for f in console.1.log qemu.err fast-mode-qemu.txt; do find my-goggles -name $f | while read -r x; do cp "$x" "$R/$n-$f"; done; done
  if [ -s "$R/$n.png" ] && grep -q '^still here' "$R/$n.txt"; then echo "$n: started, drew a picture, came back after a pulled battery"; else echo "::error::$n did not get through"; bad=1; fi
  cat "$R/$n-fast-mode-qemu.txt" 2>/dev/null; grep '^Speed' "$R/$n.txt"
  [ -n "$CI" ] && [ -s "$R/$n-desktop.png" ] && { sips -Z 1000 -s format jpeg -s formatOptions 50 "$R/$n-desktop.png" --out "$R/small.jpg" >/dev/null; echo "PICTURE $n"; base64 -b 180 -i "$R/small.jpg"; echo "END"; }
  cd - >/dev/null || exit 1; rm -rf "$d"
done; exit $bad
