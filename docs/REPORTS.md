# Reports from playing

Every problem or wish that came up while playing, with its number and where it stands, newest first.

- **Open**: not solved, or solved without proof that it was the same fault.
- **Tested, not played yet**: fixed and shown with the test players. "Package" says which zip has it first. The newest one is **26 December, 14:44**.

Causes and test runs of each: `NOTES.md`. What to do next: `../HANDOVER.md`, section 5.

## Open

| # | Reported | What | Where it stands |
|---|---|---|---|
| 94 | 27 Dec | Random loadouts, in contracts or always | **Built and tested (M01, M03: kit2, kit3; contracts in M06: kit4).** Other missions not run yet |
| 93 | 27 Dec | Cheats, such as unlimited money and all weapons | **Built, each one tested (ch1, ch2, ch3, chf, chd3 against chd0).** Not tested: "No notoriety" with a mission that would have added some |
| 92 | 27 Dec | A timer showing how long one has been in the mission | **Built and tested (clk1 with four players, clk2 alone)** |
| 91 | 27 Dec | Save after every mission instead of asking | **Built and tested (as9 to as12).** Found on the way: the original says "Save Successful" without checking and crashes when the profile file cannot be opened. Both fixed |
| 90 | 27 Dec | Amendment XXV: the metal detector did not work properly for the other players | **Fixed and tested (met_w3, met_past; before: met_two).** The checkpoint had one note "somebody has just come in" for everybody, and the first player used it up: the guard ignored the alarm for all the others. Each player has a note of their own now. The guard finishes with one player and then takes the next, unless there is shooting |
| 89 | 27 Dec | Rain is only to be seen in player 1's view | **Fixed and tested (Amendment XXV: rain_o before, rain_n after).** The drops of a picture were used up by the first view |
| 88 | 27 Dec | Amendment XXV: player 1 opens the Oval Office, player 2 is teleported into the scene and can do nothing afterwards; others could not use doors, items or the inventory during scenes | **Fixed and tested with players 1, 2, 3 and 4 opening the door (ov_new, ov_n2, key_oval, ov_n5; before: ov_old2).** The mission did not tell the assassin who had opened the door, so he took the player he had last dealt with. And the lock of the menus landed on whoever's menus were loaded, and stayed there |
| 87 | 27 Dec | Contracts: two points for the given method, one for any other, and a page of its own to change that | **Built; what a kill is worth is tested with every setting (M06: pts1, pts2), the extra for the top rank and for stopping the marked player is not.** Contracts, "Points": points to win, given method, any other method, top rank, stopping the marked player. It takes the place of "Wrong method costs a point" |
| 86 | 27 Dec | Contracts: an option not to start the map again when the elusive target is killed, and one that lets any method count | **Built and tested (M06: keep1, keep3).** "Keep the map" now works with every type: once the marked player has escaped or was stopped, the next target is drawn on the same map. Only "everybody down" and a won race still start it again. New: "Any method counts". Both off at first |
| 85 | 27 Dec | Contracts: only the mission's own targets are ever chosen, never anybody else | **Fixed and tested (M06: con1 before, con2_3, con2_2 after).** On the harder difficulties the map leaves people out: guards from Expert on, civilians on Professional. The mod took only people with an icon on the map, so on Professional nobody but the mission's targets was left. All tests so far ran on Rookie. Of 130 people, 3 could be the target on Professional and 93 on Expert; now 114, as on Rookie. Whoever is left out now gets an icon that is not shown |
| 83 | 26 Dec | Something is wrong with the message in the menu after a death | **Found and fixed, seen working.** "Mission failed" came up as an empty box, without words and buttons, whenever a map was open: always with three players (live map), otherwise if somebody was reading his. The game never looks for an open map there. The map now closes first, the page follows two frames later. Before: fp3. After: fp3c (three players), fp4 (four, player 3 reading the map); with two players it was right all along (fp2). Not confirmed by the owner that this is what they saw |
| 84 | 26 Dec | Results: everybody had 0 lost rating, but the team 5 | **Reproduced, explained and fixed; which of the two it was in their run is not known.** Something counted for the team that belonged to nobody: (1) a policeman or guard hurt by what a mine set off in turn - this now counts for whoever placed the mine; (2) on Professional, one's own weapon out of the shared crate left behind. What still belongs to nobody is explained above the row ("5 for the team: somebody hurt", rat8). Coin and mine alone cost nothing (rat4) |
| 82 | 26 Dec | The cut scenes at the end of a level did not play correctly | **Open: not reproduced.** The ending of mission 1 plays whole and full screen with the released version and the new one, with three and four players, also when another player leaves or presses A during it (rat1, end3old, end3new, film1, film2). The endings of missions 1, 2 (helicopter), 3 and 11 are films, during which the game stops everything else, so the two causes suspected first (an open map; player 1's body) cannot apply there. They are fixed all the same for scenes inside a level. Needed: which level, how many players, what it looked like |
| 81 | 26 Dec | Gloves and shoes in the player's colour | **Built; gloves seen in blue, green, yellow and purple.** The colour of the tie; soles stay. Option "Gloves and shoes in player colour", on. Not looked at closely: shoes, first person, open jacket |
| 80 | 26 Dec | Three players: opening the briefing closes the live map and opens it again | **Fixed, seen working (sub2).** The map still goes while a menu is open (one can save there), but is back after 0.2 s |
| 79 | 26 Dec | Subtitles are missing in cut scenes altogether, instead of showing only to the one who is in it | **Not reproduced; another fault with subtitles found and fixed.** The released version shows them to the right player and only to him: scene in M03 with four players (sub5) and with two (sub6), talk in M04 with three (talk3). But long lines ran out of the picture with three and four players; now they are broken in time (talk6). To check on the other PC: whether subtitles are switched on in the game's own options |
| 78 | 26 Dec | Three players: when the live map appears, what the players are doing is cancelled | **Fixed, seen working** with the fibre wire held while the map comes (wire0 before, wire1 after). It opened through player 1, with everything the game does to whoever opens a map. Now it opens for nobody |
| 68 | 25 Dec | "Clearing notoriety isn't set between all 4 players?" (owner: yes, seen in play) | **Not reproduced; tested for all four.** There is one notoriety number for the team. With 95, guards judge all four players by 95; after it is cleared, the next start of the level has 0 for all four (nt4). A camera tape taken by player 3 counts for the team (nt6). Not played through: the bribe page itself; it lowers the same number. If it shows again: which player, which mission, what the guards did |
| 66 | 24 Dec | Everybody is teleported to the balcony, next to the one who jumps, on the riverboat (seen by the owner in play) | **Open: not reproduced; second safeguard added.** Correction: the earlier runs (bk, bl, bm, bf) were in M06, which is The Murder of Crows; the riverboat, Death on the Mississippi, is M08. Now run in M08: player 1 jumps in first person while player 3 climbs a ladder and the others walk (rb2), player 1 vaults a fence (rb1): each only moves himself. In M06: first person (cb3), with a map open and a player down (cb8). Jumping in first person needs a run-up. With both protections off (rb3) the jump breaks off and player 1 falls out of the level, but the others are not carried along, so the old fault does not fully explain the report. New: climb.h refuses a climbing place that is not the player's own (cb4). Other possible cause: the rescue button (both sticks for a second, everybody to player 1), if player 1 was the one jumping. The log now tells: "calls everybody to player 1", "CLIMB" or "LEAP". All four players then jumped the riverboat balcony one after another, in first person (ja1) and in third person (ja3, ja5): each moved only himself. **25 December:** one way it could happen is found and closed: the rescue button pressed while player 1 jumps or climbs put the others beside him in the air. They now come to where he last stood (rs3). Whether that was it, only the log can tell. Needed: the log of the other PC |
| 63 | 24 Dec | Crash when the game has to restart because a player died during the cutscene (Flatline) | **Open: not reproduced.** Tried on this PC with memory checks on: a scene still running at the restart (fc3, fe2), death of another player and of the talking player himself during the talk with Agent Smith (fc4, fc5), three dead and the last one dying in that talk (all4). No crash. As a precaution a running scene is now switched off properly before the level is left, and the count of running scenes can no longer fall below zero, where the game stops itself. The crash report of the other PC is needed **25 December: a crash at a restart happened here for the first time, cause found and fixed** (no piece of memory large enough for the level; NOTES.md, last section). It fits this report, but whether it is the same one only the crash report of the other PC can tell |
| 61 | 24 Dec | Crash in Flatline after three players had died (23 is therefore open again) | On the other PC; its crash report is needed. Not known yet: which package, and whether it was while playing on or at a restart. Run fl1 (M04, four players, three die, the last one plays on, dies, restart; memory checks on): no crash, no memory fault. Without a gunfight 25 December: found and fixed that the body of a dead player could fly out of the level while the others play on; whether that has to do with this crash is not known **25 December: a crash at a restart happened here for the first time, cause found and fixed** (no piece of memory large enough for the level; NOTES.md, last section). It fits this report, but whether it is the same one only the crash report of the other PC can tell |
| 23 | 23 Dec | Crashes, almost always after a restart or at the end of a level, mostly after deaths and with many people shooting (also: Flatline when completed) | **Closed for now, as far as can be observed (owner, 24 December).** The crash itself was never seen in a test, so its cause is not proven. What was found and fixed at the place the owner described (level loaded, player 1 alone, the others about to appear): copies of 47 took over old memory contents; a copy that fails starts the level again instead of crashing; the wait before the others appear is a full second on every PC. 72 restarts without a crash since, 24 of them out of big fights. If it comes back: newest files of "crash reports" |

## Left as it is

| # | Reported | What | Where it stands |
|---|---|---|---|
| 41 | 24 Dec | Blood does not look right: too shiny, cut off | It is the splashes, not the puddles. Same in all views, so nothing of ours is mixed up. Pieces that ran down differently: corrected, not yet seen in a picture. Cut at corners and shine: the original's way; the owner leaves it as it is (24 December) |

## Wishes, not built

| # | Asked | What | Where it stands |
|---|---|---|---|
| 53 | 24 Dec | Countdown for everybody, contracts only | Maybe |
| 52 | 24 Dec | Short team messages, as an option | Low priority |

## Tested, not played yet

| # | Reported | What | Package |
|---|---|---|---|
| 77 | 26 Dec | **Names on the map flicker where they overlap; an option to switch them off.** Names of players who stand close together are now stacked, so they no longer lie on top of each other (tie1, tie3). New: Split screen > Names and colours > "Show names on the map", on by default (nam1, nam2) | 26 Dec, 14:44 |
| 76 | 26 Dec | **Markers of the players on the map in their colours.** They were all green (fl2) | 26 Dec, 14:44 |
| 75 | 26 Dec | **Another mod may already use the same file name.** The mod now also works as `dsound.dll` or `winmm.dll`; the installer takes the first name that is free, and leaves another mod's `d3d9.dll` alone (as_dsound, as_winmm, each with somebody else's `dinput8.dll` beside it; installer tried in seven steps). Not tried with a real other mod | 26 Dec, 14:44 |
| 74 | 26 Dec | **The live map with three players flickers.** Each change of its size left the game's zoom frame, a see-through sheet, lying over the map. Before: three different tints within seconds (fl1, fl3); after: one and the same in 100 pictures (fl4) | 26 Dec, 14:44 |
| 73 | 26 Dec | **The tie in the very colour of the suit.** It had the lighter colour of the name, and its stripes shone (tie3) | 26 Dec, 14:44 |
| 72 | 25 Dec | **The display of the other players disappears whenever a cut scene is running.** Subtitles take the place of health and weapon, and the game has one line of them for the whole screen: everybody lost his display and read the talk of somebody else. Now only the one whose scene it is sees them (cd0 before, cd1 after). The live map with three players also stays open during scenes of players 2 and 3 | 25 Dec, 01:49 |
| 71 | 25 Dec | **A cut scene does not end, and its player is stuck, when somebody kills the other person in it.** The scene ends and the player can go on at once (cd2 Flatline, cd6 cloakroom of Curtains Down). In Flatline the death of the agent still fails the mission, that is the rule of the game | 25 Dec, 01:49 |
| 70 | 25 Dec | **A cut scene does not end, and its player is stuck, when that player is shot during it.** The scene ends as soon as he goes down; he lies there and can be revived as usual (cd0 before: stuck standing in the picture; cd1, cd4 after) | 25 Dec, 01:49 |
| 69 | 25 Dec | **Laser sight wrong while another player is in a cut scene, seen with the SMG; "check all weapons".** Every view poses the bodies again, and the last one drawn stayed: with another player or a scene looking on, the gun of a player in first person was measured from the wrong pose, and laser and shots went off to the side or up. His own pose is now put back after all views. Shown with the real Silverballer with laser (lq1 before, lq2 after). SMG, M4, shotgun and sniper rifle: the same gun angle with four players as with one (ls3, lr1, lr2), and it stays the same through two scenes (lf2); those four were handed out by the test, which shows no gun model | 25 Dec, 01:11 |
| 67 | 25 Dec | **A House of Cards: everybody on the ground floor freezes when one player goes up in the lift.** The level itself stops the casino when Hitman goes up, because alone he cannot see it; one player upstairs was enough. Now it stops only when all living players are up, and starts again when one comes back (sl2, sl3, sl9). Same rule in You Better Watch Out and A Dance with the Devil, there only checked to do no harm | 25 Dec, 00:27 |
| 65 | 24 Dec | **The time to be saved should stand still while somebody revives.** Run dt1: 10.4 s left at the start of reviving, 10.5 s three seconds later | 24 Dec, 23:34 |
| 64 | 24 Dec | **When a player changes into a disguise and back, the other suits disappear.** The game has a single bundle for 47's suit, so four players shared one: the next who changed took it off the floor (bd4). Now there are as many per player as the original has for one (bd5); they are kept in a save (lie2) | 24 Dec, 23:34 |
| 62 | 24 Dec | **Some players could not change disguise in Flatline.** The patient clothes in the changing room were there once; whoever took them left nothing for the others (shown in run bd4). Clothes that lie ready in a mission now stay until every player has taken them once (bd5: three players). Changing in that room is now allowed for everyone in it, not only for the first who came in | 24 Dec, 23:34 |
| 60 | 24 Dec | **After reviving somebody the sound stays slowed down.** Happened when two players were down at the same time. Shown in run sn1 (old way: sound stays low), gone in run sn2; also when somebody dies for good and the others play on | 24 Dec, 23:00 |
| 59 | 24 Dec | **First person: hands do not have the chosen suit colour.** That view has sleeves of its own, which the colouring did not know. Run hn3: blue, red and green sleeves, the original black one unchanged; the gloves stay black, a disguise keeps its own sleeves (sn2) | 24 Dec, 23:00 |
| 58 | 24 Dec | **First person and climbing: not possible to go in a straight line.** The least slant of a stick counted as a full step to the side (a rule for keys); came in with the exact sticks of 24 December, 03:47. Now the original's rules for controllers. Run fps2: stick 10 degrees off, before 45 degrees off course, now 0; the same on a drain pipe | 24 Dec, 22:41 |
| 57 | 24 Dec | **The tie of the suit in the colour of the player.** The tie always has the colour of the player's name, no setting; it keeps it in the shade too, where the original's turns black (owner, 24 December). Seen in M03 (tie71) and, knot and shade included, in M05 (tie80) | 24 Dec, 14:11 |
| 56 | 24 Dec | (found while testing) Remote bombs of players 2 to 4 were lost after loading a save, and they had player 1's instead | 24 Dec, 12:19 |
| 55 | 24 Dec | (found while testing) With a map open, the red picture of a player who is down showed in the other views too | 24 Dec, 12:19 |
| 54 | 24 Dec | (found while testing) During a cut scene of one player the colours of the others changed a little | 24 Dec, 12:19 |
| 51 | 24 Dec | Two players: "Top and bottom" as a choice; 60 fps, display in place | 24 Dec, 12:19 |
| 50 | 24 Dec | Three players: live map in the empty quarter; 60 fps | 24 Dec, 12:19 |
| 49 | 24 Dec | Contracts: whoever stops the marked player gets a point | 24 Dec, 12:19 |
| 48 | 24 Dec | Limited revives, with the number to choose. Holding the Use button revives as well, not only a tap | 24 Dec, 12:19 |
| 47 | 24 Dec | Contracts: own target for each player and random starting places, both options | 24 Dec, 12:19 |
| 46 | 24 Dec | More blood marks (option): about 95 at once instead of 32 of each kind, 60 fps | 24 Dec, 12:19 |
| 45 | 24 Dec | Sharper floors and walls in the distance: the game can do it, it was switched off | 24 Dec, 12:19 |
| 44 | 24 Dec | Guards call for backup for each player's fight, and count armed partners who stand together | 24 Dec, 12:19 |
| 43 | 24 Dec | Things that only worked for player 1 (list in `NOTES.md`, 24 December, morning) | 24 Dec, 12:19 |
| 42 | 24 Dec | "(Player) died" with who, how and where, instead of "Agent 47 died" | 24 Dec, 12:19 |
| 40 | 24 Dec | Ties turned black or disappeared. Three causes: a fault of ours in the faster drawing; a fault of the original, which turns a tie black in the shade even with one player; and a player in first person lost his tie for everybody. All corrected, seen in all four views | 24 Dec, 03:59 |
| 39 | 24 Dec | The colour correction of the picture changed for everybody when one player entered an area that has its own: now everybody has the colours of the place he is in (seen in Mardi Gras: hotel warm for one, street green for the others) | 24 Dec, 03:59 |
| 38 | 24 Dec | Mardi Gras: the crowd was missing for some players. The game had room for the crowd of two views only, so players 3 and 4 saw empty streets; now there is room for all. The crowd also makes way for everybody and runs from whoever shoots, which never worked in this mission | 24 Dec, 03:59 |
| 37 | 24 Dec | Everybody may pause, and the picture says who did it | 24 Dec, 03:59 |
| 36 | 24 Dec | Contracts: new type "Elusive target": no mark, no distance, only who it is and the method. "Show last seen" is an option, off at first | 24 Dec, 03:59 |
| 33 | 24 Dec | Starting suits in a colour of your choice for each player: 24 colours on a panel (Options, Split screen, Names and colours, Suit colours) | 24 Dec, 03:59 |
| 12 | 23 Dec | "Mission fails: if everyone dies": last stand, deaths, mission failed and restart with everybody back all work now | 24 Dec, 03:59 |
| 35 | 24 Dec | The rank stayed on screen when the game hides its own display: it now goes away with it (cutscene of that player, subtitles, death, menus), and so do the names over the players and the contract mark | 24 Dec, 01:33 |
| 34 | 24 Dec | Loadout screen and display while playing larger still: two settings now, "Menu size" and "In-game display size", each with Original, Scaled to screen, Large and Largest | 24 Dec, 01:33 |
| 32 | 24 Dec | Controllers of other players vibrate too: when somebody held the map button to point at something, everybody else's controller buzzed (put in on purpose, now gone), and the heartbeat of a guard who had met nobody went to all. The strength on a real controller can only be judged by playing | 24 Dec, 01:33 |
| 31 | 24 Dec | The display of the other players disappears during a cut scene: they now play on with their own display | 24 Dec, 01:33 |
| 30 | 24 Dec | The rank in the corner should look better: a dark strip like the health display, bright for a few seconds when it changes | 24 Dec, 01:33 |
| 29 | 24 Dec | Map: the floor could not be changed: each player has a map of his own now, D-pad changes his floor only. Y (legend) also closed the map again at once | 24 Dec, 01:33 |
| 28 | 24 Dec | Map: somebody else moved it: only the reader's own sticks count now | 24 Dec, 01:33 |
| 27 | 24 Dec | Map: only one player could have it open: now everybody at the same time, each with his own place, zoom and floor | 24 Dec, 01:33 |
| 26 | 23 Dec | Turning 3D previews in the weapon screens were in the wrong place with the larger menus | 24 Dec, 01:33 |
| 25 | 23 Dec | Results page after a level is crowded: names once at the top, below them only figures, one column per player | 24 Dec, 01:33 |
| 24 | 23 Dec | Choosing controllers at the start of a level instead of pressing Start: a screen asks player after player to press a button, only if somebody has no controller yet and one is free (tried with pretend controllers) | 24 Dec, 01:33 |
| 22 | 23 Dec | Two players shove the same person: afterwards they could not use anything | 24 Dec, 01:33 |
| 21 | 23 Dec | Players invisible in sniper scopes | 24 Dec, 01:33 |
| 20 | 23 Dec | Players 2-4 could not use the propane tank (Flatline) | 24 Dec, 01:33 |
| 19 | 23 Dec | Other players were not searched properly | 24 Dec, 01:33 |
| 18 | 23 Dec | Walls and ceilings missing or white while another player is in a cut scene or in first person. Checked again on 24 December, indoors in Flatline: one player in a scene, one in first person, the others keep every wall | 24 Dec, 01:33 |
| 17 | 23 Dec | Aim is off in first person. Most likely cause: guns with a laser sight were fired at one shared laser dot, that of another player (which is why it was only "sometimes"). Checked again on 24 December, all four in first person: every shot goes to the middle of the own view, with and without a laser | 24 Dec, 01:33 |
| 16 | 23 Dec | Not everybody could start a cut scene | 24 Dec, 01:33 |
| 15 | 23 Dec | Cut scene played for everybody (Curtains Down): now only for the one who starts it | 24 Dec, 01:33 |
| 14 | 23 Dec | Red picture of a dying player on the other views; can also be switched off | 24 Dec, 01:33 |
| 13 | 23 Dec | Everybody was teleported when one climbed a pipe | 23 Dec, 22:22 |
| 11 | 23 Dec | Suspicion bar went past its end | 23 Dec, 22:22 |
| 10 | 23 Dec | All controllers steered player 1; swapping controllers while playing | 23 Dec, 22:22 |
| 9 | 23 Dec | Rank text lay over the map | 23 Dec, 22:22 |
| 8 | 22 Dec | Music stopped after a while | 23 Dec, 22:22 |
| 7 | 22 Dec | Holding the button to throw did nothing | 23 Dec, 22:22 |
| 6 | 22 Dec | 90 bullets in one magazine | 23 Dec, 22:22 |
| 5 | 22 Dec | A 47 is invisible while the map is open | 23 Dec, 22:22 |
| 4 | 22 Dec | Light changes when another player is in first person | 23 Dec, 22:22 |
| 3 | 22 Dec | People frozen or behaving wrongly | 23 Dec, 22:22 |

## Checked, nothing found

| # | Reported | What | Result |
|---|---|---|---|
| 2 | 23 Dec | Memory leaks on restart | None: memory stays level over many restarts |
| 1 | 22 Dec | Stretched geometry, lines from the heads | Never seen again in a test; a watcher for it exists (`meshwatch=1`) |
