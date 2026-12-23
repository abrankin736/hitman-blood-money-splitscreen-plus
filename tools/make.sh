#!/bin/bash
# make.sh: build, and say clearly whether it worked (the last line of build.bat can be a harmless note although it failed)
L=$(cmd //c "$(cygpath -w "$(dirname "$0")/build.bat")" 2>&1); if grep -q "^built" <<< "$L"; then echo "BUILD OK"; else echo "BUILD FAILED"; grep -E "error" <<< "$L" | cut -c1-220; exit 1; fi
