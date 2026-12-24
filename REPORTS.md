# Reports from playing

Every problem or wish that came up while playing, newest at the top of each list. One line each, with where it stands.

- **Open**: known, not fixed yet.
- **Built**: written, not tested yet.
- **Tested**: fixed, and shown with the test players. Nobody has played it yet.
- **Confirmed**: tried by real players and fine.

"Package" says which zip has it. The last one sent is **23 December, 22:22**; "next" is the one after it.

## Open

| # | Reported | What | Where it stands |
|---|---|---|---|
| 32 | 24 Dec | Controllers of other players vibrate too, when it should be only one player's | Not looked at yet |
| 30 | 24 Dec | The rank in the corner should look better | Not started. Only its look, the rules behind it stay |
| 29 | 24 Dec | Map: the floor could not be changed once | Not looked at yet |
| 28 | 24 Dec | Map: somebody else moved it | Likely cause found: with the map of player 1 the game also reads the sticks itself, from whichever controller it finds first |
| 27 | 24 Dec | Map: only one player can have it open at a time | Known limit: the game has one map. To be looked at whether each player can have his own |
| 23 | 23 Dec | Crashes, almost always after a restart or at the end of a level, mostly after deaths and with many people shooting (also: Flatline when completed) | **First in line.** Not reproduced for certain yet. A full cleanup at every restart and a crash report file are built |
| 12 | 23 Dec | "Mission fails: if everyone dies" has three faults | Off the menu until they are fixed |

## Wishes

| # | Asked | What | Where it stands |
|---|---|---|---|
| 33 | 24 Dec | Starting suits in a different colour for each player, with an option to choose the colour | Not started. To be looked at after the bugs |

## Built, still to be tested

| # | Reported | What | Package |
|---|---|---|---|
| 26 | 23 Dec | Turning 3D previews in the weapon screens are in the wrong place with the larger menus. Until then: "Interface size" on "Original" | next |
| 25 | 23 Dec | Results page after a level is crowded: now a table with one column per player | next |
| 24 | 23 Dec | Choosing controllers at the start of a level instead of pressing Start | next |

## Tested, not played yet

| # | Reported | What | Package |
|---|---|---|---|
| 31 | 24 Dec | The display of the other players disappears during a cut scene: they now play on with their own display | next |
| 22 | 23 Dec | Two players shove the same person: afterwards they could not use anything | next |
| 21 | 23 Dec | Players invisible in sniper scopes | next |
| 20 | 23 Dec | Players 2-4 could not use the propane tank (Flatline) | next |
| 19 | 23 Dec | Other players were not searched properly | next |
| 18 | 23 Dec | Walls and ceilings missing or white while another player is in a cut scene or in first person. Still to be tried: only one player in first person, seen from the other views | next |
| 17 | 23 Dec | Aim is off in first person | next |
| 16 | 23 Dec | Not everybody could start a cut scene | next |
| 15 | 23 Dec | Cut scene played for everybody (Curtains Down): now only for the one who starts it | next |
| 14 | 23 Dec | Red picture of a dying player on the other views; can also be switched off | next |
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
