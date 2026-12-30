#!/bin/bash
# Puts the split screen mod into Hitman Blood Money on a Steam Deck or another Linux PC (Steam with Proton), or takes it out again.
# In desktop mode: double-click, "Execute". It only adds files, none of the game's own files is changed, and it asks whether to copy your saves first.
# From a terminal: bash "Steam Deck.sh" [install|remove] [game folder]
if [ ! -t 1 ] && [ -z "$HBM_WINDOW" ]; then  # opened with a double-click: a window to read in
    export HBM_WINDOW=1
    for t in konsole xterm gnome-terminal; do
        command -v $t > /dev/null || continue
        if [ $t = gnome-terminal ]; then exec $t -- bash "$0" "$@"; else exec $t -e bash "$0" "$@"; fi
    done
fi
bye() { [ ! -t 0 ] || read -rp "Press Enter to close. " _; exit "$1"; }
no() { printf '\n%s\nNothing was changed.\n' "$1"; bye 1; }
yes() {  # a question to answer with y or n, and Enter. Asked again until it is one of them
    local a
    while read -rp "$1 (y/n) " a; do
        case "${a//[[:space:]]/}" in [yY] | [yY][eE][sS]) return 0 ;; [nN] | [nN][oO]) return 1 ;; esac
        echo "Please type y or n."
    done
    no "No answer."
}
sum() { sha256sum < "$1" | cut -c1-64 | tr a-f A-F; }

what="$1"; game="$2"; from="$(cd "$(dirname "$0")" && pwd)/files"; ID=6860
if [ -z "$game" ]; then
    roots=("$HOME/.steam/steam" "$HOME/.steam/root" "$HOME/.local/share/Steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam")
    while read -r p; do roots+=("$p"); done < <(cat "${roots[@]/%//steamapps/libraryfolders.vdf}" 2> /dev/null | sed -nE 's/.*"path"[[:space:]]+"([^"]+)".*/\1/p')
    roots+=(/run/media/*/ /run/media/*/*/)
    for p in "${roots[@]}"; do
        p="${p%/}/steamapps/common/Hitman Blood Money"
        [ -f "$p/HitmanBloodMoney.exe" ] && { game="$p"; break; }
    done
fi
[ -f "$game/HitmanBloodMoney.exe" ] || no "Hitman Blood Money was not found. Please install it in Steam first."
game="$(cd "$game" && pwd)"; list="$game/splitscreen_files.txt"
printf 'Hitman Blood Money: Split Screen Plus\n\nGame folder: %s\n' "$game"
[ ! -t 0 ] || printf 'Answer each question with y or n, then press Enter. (No keyboard? Hold the STEAM button and press X.)\n\n'
! pgrep -f 'HitmanBloodMoney\.exe' > /dev/null || no "The game is running. Please close it and try again."

known() { [ -f "$list" ] && tr -d '\r' < "$list" | grep -qxF "$1|$(sum "$game/$1")"; }  # this very file came from the mod
foreign() { [ -e "$game/$1" ] && ! known "$1"; }

if [ -z "$what" ]; then
    what=install
    if [ -f "$list" ] && [ -t 0 ]; then
        echo "The mod is already installed."
        if yes "Update it to the version in this folder?"; then :
        elif yes "Remove the mod?"; then what=remove
        else printf "\nNothing was changed.\n"; bye 0; fi
    fi
fi

if [ "$what" = remove ]; then
    [ -f "$list" ] || no "The split screen mod is not installed."
    left=0
    for f in dinput8.dll dsound.dll winmm.dll SDL3.dll d3d9.dll; do
        [ -e "$game/$f" ] || continue
        if known "$f"; then rm "$game/$f" && echo "removed $f"
        elif tr -d '\r' < "$list" | grep -q "^$f|"; then left=1; echo "left alone: $f was changed by something else"; fi
    done
    rm -f "$game/"{options.ini,splitscreen.ini,splitscreen.log,splitscreen_before.log,HitmanBloodMoney_d3d9.log,loadout.txt,splitscreen_files.txt}
    rmdir "$game/music/"{calm,alarm,event,menu} "$game/music" 2> /dev/null
    [ ! -d "$game/music" ] || echo "left there: music (your own files are in it)"
    for f in "crash reports" "older logs" records.ini upgrades.txt bought.txt; do [ ! -e "$game/$f" ] || echo "left there: $f (delete it yourself if you do not need it)"; done
    [ $left = 0 ] && printf '\nDone. The game is as it was before.\n' || printf '\nDone, except for the file named above.\n'
    echo "Please empty the launch options of the game in Steam as well. Your saves were not touched."
    bye 0
fi
[ "$what" = install ] || no "Unknown: $what (install or remove)"

for f in dinput8.dll SDL3.dll; do [ -f "$from/$f" ] || no "The file $f is missing. Please extract the whole folder first."; done
[ "$(sum "$game/HitmanBloodMoney.exe")" = B45BF59665F98B6547152218F33A0FE006836290F004960A49C37918F22D2713 ] || no "This is a different version of the game (the mod is made for version 1.2 from Steam)."
if foreign dinput8.dll && grep -qa hbm-coop "$game/dinput8.dll"; then no "The online co-op mod (hbm-coop) is installed. Both mods add players to the game, they do not work together."; fi
as=""; for f in dinput8.dll dsound.dll winmm.dll; do foreign $f || { as=$f; break; }; done
[ -n "$as" ] || no "Other mods already use dinput8.dll, dsound.dll and winmm.dll. This mod needs one of these names."
! foreign SDL3.dll || no "There is already a file SDL3.dll in the game folder that is not from this mod."

# The saves lie in the little Windows that Proton made for the game.
found=0
for saves in "${game%/common/*}/compatdata/$ID/pfx/drive_c/users/steamuser/"{Documents,"My Documents"}"/Hitman Blood Money"; do
    [ -d "$saves" ] || continue
    found=1; same=""
    for c in "$saves - copy before split screen "*; do [ -d "$c" ] && diff -rq "$saves" "$c" > /dev/null && same="$c"; done
    if [ -n "$same" ]; then echo "Your saves are already in an earlier copy: $same"
    elif [ -t 0 ] && ! yes "Copy your saves first?"; then echo "Your saves were not copied. The mod does not change them by being installed."
    else
        c="$saves - copy before split screen $(date '+%Y-%m-%d %H.%M.%S')"
        cp -a "$saves" "$c" && diff -rq "$saves" "$c" > /dev/null || no "Your saves could not be copied completely."
        echo "Your saves were copied to: $c"
    fi
    break
done
[ $found = 1 ] || echo "No saves found, so there was nothing to copy."

# d3d9.dll (DXVK) stays out: Proton brings its own. One of ours from a Windows PC goes.
drop=(); for f in dinput8.dll dsound.dll winmm.dll d3d9.dll; do [ $f != $as ] && [ -e "$game/$f" ] && known $f && drop+=("$f"); done
new="$as|$(sum "$from/dinput8.dll")"$'\n'"SDL3.dll|$(sum "$from/SDL3.dll")"
old=""; [ ! -f "$list" ] || old="$(tr -d '\r' < "$list")"
printf '%s\n%s\n' "$old" "$new" | sed '/^$/d' | sort -u > "$list" || no "The game folder cannot be written to."  # old and new: a copy that fails half way is still known as ours
for f in "${drop[@]}"; do rm "$game/$f"; done
cp "$from/dinput8.dll" "$game/$as" && cp "$from/SDL3.dll" "$game/SDL3.dll" || { echo "The files could not be copied. Is the disk full? Please try again."; bye 1; }
printf '%s\n' "$new" > "$list"
mkdir -p "$game/music/"{calm,alarm,event,menu}

line="WINEDLLOVERRIDES=\"${as%.dll}=n,b\" %command%"
clip=""
if command -v qdbus > /dev/null && qdbus org.kde.klipper /klipper setClipboardContents "$line" > /dev/null 2>&1; then clip=1
elif [ -n "$WAYLAND_DISPLAY" ] && command -v wl-copy > /dev/null && wl-copy "$line" 2> /dev/null; then clip=1; fi
printf '\nThe mod is installed. One last step, needed only the first time:\n\n'
echo "  1. In Steam, right-click Hitman: Blood Money and choose Properties, General."
echo "  2. Put this line into the box \"Launch options\":"
printf '\n       %s\n\n' "$line"
[ -z "$clip" ] || echo "     It is copied already: right-click in the box and choose Paste."
echo "  Without this line the game starts as before, without the mod."
printf '\nIn the game: Options, Split screen. To take the mod out again, open this file once more.\n'
bye 0
