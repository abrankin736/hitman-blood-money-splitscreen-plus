#!/bin/bash
# dry.sh: checks of our own rules without starting the game, in seconds (src/test/dry.cpp says what it can and cannot show).
# Built anew only when the source has changed.
cd "$(dirname "$0")/.." || exit 1
W="/c/Users/Aidan/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out"
if [ ! -f "$W/dry/dry.exe" ] || [ -n "$(find src -newer "$W/dry/dry.exe" -type f | head -1)" ]; then
    rm -f "$W/dry/dry.exe"
    L=$(cmd //c "$(cygpath -w tools/dry.bat)" 2>&1)
    grep -q "^compiled" <<< "$L" || { echo "DRY FAILED: does not compile"; grep error <<< "$L" | cut -c1-220; exit 1; }
fi
# everybody who ever was a target in a test run; the names are the game's, so the list stays out of the repository
P="$W/dry/people.txt"
[ -n "$(find "$P" -mmin -600 2>/dev/null)" ] || {
    { cat "$P"; grep -ahoE "target '[^']+![^']+'" "$W"/runs/*/splitscreen.log | sed "s/^target '//; s/'$//"; } 2>/dev/null | sort -u > "$P.$$" && mv "$P.$$" "$P"; }  # old runs are deleted (br.sh): added to, never begun anew
"$W/dry/dry.exe" "$(cygpath -w "$W/dump/hbm_unpacked.exe")" "$(cygpath -w "$W/dry")" | tr -d '\r'
exit ${PIPESTATUS[0]}
