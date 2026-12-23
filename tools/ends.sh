#!/bin/bash
# ends.sh <run> <mission, e.g. M04> [settings]: main menu -> that mission with four players -> player 1 takes its way out (step "leave") -> results -> newspaper -> next mission (bot=11, instead=). SECS= seconds, KEYS= other keys
n="$1"; m="$2"; shift 2; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"
NOBUILD=${NOBUILD-1} TAIL=0 bash "$(dirname "$0")/br.sh" "$n" "${SECS:-150}" res=1280x720 mode=1 yaw=0 spawn=60 dx=120 dz=120 bot=11 "keys=${KEYS:-4DA1A3A2A2A2DDA/4DDA2RRA/*7Q/!!4DDA2RRA/*9}" "instead=$m" intro=0 skip=1 background=1 DisableAudio=1 shotMs=2500 shots=200 players=4 "$@" 2>&1 | grep -E "error|FAIL|RESULT|saves|exit code|dialog|BUILD"
tr -d '\r' < "$D/out/runs/$n/splitscreen.log" | grep -aE "keys: '[S/*Q]|level change|players in|exception|spawn failed|engine check|differ|test:|play:|menus open|that was the last|GAME ENDED|crash" | cut -c1-240
