#!/bin/bash
# package.sh: puts together what a player needs (install, remove, the three files) in out/package on the SSD. Uses the dll that was built last. Never goes into the repo.
H="$(cd "$(dirname "$0")/.." && pwd)"; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; O="$D/out/package/Hitman Blood Money split screen"
rm -rf "$D/out/package"; mkdir -p "$O/files"; cp "$H/install/"*.bat "$H/install/READ ME.txt" "$O/"; cp "$H/install/dxvk-licence.txt" "$O/files/"; cp "$D/out/sdl/x86/LICENSE.txt" "$O/files/sdl-licence.txt"
cp "$D/game/dinput8.dll" "$D/game/SDL3.dll" "$D/game/d3d9.dll" "$O/files/" && echo "PACKAGE OK: $(ls "$O/files" | wc -l) files" || echo "PACKAGE FAILED"
