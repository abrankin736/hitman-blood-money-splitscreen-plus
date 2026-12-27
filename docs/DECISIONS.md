# Decisions and ideas

What was decided, by whom and why, in the order it came up; a later entry counts over an earlier one. Ideas that are still open are at the end.

## Chosen while the owner was away, 24 December

Started at 02:20. Each one took the option that looked best at the time and can still be changed. "Undo" says how.

| # | About | Question | Chosen | Why | Undo |
|---|---|---|---|---|---|
| 1 | Suit colours | The game's own sliders hold eight words only; how to offer 24 colours? | A small panel with all colours as squares, opened from the row of that player | Everything is seen at once, one press to choose | Eight colours on a slider |
| 2 | Everyone is down | How long until "Mission failed" when all players are down at once? | The game's own ten seconds, not the mod's twenty | It is the original's rule, and nobody is left to help anyone up | One line in `dying.h` |
| 3 | Revived players | A player who is helped up loses the count of head shots he has taken (the game kills at a certain number) | Keep it that way | Otherwise he falls again at the first shot | One line in `dying.h` |
| 4 | Weapons at the end | The game takes home the weapons player 1 carries. What about the others? | Everybody alive at the end brings his weapons home; a dead player's stay behind | Same rule as the original, for each player | `home=0` |
| 5 | Syringes | Two of each kind for the team, or for each player? | For each player | "Four different 47s", each with what one 47 has | `syringes=0` |
| 6 | Own suit and own guns | The rating takes points off if a suit or a custom weapon is left behind on Professional. Who is judged? | Still only player 1, as before | A rule for the whole team changes the rating a lot; better decided together | - |
| 7 | Mardi Gras crowd | The game has room for the crowd of two views | Four times the room (about 4000 people drawn, all views together) | Players 3 and 4 saw empty streets | `flowstore=0` |
| 8 | Black ties | The untouched game also turns a tie black in the shade, with one player | Corrected for everybody, so it differs from the original here | You reported it as a fault, and no rule of the game depends on it | `tielight=0` |
| 9 | Bodies found | Whose rank suffers when a body is found? | Whoever hurt that person last | The team rating stays exactly as the game counts it; this is only for each player's own rank | - |
| 10 | Explosions | Whose kill is it when a gas can or a bomb goes off? | The owner of the bomb; for a gas can whoever fired in the three seconds before | The game names only the can itself | - |
| 11 | Controller sticks | The dead area in the middle was worked out per direction | For both directions together, as the original does; size left at Microsoft's 24 % (the console version has 30 %) | Slanting pushes are no longer bent towards straight on | One number in `pads.h` |

## Gone through with the owner, 24 December

- 1, 2, 4, 5, 7, 9, 10, 11: shown to the owner, no change asked for. 3 (count of head shots starts again after a revive): kept.
- **6 changed:** a suit or own weapon left behind by any player counts, the rating loses its points once.
- **8 changed:** ties as in the original, so they turn black in the shade again (`tielight=1` brings the correction back). Changed again that afternoon, see below.
- **New:** one colour per player. The colour chosen for the suit is also the colour of his name and of everything written about him. The separate setting "Colour of player" is gone.
- **New:** "Mission failed" names the players who died instead of "Agent 47".
- To be built from the ideas of that night: "Restart" shows who and why, look settings per player, each player's share of the rating. (Done.)
- Next: find everything that still works for player 1 only although it should work for everybody.

Chosen while building, still open to change:

| # | About | Chosen | Why |
|---|---|---|---|
| 12 | Own weapons left behind | All weapons are counted together: one that is handed to a partner who brings it home is not lost | Only what is really missing at the end should cost points |
| 13 | The cost in money | One price for each missing weapon, one for the suit | The game's own rule; only the points were decided to count once |
| 14 | A dead player's weapons | Count as left behind | They do stay behind (decision 4) |
| 15 | Share of the lost rating | The team's loss is divided in proportion to what each player would have lost alone | The figures then add up to the team's |
| 16 | Name colour of a player in the original black suit | One of the four colours from before (blue, green, yellow, orange), one that nobody has chosen | Black letters cannot be read; dark suit colours are shown lighter for the same reason |

## Gameplay ideas for 2 to 4 players (asked for by the owner, 24 December)

Built since then: G3, G9, G10, G11 (as random starting places), G13, G15. The missions themselves and the rules for one player stay as they are.

| | Idea | What it solves | Effort |
|---|---|---|---|
| G1 | Short team messages: "Aidan is being searched", "Target killed by ...", "... has the keycard" | With a quarter of the screen each, nobody sees what the others are going through | small |
| G2 | Countdown 3-2-1 for everybody, called from the point button | Two kills or a distraction at the same moment | small |
| G3 | A limited number of revives per mission, fewer on higher difficulties | With endless revives a team can shoot its way through | small |
| G4 | A disguise can be used by more than one player: the outfit stays with the body | One guard gives one uniform, so one player walks in and three wait outside | medium |
| G5 | Dragging a partner who is down into cover before reviving | Reviving under fire usually costs a second player | medium |
| G6 | Guards sharper with more players (sight and reaction from the game's own difficulty table, one step per two players) | Four players have four times the guns against the same guards | medium |
| G7 | Players start at different places of the mission | Four men in suits in one spot; everybody begins with the same way in | large |
| G8 | Bonus money for teamwork: targets killed by different players, nobody went down, nobody seen | A reason to share the work instead of one player doing it all | small |

**Answers of the owner, 24 December:** G4 no (there are plenty of outfits in the map). G1 as an option, low priority (more a thing for online play). G3 yes as an option, with the number to choose. G2 maybe, contracts only. G5, G6, G7, G8 no (a player who is down can already move).

Second round, with the answers of the owner (24 December):

| | Idea | Answer |
|---|---|---|
| G9 | Contracts: a target for each player at the same time | as an option |
| G10 | Contracts: whoever stops the marked player gets a point | yes |
| G11 | Contracts: head start in points | instead: maybe an option for random starting places |
| G12 | House rules for normal missions | no |
| G13 | Empty quarter with three players: live map | yes ("could be good") |
| G14 | Views of players who are out disappear | no, stays as it is |
| G15 | Two players: top and bottom as a choice | yes ("could be good") |

## People and suspicion, and what is dated since 2006 (asked for by the owner, 24 December; read in the guide, not yet checked in the PC program)

| | Idea | Where it comes from | Effort |
|---|---|---|---|
| A1 | Calls for backup for each player: today one 5 s wait and one "attack style" for all fights together | guide `ZFightController::BalanceCombatStrength`, m_fLastRequestAssistanceTime, m_eCurrentAttackStyle | small |
| A2 | Guards weigh the whole group: they want 5 times the strength of their target, and count only that one player, also when his partners stand beside him (option) | same, GetTotalStrength(rTarget) | medium |
| A3 | Why am I suspicious: "Trespassing", "Weapon seen", "Running", "Disguise" at the suspicion bar | reason [0x12] in the person's script values | small |
| A4 | Same clothes, same suspicion: whoever wears what the wanted player wears is looked at twice, not attacked (option) | a report carries the clothes (`perception.dress`) | medium |
| M1 | Use what you look at, not the nearest thing in front of you (option), with a mark on it | guide mod `interaction`, as in Reprisal | medium |
| M2 | Aiming with a controller: over the shoulder, lock-on (option) | guide mod `reprisal_aim` | large |
| M3 | More than 15 blood marks at a time | guide mod `reprisal_graphics`, blood_splat_limit | small |
| M4 | Faster sneaking, longer reach for picking up (option) | guide mod `reprisal_weapons`, handling | small |
| M5 | Sharper floors and walls at a distance through DXVK | setting of DXVK; to check whether the game does it already | small |

Found while building (24 December): M3: the PC version keeps 32 splashes and 32 pools, not 15 (that was the PlayStation version). M5: the game can do it itself (`MaxAnisotropy`), but it is switched off and in no menu.

Built since then: A1, A2, M3, M5.

**Answers of the owner, 24 December:** A1 fix, A2 fix, M3 as an option, M5 check. Also to look at: blood textures (the owner noticed a fault), and culling and camera faults (#17, #18). A3, A4, M1, M2, M4: no.

## Chosen while building the second round (24 December), for the owner to look over

- Sharp distant surfaces: **on** from the start (no loss of speed measured). More blood marks: off.
- Live map with three players: **on** from the start; "Empty view" turns it off.
- Two players: side by side stays the usual one, top and bottom is a choice.
- Contracts: the point for stopping the marked player is only given when a player did it, not when a guard did.
- Limited revives: how many are left is not kept in saves.
- Reviving: holding the Use button works as well as tapping it.

## Answers of the owner, 24 December, afternoon

- Decisions 12 to 16 and everything under "Chosen while building the second round": all kept.
- Low frame rate in the M02 fight: this PC is slow, it was fine on the other one. Nothing to do.
- New directions (contracts alone, codes, loadout per player, own contracts, public release): not now. **First big testing and crash hunting, and everything in our code that does not match the source and causes faults.**
- Ties: the very colour of the suit (26 December: "Just have the tie the same colour for the suit"), with the original black suit the colour of the name; no setting, in the shade as well (the original's turns black there). One player alone in the black suit keeps the red tie as the original has it.
- Crash after a restart: regarded as fixed as far as can be observed. The remaining test runs for it are left out for now.
- More than four players (5 to 8): only a question so far. The game has four player slots of its own; a trial with a fifth would come first, once four are solid.
- Confirmed by the owner (24 December, report 62): clothes that lie ready in a mission can be taken once by each player, in all missions. Clothes from a body stay with one player, as decided before.

## Chosen during the night of 25 December, for the owner to look over

- Cut scene or talk: it ends when its player goes down (not only when he is dead), so that he can be revived.
- Subtitles are shown only to the player whose scene it is. Scenes for everybody (the ways out) show them to everybody.
- Till Death Do Us Part: "perform the ceremony" is offered while anybody is dressed as the priest, but only he can do it.
- A House of Cards: "check in" and the waitress are offered while any player is dressed for it.
- A House of Cards, floor keycards: **decided 25 December: one card works for the whole team** (lift buttons, card readers at the rooms, locked doors, the checkpoint guard). It stays with its owner; a card carried by a player who is out still counts. **In every mission since 25 December, later that day** (owner; `cards=1`: only here, `cards=0`: only the carrier).

## Third audit, 25 December

- Keycards count for the whole team in every mission. Real keys, passes and invitations stay with the one who carries them ("keycard" was the wish).
- The rescue button also works in contracts: **stays on** (owner, 25 December).
- Left as it is: Curtains Down, player 1's cloakroom ticket disappears when somebody else hands his in (one collection either way).

## General improvements, 25 December (owner: "do all five and delete the old test runs")

- An extra of ours that fails stays off until the next level, not for the whole evening; after three faults until the game is started again. Only what the mod draws or adds by itself is caught, never the game or what the mod does for it.
- The version stands on our own option pages only, small, bottom right.
- "older logs" keeps ten. The remover deletes them, but leaves "crash reports" and the player statistics and says so.
- No package without a passed `tools/key.sh` of exactly that build, made from a commit.
- All test runs up to 25 December were deleted (owner: "clean all the tests"), 44 GB. The run names in the notes stay as a record of what was tried; their logs and pictures are gone. The log of the owner's own session of 23 December is in `local`.

## Rule of the owner, 27 December

"Make sure anything that asks for a singular 47 can affect/work for any number selected one." So wherever the game, a mission script or our own code asks for "the" 47, the player it is really about must be the one who is meant, whichever number he has and however many play. It counts for steps 2 and 3 of the plan of 27 December and for everything built later.

## Chosen during the night of 27 December, for the owner to look over

The owner went to bed during step 2 of the plan and asked for the recommended choice each time.

| # | About | Question | Chosen | Why | Undo |
|---|---|---|---|---|---|
| 1 | Orders between people | Which orders without a name are passed on with the player they are about? | Only those that are plainly about "Hitman": the Oval Office, metal detector and x-ray machine (M12), the dancer who calls the guard (M06), the dog handler (M05) | Any other order would turn guards around who are busy with somebody else | `passon=0` |
| 2 | Metal detector (Amendment XXV) | Two armed players go through it one after the other: what does the guard do? | He finishes with the first, then takes the next, up to a minute later. A fight comes first | In the original there is one 47 and one search at a time; before this nobody was searched at all | `scan=0`, `gatemarks=0` |
| 3 | Bomb in the west wing (Amendment XXV) | Whom does it throw to the floor? | The player who is nearest to it | The original throws "Hitman", who is always the one beside it | `any47=0` |
| 4 | People talking about a dead 47 | They fall silent when "Hitman" is dead | Only when all players are | The mission goes on for the others | `any47=0` |
| 5 | Save after every mission | What happens after it? | Straight on to the next mission. The old question only comes when saving fails | That is what one chooses nearly always; the main menu is still in the pause menu | option off |
| 6 | Save after every mission | How many older profiles are kept? | Three | Nobody can say "no" any more | - |
| 7 | Mission timer, random loadout, cheats | On or off at first? | Off | They change what one sees or how it plays | options |
| 8 | Cheats | Does a mission with cheats count? | It is completed and pays its money, but not for the player statistics, and it does not replace an earlier result | Otherwise the records mean nothing | - |
| 9 | Cheats: all weapons | A weapon found while the cheat is on | Not kept either, it cannot be told apart from ours | The profile stays honest | cheat off before the mission |
| 10 | Random loadout | What is drawn? | Main weapon of the same kind for all (a machine pistol each, or one time in three the sniper rifle in its case), a pistol, a close-range weapon if the mission has a model of one. No long guns carried openly | Fair in contracts; with a rifle in hand guards shoot at the start | - |
| 11 | Random loadout | Training mission and Requiem | Nothing is drawn there | The original gives no loadout there either | - |
| 12 | Bug fix "Bars keep their music" | On or off at first? | On | The bars plainly have music of their own that never came | option |
| 13 | Colours | Somebody picks a theme or one colour after changing single parts | The single parts are cleared | One sees at once what one picked. The other way round, a single part changes only itself | - |
| 14 | Colours: disguises | Original, tinted or full at first? | Original | A guard's uniform should be recognised at a glance | option |
| 15 | Colours: team theme Turtles | All four are green. How to tell them apart? | Trousers and names in the colour of the mask | There is no mask to colour | - |
| 16 | "The dead stay silent" | Build it although the fault never showed? | No | Two runs with shot people had no moan after death | - |
| 17 | Our own menus: the option pages | What do B and Esc do? | The same as "Cancel": what was changed on that page is put back | As on the game's own pages | - |
| 18 | Our own menus: help | The original has no help lines. Add them although the look should be the same? | Yes, one small line outside the page | Many of our options need a word of explanation; the page itself stays as in the original | `HelpOf` in `src/help.h` |
| 19 | Sharp letters | Only on the new pages? | For everything the mod writes itself: names, rank, contracts, inventory | They are the same letters, only sharper | `sharpletters=0` |
| 20 | Tidying up | Take out the switches back to the old behaviour? | Those for faults long settled, yes; not the ones named in this file, nor the ones that help to find a crash on another PC | Nobody used them, and they made the code harder to read | commit "Switches for faults long settled taken out" |

## Ideas, not built

"Not now" and "maybe" are the owner's words. What the owner turned down is in the tables above.

| Idea | What the players get | Owner | Effort |
|---|---|---|---|
| Contracts alone | the contracts mode for one player, against the clock | wanted, not now | medium |
| Contract codes | the same targets and methods for everyone who types the same word, to compare scores | not now | medium |
| Loadouts kept per player | everybody's last choice of weapons is offered again in the next mission | not now | medium |
| Contracts made by playing | end of `CONTRACTS.md` | not now | large |
| Teams, contracts together, "Hunted" (one player is the target) | more ways to play contracts | later | medium |
| Short team messages | "Target killed by ...", "... is being searched" | option, low priority | small |
| Countdown 3-2-1 | two kills or a distraction at the same moment | maybe, contracts only | small |
| Joining and leaving during a mission | compiled, never run; kept outside the repo, see `../HANDOVER.md`, section 3 | benched | - |
| Own suit colour in every mission | also where 47 starts in other clothes (M00, M12, M13) | not asked yet | medium |
| Preparing the picture once for all views | the biggest gain in speed left | not asked yet | large |
| Preparing models while loading | fewer hitches when something is seen for the first time | not asked yet | medium |
| Timing as at 30 or 60 pictures a second, whatever the screen does (NOTES.md, 26 December, evening) | the same difficulty on every PC | yes; built as an option, tested 27 December | medium |
| Bribes only with enough money; the better result stays on record | two faults of the original less | yes; built as two options, tested 27 December | small |
| Controller, look speed and inventory without pausing for one player too | the enhancements count alone as well | not answered, so not built | medium |
| Field of view as an option | more to see, above all in half a screen | yes; built, tested 27 December | medium |
| More bodies that fall loosely (the PC version has 12 at a time; 4 was the console) | big fights look right | yes; built as an option, tested 27 December | medium |
| Names over the heads stacked like on the map | no names on top of each other | yes; built as an option, tested 27 December | small |
| Five to eight players | the game has four player slots; a trial with a fifth would come first | only a question | large |
