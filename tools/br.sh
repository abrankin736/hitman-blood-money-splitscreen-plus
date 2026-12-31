#!/bin/bash
# build, and only if that worked run: br.sh <run name> <seconds> [args for run_test.py]
P="/e/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; O='C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\runs'
D="/c/Users/Aidan/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; B="$D/out/build/dinput8.dll"      # build only if the source is newer than the last build; NOBUILD=1: take what is there, so that the source can be worked on meanwhile
if [ -z "$NOBUILD" ] && { [ -n "$(find "$P/src" -newer "$B" -type f 2>&1 | head -1)" ] || ! cmp -s "$B" "$D/game/dinput8.dll"; }; then
  L=$(cmd //c "$(cygpath -w "$P/tools/build.bat")" 2>&1); if ! grep -q "^built" <<< "$L"; then echo "BUILD FAILED"; grep -E "error" <<< "$L"; exit 1; fi; echo built; fi
# only the latest 60 runs stay, and those of the release check; pictures only of the latest 15. With 700 of them this took 40 seconds before every run
ls -dt "$D/out/runs/"*/ | grep -v '/key_[^/]*/$' | tail -n +61 | while read -r old; do rm -rf "$old"; done
ls -dt "$D/out/runs/"*/ | tail -n +16 | while read -r old; do ls "$old" | grep -q '^shot_' && rm -f "$old"shot_*.png; done
 python -I "$P/tools/run_test.py" "$@"
L='/c/Users/Aidan/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/runs'
grep -vaE "camera view|two views|target |entries|view surf|hooked|swap chain" "$L/$1/splitscreen.log" | cut -c1-230 | tail -${TAIL:-60}
python -I "$P/tools/sheet.py" "$(cygpath -m "$L/$1")" | tail -${PICS:-1}; python -I "$P/tools/check.py" "$1"
