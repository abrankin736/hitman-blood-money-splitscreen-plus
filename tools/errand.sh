#!/bin/bash
# errand.sh <run> <kind> [players] [seconds] [settings]: the bot takes every player in turn to the nearest thing of a kind and uses it (bot=10). Kinds: 1 clothes, 4 search gate, 5 lift button, 104 clothes on offer, 115 closet, 130 body container, 134 lift, 136 weapon box, 138 light switch
n="$1"; k="$2"; p="${3:-4}"; s="${4:-45}"; shift 4 2>/dev/null
bash "$(dirname "$0")/t.sh" "$n" "$p" "$s" bot=10 by="$k" shotMs=1500 "$@" 2>&1 | grep -E "error|RESULT|FAIL|fps" || true
tr -d '\r' < "$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/runs/$n/splitscreen.log" | grep -aE "errand|test: |exception|engine check|differs|was hurt|own list|in his hand|puts|gate " | cut -c1-700
