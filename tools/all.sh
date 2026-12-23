#!/bin/bash
# all.sh <name> <seconds> [missions, quoted, or ""] [settings]: every mission in turn with 4 players and random buttons; one block of results each. Runs are called <name>_<mission>.
name="$1"; s="$2"; list="${3:-M00 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13}"; shift 2; [ $# -gt 0 ] && shift
for m in $list; do
  echo "=== $m"
  bash "$(dirname "$0")/t.sh" "${name}_$m" 4 "$s" 'scene='"$m"'\'"$m"'_main.gms' bot=3 grab=1 seed=$RANDOM shotMs=6000 "$@" 2>&1 | grep -aE "^(FAIL|RESULT|saves|exit code)|fps lowest" | cut -c1-260
done
