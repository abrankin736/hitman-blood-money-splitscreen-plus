#!/bin/bash
# build, and only if that worked run: br.sh <run name> <seconds> [args for run_test.py]
P="/e/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; O='C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\runs'
L=$(cmd //c "$(cygpath -w "$P/tools/build.bat")" 2>&1); if ! grep -q "^built" <<< "$L"; then echo "BUILD FAILED"; grep -E "error" <<< "$L"; exit 1; fi
echo built; python -I "$P/tools/run_test.py" "$@"
L='/c/Users/Aidan/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/runs'
grep -vaE "camera view|two views|target |entries|view surf|hooked|swap chain" "$L/$1/splitscreen.log" | cut -c1-230 | tail -${TAIL:-60}
python -I "$P/tools/sheet.py" "$(cygpath -m "$L/$1")" | tail -${PICS:-1}; python -I "$P/tools/check.py" "$1"
