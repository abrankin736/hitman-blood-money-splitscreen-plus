# Reports from playing

Every problem or wish that came up while playing, newest at the top of each list. One line each, with where it stands.

- **Open**: known, not fixed yet.
- **Built**: written, not tested yet.
- **Tested**: fixed, and shown with the test players. Nobody has played it yet.
- **Confirmed**: tried by real players and fine.

"Package" says which zip has it. The last one sent is **24 December, 01:33**; "next" is the one after it.

## Open

| # | Reported | What | Where it stands |
|---|---|---|---|
| 23 | 23 Dec | Crashes, almost always after a restart or at the end of a level, mostly after deaths and with many people shooting (also: Flatline when completed) | **First in line.** Not reproduced for certain yet. A full cleanup at every restart and a crash report file are built |
| 12 | 23 Dec | "Mission fails: if everyone dies" has three faults | Off the menu until they are fixed |

## Wishes

| # | Asked | What | Where it stands |
|---|---|---|---|
| 33 | 24 Dec | Starting suits in a different colour for each player, with an option to choose the colour | Not started. To be looked at after the bugs |

## Built, still to be tested

Nothing at the moment.

## Tested, not played yet

| # | Reported | What | Package |
|---|---|---|---|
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
| 18 | 23 Dec | Walls and ceilings missing or white while another player is in a cut scene or in first person. Still to be tried: only one player in first person, seen from the other views | 24 Dec, 01:33 |
| 17 | 23 Dec | Aim is off in first person | 24 Dec, 01:33 |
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

Causes and test runs of each: `NOTES.md`. What to do next: `HANDOVER.md`, section 5.
