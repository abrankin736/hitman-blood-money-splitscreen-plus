#!/bin/bash
# play.sh <run> <mission> <players> <seconds> '<script>' [settings]: the bot plays a little script (bot=15, the steps are explained in src/play.h). Example: play.sh lift1 M10 4 60 'p 1; by ElevatorButton_Lobby; press a; wait 5; say after; done'
[ $# -ge 5 ] || { echo "play.sh needs: run, mission, players, seconds, script (without a mission the game crashes)"; exit 1; }
n="$1"; m="$2"; p="$3"; s="$4"; do="$5"; shift 5
bash "$(dirname "$0")/t.sh" "$n" "$p" "$s" 'scene='"$m"'\'"$m"'_main.gms' bot=15 shotMs=2000 shots=200 "play=$do" "$@" 2>&1 | grep -aE "error|BUILD|RESULT|FAIL|fps lowest|saves" || true
tr -d '\r' < "$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/runs/$n/splitscreen.log" | grep -aE "play|  [0-9]+: |exception|engine check|way out|is to be searched|may pass|is refused|lift|strangle|was hurt|hits|knife|blade|in his hand|level change|letting go|mission|prompts" | cut -c1-420 | tail -${LINES_MAX:-90}
