#!/bin/bash
# package.sh: puts together what a player needs (install, remove, the three files) in out/package on the SSD. Uses the dll that was built last. Never goes into the repo.
H="$(cd "$(dirname "$0")/.." && pwd)"; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; O="$D/out/package/Hitman Blood Money split screen"
L=key_buttons; [ -z "$UNCHECKED" ] || L="$UNCHECKED"  # UNCHECKED=<run>: a test version the owner asked for before the check; the run is one of this very build
[ -n "$UNCHECKED" ] || [ "$(cat "$D/out/key_ok.txt" 2>/dev/null)" = "$(sha256sum < "$D/game/dinput8.dll" | cut -c1-64)" ] || { echo "PACKAGE FAILED: this build has not passed tools/key.sh"; exit 1; }
V=$(grep -aoE "Split Screen Plus, version [^,]+" "$D/out/runs/$L/splitscreen.log" | cut -d" " -f5-); case "$V" in *+\)|*unknown*|"") echo "PACKAGE FAILED: version '$V' is not from a commit (commit, tools/make.sh, tools/key.sh)"; exit 1;; esac
# the log has to be one of this very file (on 29 December it was one of the day before)
grep -qa "$(sed -E 's/.*\((.*)\)/\1/' <<< "$V")" "$D/game/dinput8.dll" || { echo "PACKAGE FAILED: the run $L is of version $V, the built file is another one"; exit 1; }
rm -rf "$D/out/package"; mkdir -p "$O/files"; cp "$H/install/"*.bat "$H/install/Steam Deck.sh" "$H/install/READ ME.txt" "$O/"; cp "$H/install/dxvk-licence.txt" "$O/files/"; cp "$D/out/sdl/x86/LICENSE.txt" "$O/files/sdl-licence.txt"
cp "$D/game/dinput8.dll" "$D/game/SDL3.dll" "$D/game/d3d9.dll" "$O/files/" && echo "PACKAGE OK: $(ls "$O/files" | wc -l) files" || echo "PACKAGE FAILED"
# This build's dll and its list of functions stay here, so that a crash report which names the version can be read later.
R="$D/out/released/$(tr -d "()" <<< "$V" | tr ": " "._")"; mkdir -p "$R"; cp "$D/game/dinput8.dll" "$D/out/build/dinput8.map" "$R/" && echo "VERSION $V, kept in out/released"
# The same folder as one zip, for sending. Only what stands in this list may be in it.
cd "$D/out/package" && python -I -c "
import zipfile,glob,os,sys
n='Hitman Blood Money split screen'; ok={'Install split screen.bat','Steam Deck.sh','Remove split screen.bat','Report a problem.bat','READ ME.txt','files/dinput8.dll','files/SDL3.dll','files/d3d9.dll','files/dxvk-licence.txt','files/sdl-licence.txt'}
have={os.path.relpath(f,n).replace(os.sep,'/') for f in glob.glob(n+'/**',recursive=True) if os.path.isfile(f)}
if have!=ok: sys.exit('ZIP FAILED: '+str(have^ok))
with zipfile.ZipFile('Hitman Blood Money Split Screen Plus.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in sorted(have):
        i=zipfile.ZipInfo.from_file(n+'/'+f); i.compress_type=zipfile.ZIP_DEFLATED; i.create_system=3; i.external_attr=(0o100755 if f.endswith('.sh') else 0o100644)<<16  # Linux: the script may be started
        z.writestr(i,open(n+'/'+f,'rb').read())
print('ZIP OK:',os.path.getsize('Hitman Blood Money Split Screen Plus.zip')//1024,'KB,',len(have),'files')"
