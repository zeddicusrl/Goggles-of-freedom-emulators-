#!/bin/sh
# Makes the zip of Goggles View for OBS into ../out/: sh obs/pack.sh    New version: raise the number in obs/UPDATE first
set -e; cd "$(dirname "$0")/.."; U=$(cat obs/UPDATE); N="Goggles View for OBS"; F="$PWD/out/$N - Update $U.zip"; Z=$(mktemp -d); trap 'rm -rf "$Z"' EXIT; D="$Z/$N"; mkdir -p out "$D/obs"
[ ! -e "$F" ] || { echo "exists already, raise the update number: $F"; exit 1; }
cp obsview.py live.py LICENSE-MIT.txt "$D/"; cp obs/goggles-view.html obs/warning-only.html obs/view.js obs/view.css "$D/obs/"
for f in START.bat settings.txt; do sed 's/\r*$/\r/' obs/$f > "$D/$f"; done; cp obs/README.md obs/in-obs.png "$D/"
(cd "$Z"; zip -q -X -r "$F" "$N"); ls -l "$F"
