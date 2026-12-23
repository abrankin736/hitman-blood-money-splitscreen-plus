#!/bin/bash
# finish.sh <run> [settings]: main menu -> mission 1 with four players -> both targets die -> player 3 takes the way out -> cut scene -> what follows (bot=11, finish=, by=106, first=)
n="$1"; shift; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; A=$(printf '4A%.0s' $(seq 1 ${PRESSES:-20}))
TAIL=0 bash "$(dirname "$0")/br.sh" "$n" "${SECS:-200}" res=1280x720 mode=1 yaw=0 spawn=60 dx=120 dz=120 bot=11 "keys=${KEYS:-4DA1A3A2A2A2DDA/4DDA2RRA/*/$A}" finish=DonChilean by=106 first=3 intro=0 skip=1 background=1 DisableAudio=1 shotMs=2500 shots=200 players=4 "$@" 2>&1 | grep -E "error|FAIL|RESULT|saves|fps|came back|exit code|dialog|BUILD"
tr -d '\r' < "$D/out/runs/$n/splitscreen.log" | sed -n '/keys: .\*/,$p' | grep -aE "keys: '[S/*]|level change|players in|exception|spawn failed|engine check|differ|test:|errand p|menus open|that was the last" | cut -c1-220
