#!/bin/bash
# untested.sh: first look at the scenes nobody has played yet, one run after the other: hideout, lifts, search gates, way out of M10, sword woman in M11. The PC must be unlocked.
T="$(dirname "$0")"; one() { echo "=== $1"; bash "$T/play.sh" "$@"; }
echo "=== hide4"; bash "$T/br.sh" hide4 60 'scene=hideout\hideout_main.gms' res=1280x720 mode=1 yaw=0 spawn=60 dx=120 dz=120 bot=2 skip=1 background=1 DisableAudio=1 shotMs=3000 shots=30 players=4 2>&1 | grep -aE "RESULT|FAIL|fps lowest|players in the level|exception"
one lift1 M10 4 60 'list Elevator; list Hatch; list Suitcase_Diamond; list ExitAreas; p 1; by ElevatorButton_Lobby; say lobby; press a; wait 6; say called; done'
one gate3 M11 4 60 'list Frisk; list Elevator; list Partyarranger; list Partygirlassassin; list SwordCane; p 2; by ElevatorButton_Garage; say garage; press a; wait 6; say called; done'
one exit1 M10 4 70 'p 3; at Suitcase_Diamond; by Suitcase_Diamond; press b; wait 2; say case; p 1; die Afrikaaner_stuff; die Scientist_stuff; die Sheik_stuff; wait 2; p 2; mid ExitAreas; wait 2; say p2-in-exit; p 4; mid ExitAreas; wait 2; say p4-in-exit; p 2; home; wait 2; say p2-gone; p 4; press a; wait 8; say after; done'
one big1 M01 4 40 'say start; done' res=1920x1080 make=0
