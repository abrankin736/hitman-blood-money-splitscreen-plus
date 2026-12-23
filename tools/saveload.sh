#!/bin/bash
# saveload.sh <run> [settings]: main menu -> profile -> mission 1 with four players -> save -> load (bot=11). The keys can be replaced with keys=...
n="$1"; shift; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"
TAIL=0 bash "$(dirname "$0")/br.sh" "$n" "${SECS:-105}" res=1280x720 mode=1 yaw=0 spawn=60 dx=120 dz=120 bot=11 "keys=${KEYS:-4DA1A3A2A2A2DDA/4DDA2RRA/*6S2DDDDA3A3A2DDDA3A2LA/2A*9}" intro=0 skip=1 background=1 DisableAudio=1 shotMs=1000 shots=120 players=4 "$@" 2>&1 | grep -E "error|FAIL|RESULT|saves|fps|came back|exit code|dialog|BUILD"
tr -d '\r' < "$D/out/runs/$n/splitscreen.log" | sed -n '/keys: .\*/,$p' | grep -aE "keys: '[LS/*]|level change|players in|exception|spawn|engine check|differ|save|load|is back|test:|after loading|copied from|saving:|giving|that was the last" | cut -c1-420
