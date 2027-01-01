#!/bin/bash
# key.sh [names]: the standard check of the build that lies in the test copy, before every package. One game after the other, about fourteen minutes. Without names all of them; only then the build counts as checked (out/key_ok.txt), and package.sh asks for that.
# BLIND=1 before it: the same without a picture (src/test/blind.h), half the load; runs are called blind_*, and it never counts for a package.
#   (first)   the rules that need no game (tools/dry.sh, seconds): names, option pages, special rounds, loadouts, ranks
#   save      four players, player 2 carries three things of the mission: saved, loaded, the very same things are back; both through our pause page
#   restart   three die one after the other, the mission goes on; the last one dies, it fails, starts again (players' reports 61 and 63)
#   contracts switched on, a target is drawn; switched off, the map starts again without one, with the free memory in small pieces (bigblock.h)
#   cards     a door opens for player 1 with player 2's keycard, and does not before
#   extras    our own extras fail on purpose, the game goes on without a crash report
#   buttons   four players with random buttons in Flatline
#   hit       player 1 hits player 2 with a hammer, then the mission ends: results, newspaper, saved, back at the missions (report 133)
#   scene     player 2 is in a scene, the others walk on and keep their cameras (report 132)
#   gate      M00: player 1 is through the gate, player 4 stands before the guard: talk and scene are his alone (report 131)
#   lean      a player behind a corner is out of sight, and in sight once he leans out; player 2 points with the right stick held
#   lot       a run of the Randomiser from the menu with two players: saved, loaded, the same run goes on (it hung at "Save game")
#   oval      player 3 opens the Oval Office: he and nobody else is in that scene, and everybody is free afterwards (report 88)
cd "$(dirname "$0")/.." || exit 1; D="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen"; ALL="save restart contracts cards extras buttons hit scene gate oval skip lean lot"; export NOBUILD=1 LINES_MAX=1; bad=0
tasklist | grep -qi hitmanbloodmoney && { echo "a game is running already, nothing done"; exit 1; }
cmp -s "$D/out/build/dinput8.dll" "$D/game/dinput8.dll" || { echo "the test copy has another build: tools/make.sh first"; exit 1; }
SUM=$(sha256sum < "$D/game/dinput8.dll" | cut -c1-64); K=key_; [ -n "$BLIND" ] && K=blind_; FULL=""; [ $# -eq 0 ] && [ -z "$BLIND" ] && FULL=1; [ -n "$FULL" ] && rm -f "$D/out/key_ok.txt"
see() { # see <name> <what check.py may complain about, or -> <lines that must be there, in this order; with ! in front: must not be there at all>
  local n="$1" may="$2" log="$D/out/runs/${K}$1/splitscreen.log" why="" at=0 hit; shift 2; [ -f "$log" ] || { echo "FAILED $n: no log"; bad=1; return; }
  why=$(python -I tools/check.py "${K}$n" | grep '^FAIL' | grep -vE "$may" | cut -c1-150); grep -aq "^Split Screen Plus, version" "$log" || why="$why no version in the log;"
  for p in "$@"; do if [ "${p:0:1}" = "!" ]; then grep -aqE "${p:1}" "$log" && why="$why  there is: ${p:1};"; else hit=$(tail -n +$((at + 1)) "$log" | grep -anE -m1 "$p" | cut -d: -f1); [ -n "$hit" ] && at=$((at + hit)) || why="$why  missing: $p;"; fi; done
  if [ -n "$why" ]; then echo "FAILED $n: $why"; bad=1; else echo "ok     $n"; fi; }
if [ $# -eq 0 ]; then O=$(bash tools/dry.sh); if [ $? = 0 ]; then echo "ok     rules without the game"; else echo "FAILED rules without the game"; grep -E "WRONG|FAILED" <<< "$O" | head -5; bad=1; fi; fi
for n in ${@:-$ALL}; do rm -f "$D/out/runs/${K}$n/splitscreen.log"; T=$SECONDS; case $n in
save) SECS=112 bash tools/saveload.sh ${K}save playon=2 'play=p 2; take Hammer_Garage; take SMG_Hacienda; take Cello!Cello$ hand; wait 1; say before; wait 48; list Cello!; say after; done' > /dev/null 2>&1
  see save - 'pause page: entry 5 chosen' '3 things of the mission stay in' 'pause page: entry 4 chosen' '4 of 4 players in the level' "load: player 2 is back .*Cello!Cello', ([0-9]+) of \1 things" 'load: player 4 is back .*[^0-9]([0-9]+) of \1 things' "play after: p2 .*hand 'Items!Cello!Cello'";;
restart) bash tools/play.sh ${K}restart M04 4 105 'wait 3; p 2; kill; wait 2; p 3; kill; wait 2; p 4; kill; wait 3; say three; p 1; kill; wait 26; say late; done' fails=1 restart=22 > /dev/null 2>&1
  see restart - '4 of 4 players in the level' 'player 4 dies \(yes\), the mission goes on' 'play three: p1 .*state 3' "mission failed: 'Everyone died" 'level change: letting go of 4' '4 of 4 players in the level' 'play late: p1 .*state 3, health 100' 'play late: p4 .*state 3, health 100';;
contracts) bash tools/play.sh ${K}contracts M06 2 72 'opt contracts 1; wait 7; say on; opt contracts 0; wait 9; say off; done' bigsplit=88 diff=3 > /dev/null 2>&1
  see contracts - 'contract: a new race' 'people, 1[0-9][0-9] can be the target' 'contract: round 1, target' 'contract: switched off' 'level change: letting go of 2' 'big block: 92685 KB wanted.*from the room set aside' '2 of 2 players in the level' 'play off: p2 .*state 3';;
cards) U="at Al11_KeyCardReader_A_08 60 -120 0; wait 0.3; use Keycard; wait 0.7"; bash tools/play.sh ${K}cards M08 3 72 "p 1; $U; say without; p 2; take UniversalCabinKeycard; p 1; $U; say with; done" > /dev/null 2>&1
  see cards - 'player 1 at a card reader, own card: none' 'play without:' 'player 1 at a card reader, own card: none' "player 1 opens a card reader with player 2's card" 'play with:'; [ "$(grep -ac "opens a card reader" "$D/out/runs/${K}cards/splitscreen.log")" = 1 ] || { echo "FAILED cards: the reader opened without a card"; bad=1; };;
extras) HAD=$(ls "$D/game/crash reports" 2>/dev/null | wc -l); bash tools/play.sh ${K}extras M01 3 70 'wait 4; break rank; wait 1; break names; wait 1; break livemap; wait 2; break vibration; wait 1; break point; wait 1; break letters; wait 3; say end; done' > /dev/null 2>&1
  see extras 'exception ' "live map: open" "extra 'rank' is switched off" "extra 'names' is switched off" "extra 'livemap' is switched off" 'live map: put away' "extra 'vibration' is switched off" "extra 'point' is switched off" "extra 'letters' is switched off" 'play end: p3 .*state 3' '!report written' '!==== (CRASH|FROZEN)'; [ "$(grep -ac "exception c0000005" "$D/out/runs/${K}extras/splitscreen.log")" -le 6 ] && [ "$(ls "$D/game/crash reports" 2>/dev/null | wc -l)" = "$HAD" ] || { echo "FAILED extras: more faults than were asked for"; bad=1; };;
buttons) bash tools/t.sh ${K}buttons 4 85 'scene=M04\M04_main.gms' bot=3 shotMs=8000 shots=12 nosave=1 > /dev/null 2>&1
  see buttons - '4 of 4 players in the level' "$(printf '\\[ *[0-9]+ f[0-9]{4}\\]')" '!==== ' "!extra '";;
hit) SECS=95 KEYS="4DA1A3A2A2A2DDA/4DDA2RRA/*98Q/4A3A3A4A3A3A3A" bash tools/ends.sh ${K}hit M01 newresults=1 diff=0 playon=2 'play=wait 1; p 1; take Hammer hand; wait 0.5; hands; to 2 70 0; turn @player2 1; press rt 0.4; wait 0.9; press rt 0.4; wait 0.9; turn @player2 0.5; press rt 0.4; wait 0.9; health' > /dev/null 2>&1
  see hit 'did not come back' '4 of 4 players in the level' 'play: health p1 100 p2 [1-8][0-9] ' 'results: our pages, for 4' "next 'M01.M01_News'" 'autosave: the main menu opens' "loaded 1, next 'hitmanbloodmoney'" 'list of missions: begins with row 3' "next 'M03.M03_Premission'" '!HideOut_Main' '!BODY: ';;
scene) bash tools/play.sh ${K}scene M03 4 46 'wait 2; p 2; opt skip 0; film 1; wait 0.6; scenecheck during; walk 2.5 0 1 0 0 0 all; wait 12; scenecheck end; done' > /dev/null 2>&1
  see scene - "scene '.* for player 2" 'keeps his own camera' 'scenecheck during: p1 locked 0 times, may move 1' 'scenecheck end: p2 locked 0 times, may move 1' 'scenecheck end: p4 locked 0 times, may move 1' '!BODY: ';;
gate) bash tools/play.sh ${K}gate M00 4 118 'opt skip 0; wait 3; p 1; press a 0.2; wait 1; press a 0.2; wait 1; goto 4547 0 -76; wait 2; press a 0.2; goto -471 0 337; wait 2; press a 0.2; p 2; goto -880 2 212; p 4; goto -830 2 49; p 3; goto -2231 82 -1219; p 1; goto -2466 82 -1115; wait 40; p 4; goto -950 2 60; wait 48; scenecheck end; done' early=1 > /dev/null 2>&1
  see gate - 'waits for somebody to come near: player 4 is there' "conversation '/M00/Dialogue/GuardAtGate.*player 4" "scene 'CUT_HitmanAtGate.* for player 4" 'player 2 comes along through the gate' 'scenecheck end: p1 locked 0 times, may move 1' 'scenecheck end: p4 locked 0 times, may move 1' '!BODY: ';;
oval) bash tools/play.sh ${K}oval M12 4 78 'opt skip 0; p 3; at posHitmanNearingOutside; wait 2; p 1; deal AssassinAlbino_01; p 3; mid HMEnterOvalOffice; wait 4; scenecheck during; wait 17; scenecheck end; done' > /dev/null 2>&1
  see oval - 'level: player 3 is locked for the showdown' 'scenecheck during: p1 locked 0 times, may move 1, menus off 0' 'scenecheck during: p3 locked [1-9]' 'level: player 3 is free again' 'scenecheck end: p1 locked 0 times, may move 1, menus off 0' 'scenecheck end: p3 locked 0 times, may move 1, menus off 0';;
skip) bash tools/play.sh ${K}skip M03 1 50 'opt skip 1; wait 2; mid TalkBoxHM; wait 7; press a 0.1; wait 8; opt skip 0; press a 0.1; wait 2.5; press a 0.1; wait 5; press a 0.1; wait 2.5; press start 0.1; wait 3; film 1; wait 2; press a 0.1; wait 2; say end; done' > /dev/null 2>&1
  see skip - 'film 1 ran for 0\.[0-9] s' "conversation 'M03/Dialogue/HMQuestionWardrobe1" "conversation 'M03/Dialogue/HMQuestionWardrobe2" 'player 1 skips the talk' 'player 1 ends his scene' '!engine check failed' '!pause page: open';;
lean) bash tools/play.sh ${K}lean M05 2 32 'wait 3; corner; turn @wall 1.5; past 300; lean 0 2.5 0 on; past 300; wait 1; p 2; press rs 0.6; wait 0.5; done' lean=1 > /dev/null 2>&1
  see lean - 'stands at a corner' 'bent 0.00 .* is BLOCKED' 'lean: player 1 to the' 'bent 1.00 .* is FREE' 'point: player 2 shows';;
lot) SECS=90 KEYS="4DA1A3A2A2A2A/*6S2DDDDDA3A3A2UA3A2LA/2A*9" bash tools/saveload.sh ${K}lot players=2 skipstart=1 randomiser=1 listrow=0 > /dev/null 2>&1
  see lot - 'randomiser: run [0-9]+, mission' 'random loadout: player 1, .* with steps' '2 of 2 players in the level' 'people move by another collection' 'pause page: entry 5 chosen' 'randomiser: save 0 keeps run' 'saved: 1' 'pause page: entry 4 chosen' '2 of 2 players in the level' 'load: player 2 is back' '!engine check failed';;
*) echo "there is no check '$n' (there are: $ALL)"; exit 1;; esac; echo "       $((SECONDS - T)) s"; done
if [ $bad = 0 ]; then echo "KEY CHECKS OK"; if [ -n "$FULL" ]; then echo "$SUM" > "$D/out/key_ok.txt"; elif [ -n "$BLIND" ]; then echo "without a picture: does not count for a package"; fi; else echo "KEY CHECKS FAILED (logs: out/runs/${K}*)"; fi; exit $bad
