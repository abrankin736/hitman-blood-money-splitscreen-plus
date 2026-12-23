#!/bin/bash
# package.sh: puts together what a player needs (install, remove, the three files) in out/package on the SSD. Uses the dll that was built last. Never goes into the repo.
H="$(cd "$(dirname "$0")/.." && pwd)"; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; O="$D/out/package/Hitman Blood Money split screen"
rm -rf "$D/out/package"; mkdir -p "$O/files"; cp "$H/install/"*.bat "$H/install/READ ME.txt" "$O/"; cp "$H/install/dxvk-licence.txt" "$O/files/"; cp "$D/out/sdl/x86/LICENSE.txt" "$O/files/sdl-licence.txt"
cp "$D/game/dinput8.dll" "$D/game/SDL3.dll" "$D/game/d3d9.dll" "$O/files/" && echo "PACKAGE OK: $(ls "$O/files" | wc -l) files" || echo "PACKAGE FAILED"
# The same folder as one zip, for sending. Only what stands in this list may be in it.
cd "$D/out/package" && python -I -c "
import zipfile,glob,os,sys
n='Hitman Blood Money split screen'; ok={'Install split screen.bat','Remove split screen.bat','READ ME.txt','files/dinput8.dll','files/SDL3.dll','files/d3d9.dll','files/dxvk-licence.txt','files/sdl-licence.txt'}
have={os.path.relpath(f,n).replace(os.sep,'/') for f in glob.glob(n+'/**',recursive=True) if os.path.isfile(f)}
if have!=ok: sys.exit('ZIP FAILED: '+str(have^ok))
with zipfile.ZipFile('Hitman Blood Money Split Screen Plus.zip','w',zipfile.ZIP_DEFLATED) as z: [z.write(n+'/'+f) for f in sorted(have)]
print('ZIP OK:',os.path.getsize('Hitman Blood Money Split Screen Plus.zip')//1024,'KB,',len(have),'files')"
