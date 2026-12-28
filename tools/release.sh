#!/bin/bash
# UNCHECKED=<run> before it: a test version that has not passed tools/key.sh. It is marked as such on GitHub, and nobody is told to update to it.
# release.sh "<what is new, for players>": puts the package that tools/package.sh made last on GitHub as the newest version. Everybody who starts the game with an older one is told (src/update.h compares the time in the tag with the time of the build).
cd "$(dirname "$0")/.." || exit 1; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; Z="$D/out/package/Hitman Blood Money Split Screen Plus.zip"; no() { echo "RELEASE FAILED: $1"; exit 1; }
[ -n "$1" ] || no "say what is new"; [ -f "$Z" ] || no "no package"; [ -z "$(git status --porcelain)" ] || no "there are changes that are not committed"
V=$(grep -aoE "Split Screen Plus, version [^,]+" "$D/out/runs/${UNCHECKED:-key_buttons}/splitscreen.log" | cut -d" " -f5-); R=$(sed -E 's/.*\((.*)\)/\1/' <<< "$V"); T="package-$(cut -c1-16 <<< "$V" | tr ' ' '-' | tr -d ':')"
[[ "$T" =~ ^package-[0-9]{4}-[0-9]{2}-[0-9]{2}-[0-9]{4}$ ]] || no "version '$V' looks wrong"
[ "$(python -I -c "import sys,zipfile,hashlib; z=zipfile.ZipFile(sys.argv[1]); print(hashlib.sha256(z.read(next(n for n in z.namelist() if n.endswith('/dinput8.dll')))).hexdigest(),end='')" "$(cygpath -m "$Z")")" = "$([ -n "$UNCHECKED" ] && sha256sum < "$D/game/dinput8.dll" | cut -c1-64 || cat "$D/out/key_ok.txt")" ] || no "the zip does not hold the build that passed tools/key.sh"
git push -q origin HEAD:main && git tag -a "$T" "$R" -m "Version $V" && git push -q origin "$T" || no "git"
gh release create "$T" "$Z" $([ -n "$UNCHECKED" ] && echo --prerelease || echo --latest) --verify-tag --title "Version of $(cut -c1-16 <<< "$V")" --notes "$1" && echo "RELEASE OK: $T"
