#!/bin/bash
# key.sh [names]: the standard check of the build that lies in the test copy, before every package. One game after the other, about seven minutes. Without names all of them; only then the build counts as checked (out/key_ok.txt), and package.sh asks for that.
#   (first)   the rules that need no game (tools/dry.sh, seconds): names, option pages, special rounds, loadouts, ranks
#   save      four players, player 2 carries three things of the mission: saved, loaded, the very same things are back
#   restart   three die one after the other, the mission goes on; the last one dies, it fails, starts again (players' reports 61 and 63)
#   contracts switched on, a target is drawn; switched off, the map starts again without one, with the free memory in small pieces (bigblock.h)
#   cards     a door opens for player 1 with player 2's keycard, and does not before
#   extras    our own extras fail on purpose, the game goes on without a crash report
#   buttons   four players with random buttons in Flatline
#   oval      player 3 opens the Oval Office: he and nobody else is in that scene, and everybody is free afterwards (report 88)
cd "$(dirname "$0")/.." || exit 1; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; ALL="save restart contracts cards extras buttons oval"; export NOBUILD=1 LINES_MAX=1; bad=0
tasklist | grep -qi hitmanbloodmoney && { echo "a game is running already, nothing done"; exit 1; }
cmp -s "$D/out/build/dinput8.dll" "$D/game/dinput8.dll" || { echo "the test copy has another build: tools/make.sh first"; exit 1; }
SUM=$(sha256sum < "$D/game/dinput8.dll" | cut -c1-64); [ $# -eq 0 ] && rm -f "$D/out/key_ok.txt"
see() { # see <name> <what check.py may complain about, or -> <lines that must be there, in this order; with ! in front: must not be there at all>
  local n="$1" may="$2" log="$D/out/runs/key_$1/splitscreen.log" why="" at=0 hit; shift 2; [ -f "$log" ] || { echo "FAILED $n: no log"; bad=1; return; }
  why=$(python -I tools/check.py "key_$n" | grep '^FAIL' | grep -vE "$may" | cut -c1-150); grep -aq "^Split Screen Plus, version" "$log" || why="$why no version in the log;"
  for p in "$@"; do if [ "${p:0:1}" = "!" ]; then grep -aqE "${p:1}" "$log" && why="$why  there is: ${p:1};"; else hit=$(tail -n +$((at + 1)) "$log" | grep -anE -m1 "$p" | cut -d: -f1); [ -n "$hit" ] && at=$((at + hit)) || why="$why  missing: $p;"; fi; done
  if [ -n "$why" ]; then echo "FAILED $n: $why"; bad=1; else echo "ok     $n"; fi; }
if [ $# -eq 0 ]; then O=$(bash tools/dry.sh); if [ $? = 0 ]; then echo "ok     rules without the game"; else echo "FAILED rules without the game"; grep -E "WRONG|FAILED" <<< "$O" | head -5; bad=1; fi; fi
for n in ${@:-$ALL}; do rm -f "$D/out/runs/key_$n/splitscreen.log"; T=$SECONDS; case $n in
save) SECS=112 bash tools/saveload.sh key_save playon=2 'play=p 2; take Hammer_Garage; take SMG_Hacienda; take Cello!Cello$ hand; wait 1; say before; wait 48; list Cello!; say after; done' > /dev/null 2>&1
  see save - '3 things of the mission stay in' '4 of 4 players in the level' "load: player 2 is back .*Cello!Cello', 21 of 21" 'load: player 4 is back .*18 of 18' "play after: p2 .*hand 'Items!Cello!Cello'";;
restart) bash tools/play.sh key_restart M04 4 105 'wait 3; p 2; kill; wait 2; p 3; kill; wait 2; p 4; kill; wait 3; say three; p 1; kill; wait 26; say late; done' fails=1 restart=22 > /dev/null 2>&1
  see restart - '4 of 4 players in the level' 'player 4 dies \(yes\), the mission goes on' 'play three: p1 .*state 3' "mission failed: 'Everyone died" 'level change: letting go of 4' '4 of 4 players in the level' 'play late: p1 .*state 3, health 100' 'play late: p4 .*state 3, health 100';;
contracts) bash tools/play.sh key_contracts M06 2 72 'opt contracts 1; wait 7; say on; opt contracts 0; wait 9; say off; done' bigsplit=88 diff=3 > /dev/null 2>&1
  see contracts - 'contract: a new race' 'people, 1[0-9][0-9] can be the target' 'contract: round 1, target' 'contract: switched off' 'level change: letting go of 2' 'big block: 92685 KB wanted.*from the room set aside' '2 of 2 players in the level' 'play off: p2 .*state 3';;
cards) U="at Al11_KeyCardReader_A_08 60 -120 0; wait 0.3; use Keycard; wait 0.7"; bash tools/play.sh key_cards M08 3 72 "p 1; $U; say without; p 2; take UniversalCabinKeycard; p 1; $U; say with; done" > /dev/null 2>&1
  see cards - 'player 1 at a card reader, own card: none' 'play without:' 'player 1 at a card reader, own card: none' "player 1 opens a card reader with player 2's card" 'play with:'; [ "$(grep -ac "opens a card reader" "$D/out/runs/key_cards/splitscreen.log")" = 1 ] || { echo "FAILED cards: the reader opened without a card"; bad=1; };;
extras) K=$(ls "$D/game/crash reports" 2>/dev/null | wc -l); bash tools/play.sh key_extras M01 3 70 'wait 4; break rank; wait 1; break names; wait 1; break livemap; wait 2; break vibration; wait 1; break point; wait 1; break letters; wait 3; say end; done' > /dev/null 2>&1
  see extras 'exception ' "live map: open" "extra 'rank' is switched off" "extra 'names' is switched off" "extra 'livemap' is switched off" 'live map: put away' "extra 'vibration' is switched off" "extra 'point' is switched off" "extra 'letters' is switched off" 'play end: p3 .*state 3' '!report written' '!==== (CRASH|FROZEN)'; [ "$(grep -ac "exception c0000005" "$D/out/runs/key_extras/splitscreen.log")" -le 6 ] && [ "$(ls "$D/game/crash reports" 2>/dev/null | wc -l)" = "$K" ] || { echo "FAILED extras: more faults than were asked for"; bad=1; };;
buttons) bash tools/t.sh key_buttons 4 85 'scene=M04\M04_main.gms' bot=3 shotMs=8000 shots=12 > /dev/null 2>&1
  see buttons - '4 of 4 players in the level' "$(printf '\\[ *[0-9]+ f[0-9]{4}\\]')" '!==== ' "!extra '";;
oval) bash tools/play.sh key_oval M12 4 78 'p 3; at posHitmanNearingOutside; wait 2; p 1; deal AssassinAlbino_01; p 3; mid HMEnterOvalOffice; wait 4; scenecheck during; wait 17; scenecheck end; done' > /dev/null 2>&1
  see oval - 'level: player 3 is locked for the showdown' 'scenecheck during: p1 locked 0 times, may move 1, menus off 0' 'scenecheck during: p3 locked [1-9]' 'level: player 3 is free again' 'scenecheck end: p1 locked 0 times, may move 1, menus off 0' 'scenecheck end: p3 locked 0 times, may move 1, menus off 0';;
*) echo "there is no check '$n' (there are: $ALL)"; exit 1;; esac; echo "       $((SECONDS - T)) s"; done
if [ $bad = 0 ]; then echo "KEY CHECKS OK"; [ $# -eq 0 ] && echo "$SUM" > "$D/out/key_ok.txt"; else echo "KEY CHECKS FAILED (logs: out/runs/key_*)"; fi; exit $bad
