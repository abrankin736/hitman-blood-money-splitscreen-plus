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
| G1 | Short team messages: "Player 2 is being searched", "Target killed by ...", "... has the keycard" | With a quarter of the screen each, nobody sees what the others are going through | small |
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

### Answers of the owner, 27 December, morning

- 5, after saving: **the list of missions, without the hideout** ("auto save and skip hideout"). After the training mission this leaves out the film the original plays before A Vintage Year; Requiem stays as it was because of the credits.
- 8, cheats: **missions with cheats count for the player statistics as well.** They still do not replace an earlier result.
- 10, random loadout: kept, with an option of its own for guns that are carried openly ("All weapons in random loadout", off: shotguns, rifles, sniper rifles, every pistol, large melee weapons).
- Random starting places: not in restricted areas ("Public areas"), with a step for restricted areas in clothes that are allowed there ("In disguise") and one for everywhere ("Anywhere").
- The mission ending that went wrong: Curtains Down, A Vintage Year and A Dance with the Devil, three players; the owner suspects the live map.
- Subtitles are switched on in the game's options on the other PC.
- The run with the 5 % was A New Life on Professional.
- Wish: the zombies of Death on the Mississippi in any mission: a cheat, off at first. Everything they do is the original's; with several players each goes for the nearest one.
- Our option pages: "they look good". All menus of the game may get ours, results, briefing and loadout included (to be planned).
- Special rounds in contracts: every so many rounds or at random; all nine ideas.
- Say why a rank has changed: yes, as an option (on at first).
- Not commented on yet: the rest of the list above.

## Chosen while the owner was asleep, 28 December (second night)

| # | About | Question | Chosen | Why | Undo |
|---|---|---|---|---|---|
| 1 | The gate of Death of a Showman | After the scene everybody was fetched behind the gate, also those who were far inside already | Only whoever still stands outside comes along | Nobody is pulled back, nobody is locked out | One line in `near.h` |
| 2 | People who wait for "Hitman" | When may somebody else take over? | When the one they deal with is more than 4 m away, another player is less than half as far, and the first was neither near nor talking for 30 seconds | The assassins in A Dance with the Devil lead one player away and must not switch to a bystander | `waitnear=0` |
| 3 | Sound during a scene | Player 1 heard only the scene of somebody else | He keeps his own surroundings, the scene is heard as well | The others always heard theirs | `sceneear=0` |
| 4 | Birds and thunder | They heeded player 1 only | Whoever is nearest; thunder while anybody is outside | Same rule for every 47 | `things47=0` |
| 5 | Skeleton key | It opened locked doors only | Card readers and the lifts in A House of Cards too; guards who wanted to see a card still did | "Every lock" is what its description says | Changed, see below |

The owner's answers (28 December):

- Number 2: stays as chosen, with the 30 seconds.
- Number 5: the key passes card checks by people as well: the checkpoint guards in A House of Cards and the waiters who want a VIP pass in Death on the Mississippi. Built and tested.
- Numbers 1, 3 and 4: stay as chosen. The ones of the night of 27 December not commented on before were gone over too: all stay.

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

## To do: the game's own menus (owner, 27 December)

In this order, after this morning's changes are tested and published. Everything keeps the original's style; a page of ours that fails gives way to the game's own.

1. **Sample:** the wide briefing background, redrawn with PhotoCraft, next to the original. The owner looks at it before anything else is redrawn.
2. **Letters:** the game's letters sharp in all of its menus, not only on our pages (idea, to be tried).
(Built on 27 December: the pages use the width of the screen, wish of the owner "make the small center briefing part take more of the screen. And the loadout section"; the weapon pages are enlarged, their new layout is number 5.)
3. **Briefing over the whole screen:** objectives on the left, large picture in the middle, information and details on the right, Diana's text, money and "Select weapons" below; the hints during a mission. Text columns not too wide on 21:9.
4. **Results:** full width, one column for each player.
(Sample for 1. drawn on 27 December, approved by the owner ("looks good", map made fainter) and built as the option "Full screen briefing", on at first (`src/brief.h`): `art/logo.py` draws letters, stars and emblem with PhotoCraft, `art/page.py` the page for any width; map outline from Natural Earth, public domain, `ne_50m_land.geojson`. In the game since `package-2026-12-27-1400`. Drawn again the same day, nearer to the original ("maybe give the other briefing screen another look to see if it matches more closely too"): without the world map, with the original's own pieces of coast.)
(27 December, the owner: "Will need to do those icons and such too": the small pictures of the pages for weapons are drawn new too, `art/signs.py`: upgrade signs, weapons, eye, arrows, buttons, the name Kruger & Schmidt in its four metals. "For the upgrade icons more round less square": the signs and what is on them get round corners. "wondering if we can add an icon for our own added upgrades": one for each planned upgrade; the wacky ones on purple instead of yellow, my choice. "Could we redraw the font too?": yes, capitals and digits of the narrow heavy letters are drawn as shapes into the box each letter has in the original, `art/letters.py`, so no text moves; the sample is far better than the automatic sharpening, which stays for everything not drawn yet. Later the same day: "we don't want to base our redraw off a Sharpened texture because that changes the initial look": the automatic sharpening is gone everywhere, each letter is fitted to the original instead, small letters and accents too; what is not drawn looks as in the game.)
(27 December, the owner: "maybe improve the logo with the griffin": drawn again with feathers, eye, beak, claws and tail tuft, same outline and place; the frame shines as the original's.)
(27 December, the owner: "can we add some upgrades to items/misc too?" Possible: the game has 11 of them, kept as single marks with room for more: painkillers, zoom binoculars, two better lock picks, three vests, better bomb remote, adrenaline, extra bomb, padded suitcase. A list of ours is proposed. Owner: no upgrade for the binoculars ("sort of useless"); wanted are better lock picks, vests ("flac jacket") and health items, more wacky ones, and a weapon upgrade "so that it doesn't come up in searches or metal detectors".
   - Room: item upgrades are marks 0 to 10 of 64 in `lUpgradeMask`, so 53 are free; the page's list is fixed at 11 (`ZItemUpgrades`), so more need our own page.
   - The game's numbers (guide): lock picks 25 and 50 % less time (`doors.cpp`); vest 15 % less damage, flak vest 35 %, both only in the suit, the flexible one also in a disguise; painkillers give back half, adrenaline a quarter and stops dying (`zhitman3.cpp`); one of each.
   - Searches: `ZFriskBox` (gates, also the metal detectors) already keeps a list of weapons it does not mind (`m_rIgnoredWeapons`, `IsIgnoredWeapon`), a good place for the hidden weapon. Proposed in two steps: parts without metal (detectors only), hidden holster (searches by hand too), for small weapons and folded ones. A drawn weapon is seen as always. The x-ray machine in Amendment XXV has not been looked at yet.)
   - **Decided (27 December, afternoon):** only the hidden holster, no "parts without metal" (it has to cover detectors and searches by hand). No upgrade has a downside (the plate vest does not slow anybody). All upgrades are allowed everywhere, contracts included, the tranquilliser rounds too; only the wacky ones get options. Wanted as well: proximity and timed mines as new items, and weapon upgrades in steps like those of the items.
   - **Trip wire bomb, cut content:** finished in the PC program but switched off (`g_iEnableTripWireBomb`, PC 0x9AF898, read in 0x5F28D0 `StartActionPlaceTripwireBomb`; guide: `triggerline.cpp`). On an upright wall it stretches a line to the other side, up to 5 m; armed after 3 s; goes off when a person or any 47 crosses it. For all bombs at once, so per item it has to be set just for that call. Nothing seems to draw the line. Not tried yet.
   - Timed mine: `ZHM3ItemBomb` has a timer (`m_ttTimeToExplode`, +0x1E0, started by `HM3ExplodeBomb`). Proximity mine: a check of our own for people near it, then `HM3ExplodeBombNoDelay`. Both can use the model of the bomb; other shapes need models.
   - Weapon steps: the game's upgrades already change damage, range, impact, recoil, precision, magazine and rate of fire (`ZHM3WeaponUpgradeProperty`), so steps are numbers only. Proposed: three steps each, kept in a file of our own beside the profile, because only 17 marks per weapon are free and the plain game would not know them.
   - **More wacky ones (owner: "More wacky options too"), proposed, none tried or read up yet:** weapons: party rounds, sleepy rounds, magnet rounds, ricochet rounds, big push, lucky magazine, vampire rounds, shared pain; items: party mine, black hole mine, freeze mine, chain mines, coin rain, giant coin, truth syringe, ghost suit, moon boots; whole game (Cheats page): big heads, tiny 47s, low gravity, everybody armed, slow motion on a head shot, random weapon after every kill. Each its own box, "All" and "Surprise me" (a few at random per mission) on top. Owner: "all sounds good". First five to try: big push, lucky magazine, black hole mine, coin rain, big heads.
   - **Wacky ones, written on 27 December, my choices** (owner: "Can we continue writing them as we wait?"): four pages (rounds, guns, mines, coins and body). Zombie, swap, sleepy, magnet and party rounds do no harm themselves, otherwise most people would be dead before the trick. Party rounds and the party mine throw people up in the air with coins. The freeze and party mines do not explode and can be picked up again. The rubber vest lets a fifth of the harm through and pushes the shooter away. The second life gives full health back once per mission. Explosions are the game's own mine, so they only work where the mission has one loaded. All of them work with every gun (owner: "have these all work on every gun"), the hair trigger too. Not proven in the game yet.
   - **Rampage rounds** (27 December, the owner: "a dart or ammo type that makes the shot NPC start rampaging shooting everyone could be fun"). My choices: the round itself does no harm; he uses his own gun or gets one like the player's; at whoever is nearest and in sight, the players too. He goes on until he is killed, by a player or by somebody else (the owner: "Just make them continue until they're killed", "By another NPC or the player"), so up to four armed guards who see him shoot back. With nobody in sight for 10 seconds he passes out (the owner: "have them pass out if they can't find anything to shoot at"), and trick rounds do harm to somebody who is on a rampage. Whom he kills counts for no player. **Everybody armed** uses the same: civilians who see a player do something bad shoot at him for 12 seconds. Neither has been run in the game yet.
   - **Signs are shared** (owner's idea, so there are not too many): one per kind, yellow for ordinary upgrades, purple for wacky ones, steps shown by the small squares the game already draws under a sign (up to five). Drawn by `art/signs.py ... shared`: vest, mine, coin, syringe, shoe; wacky only: ghost, dice (by chance), music note (party), magnet (pulls), bounce. Also used: snake = health, key = locks, dart = sleep, bolt = speed, eye = hidden, duck = decoys and the duck bomb, endless = bottomless pockets, the game's exclamation mark for the rest. Whole-game options are plain boxes on the Cheats page without a sign. The eight weapon upgrades in steps have a sign each (owner's wish; `art/signs.py ... stepped` draws the five new ones: stronger rounds, long barrel, bigger magazine, faster trigger, quick hands). They go into the mod with the new weapon page.
(The owner about the backgrounds of the pages for weapons: "Also need to redraw the graphics for the load section too", "Yeah they look good, maybe see if you can match them a bit closer".)
5. **Loadout and upgrades:** large weapon pictures, four players side by side. Decided by the owner (27 December): each player picking their **own weapons** is an option; the briefing and loadout screens are laid out for split screen. **Money, upgrades and the bribes against notoriety stay shared**, as they are now: one account (the one in the game's profile), an upgrade bought once can be used by everybody. **Which of the bought upgrades are fitted is each player's own choice** (owner), part of the same option as the own weapons. The game keeps one set of fitted upgrades per weapon (`sSuitcaseItem.lUpgradeMask`) and one record per weapon, so this needs the own copy of the weapon record per player that is planned for our own upgrades; build that first. The choices of players 2-4 have to be remembered by the mod, not in the game's profile.
6. **In the mission:** inventory, pick-up and action lists, pause, fitted to each view.
7. **Main menu, difficulty, mission list.**
8. **Map of our own** (owner, 27 December; to be planned, nothing built). What is known:
   - The floor plans are models, not pictures: sharp at every size, so they stay. Soft are the signs (one picture of 256x256 for all of them, `Legend_01_BIT_H3`), the grid (`Grid_01`) and the lettering.
   - The frame is 4:3 in every view, so the sides are lost, and the live map can show mostly empty grid.
   - Proposed: frame that fills the view; signs drawn anew and of the same size on the screen at every zoom; zoom that keeps all players in the picture; which floor the others are on; lists of signs and buttons that fit half a view.
   - Small map in the corner while playing: yes, as an option, off at first. A mark one player sets and the others see on their maps: yes (owner, 27 December).

**Lettering:** the game's own letters are fine (owner, 27 December), no other font.

**Other pictures worth drawing anew**, if the sample is liked: signs of the map; weapon and hand signs of the display (128x64); health and suspicion box; frames of the loadout and upgrade pages; the "Kruger Schmidt" lettering in four metals; on-screen keyboard; plain boxes and lines of the menus. Not suited: painted and photographed pictures (47 in the main menu, curtain, Las Vegas, picture after a mission); those can only be enlarged.

**Menu pictures (27 December, late morning: how it can be done; nothing built)**
- The owner suggests redrawing the menu pictures. The Initial D mods used PhotoCraft (ArtCraft's drawing program, runs on this PC, no account or credits), driven by a script: every line, letter and colour placed by us at 8 times the size. It is not an image generator.
- The briefing is one 640x480 picture cut into tiles (`M01_premission` numbers 533 and 534). Menu pictures have no names, and the same picture has another number in every level (533 there, 1216 in `M01_main`), so they have to be recognised by what is in them.
- Replacing works in memory: the mod already swaps the pictures of the suits when the game sets them (`suits.h`). No file of the game is changed.
- Lettering: the game's own files name it, "Square 721 Bold Condensed BT" (and "Square721_Dm" for small text). It is a font for sale, so it does not go into the package (the owner is fine with that); the game's own letters are drawn sharp (`letters.h`).
- Only pictures drawn by us go into the repository, never the game's own.

## Cut content (owner, 27 December: "sounds promising to add to the list"; looked up only, nothing built)

Files: searched in the test copy's level files. Guide: Open Blood Money. Forum: hitmanforum.com, "Hitman Blood Money Unsolved Mysteries" (players' posts, partly without proof).

| What | What is there | Can it come back? |
|---|---|---|
| Requiem: the old ending | Three old objectives with texts: "Kill journalist", "Retrieve journalist tape recorder", "Escape in limo". The limo is in the level (filed as `Pc13B_SedanLuxuryCar_01_01`; owner: "There is a limo in the level"), next to the wheelchair man's car (`Pc13A_WheelchairCar_01_01`); a car key and the tape recorder are there too. The driver has a finished script (sits in the car, gets out after 30 s, then walks his path) but is not placed. Cut scene "CarKill"/"DriveAway", marked as archive: 47 takes the driver's place, the wheelchair man gets in ("Take your time, driver"), recognises him, "You talk too much", shot. Texts are there; voices were not found; the movements `CarKill_Hitman`, `CarKill_WheelChair`, `Drive_Away_*` are named in the level but not in its animation file. Getting into and out of the limo, and sitting at the wheel, are there | yes: recorder, driver, limo as way out. The scene in the car: with subtitles and the sitting movements, put together by us |
| Requiem: the oven | voices of the journalist and of the wheelchair man being put into it, texts "Turn on oven" and "Hide Body" | yes, probably: the oven is there. How it works for others than 47 is not known |
| Amendment XXV: Morris with the First Lady as hostage | 5 lines of his, 3 of hers with subtitles; no script or code of the guide names them | the voices yes, the scene would be ours |
| Speech groups no script names | Checked again with the texts. Real leads, with voices: You Better Watch Out, the assassin dressed as a sweetheart runs to the guards and says 47 is in disguise; You Better Watch Out and The Murder of Crows, talk of bodyguards and party guests; A House of Cards, the sheik's phone call and "Do not touch car"; Amendment XXV, the First Lady gets her dog back, briefcase warnings. Death of a Showman has a whole cut part (smugglers, homeless people, a dog, Diana's warnings), texts only, no voices found | leads only: the search also names lines that do play (notoriety, films such as Agent Smith in the car in M11, names put together while playing). Each has to be heard in the game first |
| You Better Watch Out: the helicopter only with its key (found 29 December) | the rule, the text, the zone and the pilot are in the mission; the key only in the hideout's file | yes, as an option; the key has to be brought into the mission (proposal: the sleeping pilot carries it) |
| The trailer "Money Talks" (found 29 December) | the film is in the game's folder, nobody starts it | yes, simple: an entry in the menu |
| The developers' free camera (found 29 December) | complete in the program, only its key is not connected; seen working | yes: a photo mode, option in Enhancements, keys and controller (proposal) |
| The developers' cheat menu (found 29 December) | complete, drawn by the game's own display, only its key is not connected; most entries work, "GiveAll" crashes | yes, under Cheats, for fun; its "Teleport" to the level's own places and "Invisible mode" are the parts we do not have yet (proposal) |
| Night vision, hiding under beds, laxative syringe | texts or numbers only | no, it would all be ours |
| Hats (angel, unicorn), DNA case, brothel pass, negotiator's suitcase, fishing pole | models in the hideout's files, in no mission file | in the hideout at once; in a mission the model has to be brought in |
| Mission 7 "Crab Island" | rules for five targets (negotiator, crab boss, pilot, messenger, gambler) and a few names; no map, no people, no script | no. The five-target idea could be a contract |
| Night vision goggles | a hint text (M00) and a mark that is only ever switched off | no model, no effect found; would be our own |
| Light meter, standoff with the albino | demo and trailer only (forum) | not in the PC files; a meter could be made by us |

Found in the guide on 27 December (read only, nothing run). Searched: functions nobody calls, script commands no script uses (100 of 710), item kinds the code never names (155 of 322). Many of the item kinds are ordinary props placed by the level files, so that list alone proves nothing.

| What | What is there | Use |
|---|---|---|
| Amendment XXV: "Remote bomb disarmed" | text and a finished command to show it (`DisplayBombHint`); no script of the guide calls it | small and complete: show it when the bomb is disarmed |
| 47 as escort | commands that write down an escort (`Sethmescort`), but nothing in the code ever looks at it | nothing behind it, would be all our own |
| Guards calling as many as are needed | finished in the code (`SendRadioMessageToNeededForce`): calls the nearest guards with a radio until together they are strong enough; used by no script | works by the look of it; would make the game harder, so off at first |
| Amendment XXV: "A tourist has been caught smuggling weapons" | text of a small picture-in-picture event; no script of the guide names it, the three others of its kind are used | lead only |
| Chloroform, dog, wheelchair | a kind of damage and two kinds of beings by name only | nothing behind them |
| Vests, binoculars, lock picks | looked unused, but are the ordinary upgrades | not cut |

Gone through by system on 27 December (owner's wish; files and guide only, nothing run):

| System | How it was searched | Found |
|---|---|---|
| Controls and movements | actions the program reads, movements in the animation files | **Leaning out**: `LeanOutLeft`/`LeanOutRight` on Z and C, each also with shooting (same keys, `clickhold`), are read all the time in the PC program, and nothing in the code of 47 uses them. The engine under it still has the moves for it (guide: `zmovement.cpp`, `m_LeanOutLeft`, `m_LeanOutLeftShoot`, step out and back); not checked whether 47 can still reach them. Movements `Hero#Lean_Out_Left`/`Right` and `/Cover/Out_Lean_*` are in the animation file. Also without a user by name: unpacking the FN2000, first person movements for a sword, three more ways of knocking out from the front, fence to ledge, ledge to window |
| People and scripts | 436 scripts against the names in the levels | riverboat captain at the wheel (script yes, movement and person no), limo driver, sleeping gangster and others that look like older versions of people who are there |
| Cut scenes | sections marked as archive in the texts | Requiem (car) and Death of a Showman, both above |
| Films | 34 files against all names | `Intro_bi.bik` and `gfxlogo.bik` are named nowhere; not watched yet |
| Pictures | by number against materials | no picture without a user; the test is weak (small numbers can match by chance) |
| Sound | 4,010 streamed sounds, 73 of music | all music is named by a level; the speech is above |
| Menus | windows in the menu files | only console and online windows (Eidos Online, Xbox) |
| Texts | words no program or level names | mostly console and online; hints and help pages, not checked whether they are shown |
| Levels | folders | no level besides the known ones; mission 7 left only names and texts |

**Decided by the owner (27 December):** all of it stays after the menus and the map, leaning out too; the rest "sounds good to reimplement", gone through bit by bit with the owner when it is due. Each an option in the Enhancements menu, off at first. Order proposed: 1. leaning out (first a small test whether 47 can do it at all), 2. "Remote bomb disarmed", 3. the sweetheart's warning in You Better Watch Out, 4. Requiem's old ending, 5. guards calling as many as are needed, 6. the hats, 7. the hostage scene in Amendment XXV. Other unused speech: each line has to be checked first.

Earliest builds people have found (list of the project HHCHunter/Hitman-BloodMoney on GitHub, not checked by us; the game came out in May 2006):

| Build | Platform | What is known |
|---|---|---|
| 12 January 2006 | Xbox, demo of a magazine | the earliest known; no differences described |
| 18 January 2006 (Hidden Palace: 20 January) | PS2, version 0.50 | four missions: training, Curtains Down, Flatline, A House of Cards; no mission 7 |
| 24 January and 2 February 2006 | PS2, two demos | players report the old light meter in the demo of 24 January |
| 9 April 2006 | Xbox 360, two discs | one with six missions, one for the press with all |

Files of the PS2 demo, betas or other versions do not go into the mod: they are game files. They could only serve to look something up, and only after asking the owner.

## Two more ideas of the owner (27 December, noon)

- **Checks without the game:** worth it for our own rules (points, draw of the special rounds, loadouts, reasons for the rank, places on the menu pages): a small program made from the same files, done in seconds. Not for what depends on the game's own state (films, scenes, guards): there it would only test our own assumptions. To do. **Built the same day** (`tools/dry.sh`, the owner found it worth it with the PC this busy); it is the first step of `tools/key.sh`.
- **Tests and the owner's PC (27 December):** test games run on an invisible desktop and never take the screen; none starts while another game of Steam is open. While one runs, Steam counts Blood Money as being played, so tests go into few blocks, best while the owner is away. No pause switch (owner: useless). The copy protection stays as it is, no Steamless.
- **Test games without a picture:** wish of the owner, 27 December, to spare the PC and the other sessions. To build after the release, for tests that only read the log (points, keycards, saving, restarting), perhaps faster than real time; first compared with ordinary runs. The full check before a release keeps its picture. **Built on 29 December** (owner: "Let's do 2."): `BLIND=1`, see the notes. Faster than real time was left out: the game goes by the real clock, and the processor would reach about 1.6 times at most.
- **Weapon upgrades of our own:** possible. The game has 47 kinds (`EUpgradeType`), the profile keeps them as 64 marks, so 17 are free. First those that only change behaviour (reload, magazine, recoil); new visible parts need models. The kind "NightVision" (22) is already there, sorted under aiming, and does nothing: cut content that could be finished. Open: how the upgrade page lists a new one, and what an old version of the mod or the plain game does with such a profile. **Agreed on 27 December (all worth looking into), after the menus, together with the new loadout and upgrades page:**
  - Numbers only, first: recoil spring, match barrel, tight choke (shotgun), hollow points (nothing against armour), heavy impact rounds.
  - New behaviour: night-vision scope (finishes kind 22), marking rounds (whoever is hit shows on everybody's map for 30 s), tranquilliser rounds (rules of the sedative syringe, one shot per magazine, dear, not in contracts), subsonic rounds.
  - Wacky ones, one box "Wacky upgrades" on the Cheats page, free, never written into the profile, perhaps a tenth special round: cannon rounds, golden gun, endless magazine, hair trigger, zombie rounds, swap rounds, quick change, explosive rounds, decoy rounds, hide anything.
  - Collected weapons (TMP and others) too, a smaller set. The profile has a mask of upgrades for every weapon (`sSuitcaseItem.lUpgradeMask`), only the shop asks for the agency's five. Guards share the record of a weapon (`ZHM3ItemTemplateWeapon`), so a player's weapon gets a copy of the record of its own (idea of the owner; `ZItem::m_rItemTemplate`, `SetItemTemplate`). To test: about 18 places compare records, saving, crate, inventory.
  - Holstering two-handed weapons: `m_eItemSize` (small or large) alone decides it, and also sends large ones to the crate. **Folding stock** (what the owner had in mind): the weapon goes under the suit like a pistol and is found in a search. No sling. For which two-handed weapons, and whether long sniper rifles are left out, is settled when it is built.
  - Open: what the plain game does with a profile that has such marks; if it is not safe, a file of our own.

## Results page (27 December, evening; menu list, item 4)

- Owner: besides rank, kills, shots, accuracy, witnesses and the shared rating "just any other stats the game collects".
- **Draft shown to the owner, not built yet:** the table over the whole width, one column per player (name in his colour, his own rank below it) and one for the team; rows in three groups (kills, shots, stealth), rating lost at the foot, time, saves, left behind and account balance at the top; noughts dimmed. On narrow screens the names of the groups are left out.
- From the game's table (`sStatStruct`) and kept per player already: kills by kind, head shots, close combat, accidents, shots, covers blown, wounded, failed searches, witnesses, bodies found, camera. To add in `stats.h`: fibre wire 0x74, sedated 0x44, bodies hidden 0x8C (dead ones, no targets), disguises (counted by the level control, `m_iNumDisguisesUsed`, written into the table at the end only), favourite weapon.
- Left out: VIPs, alarms and agency pickups (never raised), kinds that say the same twice (missed shots, clean kills), notoriety and bribes (they have pages of their own).
- **Owner on the draft:** good, but in the game it must not take the whole screen, because the page has a background. So: about two thirds of the width, as high as it has rows, and rows in which nobody has anything are left out.
- **Owner, seeing it in the game (27 December, evening):** "Mission performance" in the same style, "Upload scores" gone, the new pages also when playing alone, the same words on all of them, teeth for the skull, and the newspaper is skipped (a fault: it never showed with autosave, now it does).
- Words: the game's own where it has some ("Enemies", "Fiber", "Mission rating", "Time"), so "Guards" of the draft became "Enemies" and "Favourite" became "Preferred". The last heading is "Mission breakdown" instead of "Mission breakdown details".
- "Mission performance" shows noise and violence for each player: worked out with the game's own rating from his deeds alone. They do not add up to the team's, because the game rates more than it adds.

## Music of one's own (wish of the owner, 27 December: "more music? E.g. the other hitman games")

- Music of other games cannot be part of the mod: it is not ours to give away, and the repository is public.
- Proposed: a folder in which everybody puts tracks of their own (from games they own, or anything else), sorted by calm, tense and fight, played by the mod in place of the mission's music. An option, off at first. **Owner: wants a personal music pack for their own PC.** So the mod gets only the player and the empty folder; the pack itself stays on the owner's PC, outside the repository and the package. How it can be done (read on 27 December, nothing built): the game has 62 named pieces (guide: `EType`, musiccontroller.h) in four lists, place, alarm, event and idle, and `hMusic` already sees which piece of which list plays and how loud (+0x198, +0x1ABC, +0x200). So the mod can keep the game's piece silent and play a file of the player's own in its place, with the game's own fades. Proposed folders beside the game: `music/calm`, `music/alarm`, `music/event`, `music/menu`; a file with the name of a piece (`HarpLoop.mp3`) replaces only that one. Windows itself can play mp3, m4a, wma and wav, so no other library is needed. Open: pieces that come out of a radio or a stage in the level stay the game's.

## Music of one's own: shuffle (27 December 2026)
Asked for: own music played along with the game's, on shuffle: sometimes the game's alarm music, sometimes the own; or only the
game's, or only the own. Look at how the game does it before building.
- Option "Music": Game only (at first) / Mixed / Mine only. Same for the alarm, the menu and the events, for each folder that has files.
- The game's piece always runs on, silent while an own one plays, because missions wait for its end (NOTES, "How the game chooses its music").
- Music that comes from an object in the level, and the opera in Curtains Down, stay the game's.
- Soundtracks as trial tracks (searched and measured, 27 December): the album of Codename 47 joins the game's own 27 short pieces into
  suites, calm and fight music in one file. So a text file beside the tracks should be able to name parts of a file by time and folder.
- The loudness of the owner's tracks lies up to 8 dB apart: balance it automatically, besides the slider.
- No page found says for each track in which mission it plays; only Harbor Themes is stated (Rotterdam missions).
- Built like this: page "Music" under Enhancements, folders `calm`, `alarm`, `event`, `menu`. Chosen without asking: Mixed is an even chance,
  never more than two of a kind in a row; calm goes on where an alarm interrupted it; the quiet stretches of the original stay in Mixed.

## Own loadout for each player (27 December 2026)
- Option "Own loadout for each player" (Team rules, off at first). Player 1's choice is the one in the game's profile; those of players 2 to 4
  are in `loadout.txt` beside the mod, one line per profile and player. Money, weapons and upgrades bought are shared.
- A weapon keeps its owner's upgrades when somebody else picks it up. Groundwork: `src/arms.h`, `src/packs.h`; runs arm1, arm2.
- The original's limits stay: one pistol, one submachine gun, one large weapon each.
- Page: draft approved by the owner ("the draft looks fine to me"), built in `src/loadout.h`. Four columns, a field each for the pistol, the
  submachine gun, the large weapon and the equipment; upgrades open in the player's own column with the original's descriptions under them
  (asked for by the owner after the first pictures).
- Chosen without asking: the first time everybody has the Silverballer; bought equipment comes along unless somebody leaves it at home (in
  the original it is always worn); buying asks for the button twice; Start is "ready", player 1 holds it for 1.5 s to begin at once.
- Own music plays in the briefing and on this page too (owner: "work in the loadout screen too"), and on the results (owner: "the results
  screen also plays music"). The original has an ambient track in the first two and its main theme on the results: "Mixed" chooses between
  those and the own tracks. The voice of the mission always stays; own tracks are an eighth as loud while it speaks, the original's own
  figure for menus that speak.

## Videos left out entirely (27 December 2026)
- Owner: "all it seems to do is skip them when it starts any way to skip them entirely?" With "Skip cutscenes" on, a video is not opened at
  all (`src/movie.h`, `hMovieOpen`): the game goes the way it goes for a missing file, which counts as over, and what follows a video comes
  as always. Scenes the game plays itself in a mission still have to begin before they can be ended, because missions wait for them.

## Vests under disguises (27 December 2026)
- Owner: "for the upgraded armour jackets make it so they aren't lost on disguise change". Option "Vests work under disguises", on at first
  because it was asked for as a change, not as a choice. Off: as in the original. With it on, the flexible flak vest is no better than the
  flak vest (both 35 %); it keeps its price until the new vests come.

## Music folders at the installation (27 December 2026)
- Owner: "Make the folders on install." The installer makes `music` with `calm`, `alarm`, `event` and `menu`; what is there stays. The remover
  takes them away only when no file of the player is in them. The mod still makes them itself when they are missing.

## New weapon upgrades in steps (27 December 2026)
- Eight kinds with three steps each, as agreed (`src/plus.h`); below the original's upgrades on the loadout page.
- Chosen without asking: heavy rounds give 25/50/100 % more impact; step 1 costs and becomes available like the original's upgrades of
  level 2, step 2 like level 3, step 3 like level 4; the button fits what is bought, then buys the next step (press twice), then takes it
  off; left and right change the step fitted.
- What is bought is in `upgrades.txt`, one line per profile, written when the game writes the profile, so money and purchase stay together.
  "Remove split screen" leaves the file, because it was paid for.
- "Own loadout for each player" now also works alone (one column): otherwise somebody playing alone could not get at the new upgrades.

## New equipment (27 December 2026)
- Thirteen pieces, as agreed. Shared purchase, each player can leave a piece at home.
- Chosen without asking: prices and when they appear (like the original's equipment of the same level); the quiet lock pick hides the
  first 3 seconds; the padded vest takes 75 % off explosions and falls; long adrenaline protects for 8 seconds; the wire reaches 60 cm
  further, only from behind; walking makes no sound at all; the coin is heard from 12 m instead of 6; the hidden holster is one piece of
  equipment for all pistols and submachine guns instead of an upgrade of each weapon, and only for weapons that are put away.

## New mines (27 December 2026)

- One mine, several kinds: whoever has bought a kind can choose it with the reload button, instead of a new weapon for each.
- Chosen without asking: 10, 30 and 60 seconds; the proximity mine reacts to people within 1.5 m, not to players, and wakes up after
  3 seconds like the original's wire. The trip wire is the original's unused one and does not tell players from others.
- A trip wire needs an upright surface, as in the original's own code. Dropped, the mine stays a remote one.
- Saved with the mission: a timed mine goes on where it was.
- Strong painkillers, second pack and long adrenaline need the original's painkillers or adrenaline; buying one buys both.

## Skipping Agent Smith (27 December 2026)
- Owner: "it takes forever. Maybe we can add a button to skip them in our mod". The button of the other scenes (A, Start, Esc) now works for
  the talk, the injection, the call and waking him up. No option of its own: nothing changes for whoever does not press it. "Skip cutscenes"
  does it by itself.

## Upgrades that change what a weapon does, and weapons found in missions (27 December 2026)
- Owner: the eight kinds as proposed, "more/better ammo types (e.g. more penetration)", "a cheat x-ray vision scope", "upgrade non agency
  weapons e.g. the TMP".
- Chosen without asking: all values. Piercing rounds stop at walls (the wacky drill rounds go through them). Tranquilliser rounds take two
  seconds, the time the original's own script names. The folding stock is not for sniper rifles: they have their case. The original's
  submachine gun needs none.
- Night vision brightens by how dark the picture in the scope is, up to six times, so it can be used by day as well.
- Silencer and scope (owner: "can we make better silencers too? Maybe scopes for all weapons with more zoom options"): the original's own
  stages of a silencer, the last of which it has but never uses; four zoom levels everywhere, then nearer. Neither is to be seen on the weapon.
- Weapons found in missions get our upgrades only: the original has no parts for them. What is bought belongs to the kind of weapon.
  Night vision needs a scope, the weapon's own or ours.
- Not for the rifle with tranquilliser darts and the prop pistol of the opera.
- 28 December (owner): lucky bullets keep "they swap places", although swap rounds exist as well. The swap coin acts at the first touch of the ground.

## New display and menus in the mission (28 December 2026)
- Owner, on seeing the drafts: "yes, build it all with the touch of colour buttons". One option for all of it, "New display and menus".
- Buttons are drawings of our own: grey see-through tiles like the original's, colour only on the letters of Xbox and PlayStation. A
  collection from the internet (Kenney, free) was looked at and not used.
- Health and "!" are flat red and yellow without shading, as in the original.
- Inventory: a small sign for each kind of thing instead of the turning models, the ammunition in the weapon and besides, and the game's
  own description of what is chosen. The same for one player, where the game goes on standing still while it is open.
  29 December (owner: "why have you removed the old style spinning inventory? From single player"): one player has the original window again.
  "Improve the original not replace for single player": the rule for one player from now on.
  Drafts with the look of the split screen list turned down: "neither a or b. All we need to do is redraw what's already there." So the
  inventory window is drawn anew exactly as it is, and the pause menu with one player has the original's layout, without the column on the right
  ("Use the original pause layout in single player"); "Mission failed" likewise.
- Pause: one large page for everybody, led by whoever paused. Loading, saving and quitting are still the game's own entries underneath.
- Fist (owner: "just clean that one up", "the fingers seem to curve in more in the original one"): the first drawing kept, with fingers measured
  on the original. A freer drawing was turned down.
- To be redrawn next, in this order, each as a draft first (owner, 28 December: "yes, add them in that order and send drafts first"): crosshair
  and mouse pointer, scope, binoculars, security camera, "Mission failed" and loading screens. After them the main menu, difficulty, list of
  missions and the options and questions in the style of the pause page, then the map.
- Crosshair (owner, 28 December: "Draft B for the crosshair"): the original's shape and measurements, sharp and in clean colours, with a thin
  dark edge so that it can be seen on bright ground. White and red, cross and ring. Comes with the version after the one being checked now.
- Scopes (owner, 28 December: "yes, build the scopes like the draft"): truly round rims and soft edges, made from the game's own shapes; place,
  sway, recoil, blur, reflections and colours stay the game's.
- Binoculars (owner, 28 December: "Yes looks fine. Don't do any checks yet"): the same shape made of two true circles, notch and corners rounded, soft
  edge, one straight line under the distance. Written, not built or tested until the owner says so.
- Mouse pointer, "Mission failed", loading screen, security camera (owner, 28 December: "yes, build them, camera with the finer grain"). Pointer:
  the original's arrow, smooth, with a thin dark edge. "Mission failed": like the pause page, a box for each player with how and where he died
  and his rank. Camera: the same green, finer grain that does not repeat, no picture lines (draft A).
- Loading screen: figures and painted background stay as they are; a freer, redrawn map was tried and turned down ("That stuff is fine. It just
  the extension to 16:9 that looks funny"). Only what lies beside the original's 4:3 picture is new. The dial there has two
  rows of numbers like the original's (owner, 28 December: "it's like there's two sets of numbers not one", then "Yea the loading screen looks good").
  Letters and numbers there (owner: "The wording/font can be cleaned up. It looks a bit rounded", "The Q and apostrophes need cleaned up",
  "And the B"): every letter drawn from corners and fitted to the original, numbers in a font with straight ends and a 1 with a foot.
- Main menu of our own, when its turn comes (owner, 28 December: "we'll probably want to make our own main menu"): without "Eidos Online", whose
  service is gone. "Credits" stays (owner, 28 December: "yes keep Credits"). Drafts A (words on the picture) and B (like the pause page) for main
  menu, difficulty and mission list are with the owner: `out/drafts/main_draft.py`. Owner: "closer to the original. Like draft a bit without
  the vignette/dark part at the side". Second round `main_draft2.py`: words at the original's places, no shade; A1 chosen entry grey as in the original, A2 with a bar. Owner: **"A1 and without the player bar."**
  Missions not yet unlocked stay hidden, as in the original. Logo: owner, "can probably look online"; reference is the clear logo
  of 1920x518 dots from gamesdb.launchbox-app.com (game 5099), to be drawn after, not to be put into the repository. The emblem: owner, 28 December, "could be cleaned up", "just look online for high quality line art of it", "it has a sort of gold bar texture": outline after the line art of worldvectorlogo.com (hitman-1), laid over the game's own, with the grain of cast gold. Written in `src/mainmenu.h` (28 December, not compiled yet). The entries come from `menu/frontend.xml` in `HitmanBloodMoney.ZIP`, a
  text like the ones `menu.h` already changes while the game reads them.

**Order of work (owner, 28 December):** "just do the rest then test all in one go while the other projects are ongoing": the remaining pages are drafted and written first (option pages, questions, saving, loading, profiles, bribe page, own map, keyhole edges, "Dist."), then binoculars, main menu and all of these are built and tested together. The main menu without the players at the bottom (said twice).
Drafts of the option pages, questions, saving, profiles, name entry and bribes sent on 28 December (`out/drafts/opt_draft.py`), not yet approved. Their style: from the main menu like draft A1, in a mission and for questions the frame of the pause page, bribes like the results pages with the points the original names (civilians 15, police 40, new identity all).

**Every page for mouse, keyboard and controller (owner, 28 December: "keep in mind these will be used on both mouse and keyboard and controller").** For all pages of ours, also those already built (pause, "Mission failed", loadout, results, option pages):
- everything that can be chosen can be clicked, the signs at the lower edge too; what the mouse is on becomes the chosen entry;
- values have an arrow on each side to click, sliders can be dragged, long lists turn with the wheel;
- the signs follow what was used last (controller: its own buttons; else Enter, Esc and Space for "Accept"); the pointer is seen only while the mouse is used;
- everything can be reached by keyboard alone and by controller alone; names are typed on a keyboard, chosen letter by letter with a controller or the mouse.
Draft with both side by side: `out/drafts/opt_draft2.py`. In the test each page is gone through all three ways.
Owner on the second round: "make them closer visually to how the originals look too". Third round `out/drafts/opt_draft3.py` (sent 28 December, not yet approved): the game's own windows with their measured tones (title bar 74 with a light upper edge, body 7, lower strip 39; profiles body 44, title bar 80), one column at the original's places, red sliders with a white marker, chosen word grey instead of a bar, "Accept" and "Cancel" in the lower strip, bribes in the original's order. New are only the larger sharp letters, the signs in front of "Back"/"Cancel", arrows beside values and the letters to choose from for a name. No sign in front of an entry that is not the chosen one ("A" stands for the chosen one).

Owner on the third round: "Visually a lot better", but "I don't think all the in-game menus are black though". Right: measured in kept test pictures (`runs/i1/shot_25`, `f5/shot_47`, `f7/shot_100`). Large windows in a mission ("IngameBackground": options, load, save, quit, restart) have the body 45,42,42 and the bar 80,79,79, a little seen through, first row 29 page units below the upper edge, rows 18 apart. Only the small question on top ("SaveLoadDialog") is black (7) with a strip of 39, and the window behind it is shown at half brightness. "Quit?" and "Restart?" stand in the large grey window with "Yes No" under the text and "Back" below. "No" is chosen first in the original, so ours does the same (this answers the open question). Fourth round: `out/drafts/opt_draft4.py`, `draft_options4.png` (sent 28 December, not yet approved). Proposed with it: the same grey for our pause and "Mission failed" pages.

Owner, 28 December: "Looks better now. Yes update the rest of the pages to fit/match". The fourth round is approved, and with it the game's own grey for our pause, "Mission failed" and all other pages of ours that stand in a window. Still nothing compiled before the big test.

Chosen while writing (to be confirmed): the inventory stays black, because the original's is; on the page of bribes the notoriety is shown before and after ("45 > 30/100") while something is ticked, as the original changes its bar then; a profile's name is written with A, X deletes, Y creates it; "&" stands among the letters instead of ".", which the game does not allow there.

## Map of our own: drafts sent, waiting for an answer (28 December 2026)

Drawn from the game's own floor plans; ground, grid, frame and signs measured on the original. Drafts: quarter view, whole
screen, three players with the live map, sheet of signs. Not built.

- The frame fills the view instead of 4:3; all players are kept in the picture.
- A player on another floor is faint, with an arrow and the name of the floor; the list of floors shows a dot per player.
- Legend opened and closed with a button (Y or L), signs along the lower edge follow what was used last.
- Mark: one per player, in their colour, on every map. Proposed as well: seen in the views with the distance.
- Corner map: option, off at first, lower right. To settle: it is where the weapon box appears.
- Signs: the owner wanted them closer to the original, as they look in the game. Traced from its sheet dot by dot, and drawn as the game
  does it (guide: CMapIconDraw): the colour is added to the ground as light, no dark edge; one size for all (38.7 of 853 units at the live
  map's zoom), a quarter smaller for people, bodies, stairs, ICA, star; growing with the zoom to the power 0.35. Replaces "same size at
  every zoom". Players in full size. The grid only beside the floors. The star has balls at its points, as a sheriff's badge (owner).
- The floor plans are layers: streets and driveways (MAP_Streets, surface Map_WalkableArea_2) lie 50 above the ground. Surfaces and
  their tones: WalkableArea .247, WalkableArea_2 .286, Bridge .376, NoWalk .576, BuildingsOutside .596; on the map they differ by just
  that. Our map has to keep the game's own plans with their heights and tones, in every mission (owner missed the driveway of M05).
- Event picture: the original's is a strip, a third of the view along the right side or the lower edge, with a bar on its inner side
  5 % as wide as the strip (guide: UpdateViewportSize, UpdateBorder). It keeps that place; the bar becomes black with two thin light lines.
  What the original's bar looks like is not known. The corner map moves beside the strip.

## Wardrobe, keyhole, lettering of the scopes: drafts sent (28 December 2026)

**Wardrobe and keyhole taken out again (owner, evening of 28 December):** "Why are you guessing?", "Take out the keyhole and wardrobe please",
"Or at least use the games code to do it from openbloodmoney", "Or the game files". The game's own door and keyhole are shown. The reason for
ours was wrong as well: a calculation said that the originals end within a wide screen; runs at 4:3, 16:9 and 3840x1612 show that they do not.
**Rule, once more: sizes and places come from the guide, the level files or the running game. A picture only confirms them.**

- Shapes from the level file (OverLay_ClosetDoor_01, OverLay_Keyhole_NoTrans_01). By calculation they end within the screen when it is
  wider than 4:3, so that the room shows beside them; ours reach to the edge. Not seen in a run, neither is the light on them.
- Wood and metal are made by calculation, in the tones of the original; its pictures are not used.
- OverLay_ContainerLid_01 is in the file but no kind of view in the guide uses it: left alone.
- "Dist.", "Zoom" and the digits are drawn anew after the original's outlines.

## Check for untouched menus and signs (28 December 2026)

All menu files (frontend, ingame, briefing, premiss, postmiss, saveandc, default), all interface pictures in every level file and the
guide's display code gone through. Not redrawn or adapted yet (put to the owner, with a proposal each):

- Second sheet of the map (Bitmaps/InGameMap/Legend_02_BIT, in M00, M08, M10, M13): wide stairs, a quarter circle. Goes with the map.
- Newspaper: frame round it (Newspaper/NewspaperViewerFrame_01) and its letters (BPM, VIRG, VII, VIB, more of Square 721). Its photos stay.
- Credits (main menu, end of the game), the copyright text at the start.
- Training window in Death of a Showman (TrainingBriefing). "!" and tick at the messages of a mission.
- Messages with one answer or two that are not Yes/No (Ok, Cancel, Retry, Continue, Delete), "press new button": no signs yet.
- Pages of saveandcontinue (SaveOptionsMenu, SaveCompleteMenu), seen only with saving by itself off.
- Not on PC: AdjustScreenMenu, ControllerLossMenu, memory card pages. Eidos Online stays out.

Owner's answer about the newspaper (28 December 2026): "Can do the newspaper menu but not the newspaper itself". So only the frame and
the signs/buttons round it are redrawn; the paper, its photos and its own letters (BPM, VIRG, VII, VIB) stay the game's.

Drafts of the newspaper page and the two marks sent (28 December 2026, waiting for an answer; build folder, out/drafts/news_draft.py):

- Page: near-black with a fine grain, two thin green lines of light at 44.6 and 1236.6 of 1280, soft light round the paper; the paper as
  it is. "Press [A or Enter] to continue" where the original has its words (74, 404 of 853 x 480), the button as a sign in the line.
  Under it, new: right stick / drag "Move", left stick / wheel "Zoom". Both sticks and dragging are the game's own (guide:
  ZStatisticsTest), the wheel would be new; a click zooming in and a right click zooming out stay.
- Marks: tick and "!" in a ring, traced from the game's own 32x32 pictures (M01_main.TEX 1108, 1109; fit .97 and .98).
- The three small faces in every level file (1141-1143) belong to the friends list of Eidos Online by order of names: left out.
- Correction: tick and "!" were not untouched. They have been ours since 28 December (art/hud/done.png, look.png; `ringed()` in
  art/hud.py), only drawn freely. The new tracing is closer, above all the tick, and is to take their place. The double arrows of the
  briefing are done too (art/signs/more-up.png, more-down.png).
- Owner: "The exclamation mark should be rounder." Now a teardrop with a round top and a round foot (`drop()` in news_draft.py, fit .98).

## Rank, timer and contracts in the look of the redrawn display (28 December 2026)

Owner: "make sure our rank tracker and timer are up to date with the redrawn UI too", "Also update the contracts in game UI to match
this all too", then "All the drafts look good" (out/drafts/rank_draft.py, contract_draft.py). Newspaper page and the two marks
approved with it ("yes looks better").

- Rank and time: one more row on top of the health display, same ground, lines and fading. A small square has the player's colour; when
  the rank has just changed the upper line has it for four seconds. The team's rank is a second row, the reason stands above it.
- One time for all: a strip in the middle at the top that fades to both sides.
- Contracts: strip at the top (whom, how, points with the colours), messages with a small heading. The same strip serves every
  message of ours in a mission (down, reviving, waiting at the exit).
- Nothing of this in the view of a player who watches a scene, as in the original.
- Option "New display and menus" off: everything looks as before.

## First clean up, then build (28 December 2026)

Owner: "Let's leave those suggestions for now. I think now we just clean up what UI we have to try and match the original game as best
we can before implementing it." Left for now: barcode, signs in the levels, bullet holes, blood. Next: every redrawn piece beside its
original, measured; what differs is drawn closer. No further code until then.

Done in this round (`art/signs.py`, `art/hud.py`; pictures in `art/signs`, `art/hud`; compared with `compare.py` in the build folder):
- Explosives: the sign is dark rays and debris on yellow, not yellow rays on black. Drawn after the standard sign (owner's hint).
- Health: the sword of Paracelsus with a snake (owner's hint). A plain silhouette: no eye and no mouth, as in the original (owner).
- Fist with thin rays, eye with round ends and its large shadow, arrows, compass (short strokes), marker, the two thin lines without
  shadow, the name Kruger & Schmidt (gold is brown in the depth; gold, steel and blue are a dot taller than silver; frame lines).
- Symbols that sat a quarter to a whole dot beside their place were moved.
- Words in the main menu and on the option pages: the game's own size (owner: "game's own size"). "Larger" in the size option stays.
- Owner: "Instead of guessing just check the games code": places, fonts and sizes come from the guide and the game's own menu texts,
  a picture only confirms them.
- The rest of the pages beside the original (28 December):
  - Fits already: results, bribes, inventory, briefing, map, loading screen (apart from the wider sides and the dial the owner wanted).
  - Our small windows (controllers, colours, buttons, names): words in the game's small font too, only the title in the larger one.
  - Pause and "Mission failed": too large, black, the chosen row a coloured bar. Draft in the game's own window of 640 x 480 dots with
    its rows (`IngameMenu`, `MissionFailedMenu` in ingame.xml), players on the right (`draft_pause5.png`). **Owner: "That's more like it."** Written (`src/pause.h`), not compiled.
  - Loadout: stood on the metal plate of the game's upgrade page. Draft in the look of its real loadout page, "Weapons select": dark
    plate, corner brackets, blue-green words, dotted field, chosen one between two thin lines (`draft_loadout5.png`).
    **Owner: "That's more like it."** Written (`src/loadout.h`), not compiled. Nine rows are in sight; the line under them sits a little higher
    than in the draft so that all stages of an upgrade fit; what is fitted stands under a weapon by name instead of signs; the entry under
    the mouse becomes the chosen one. The metal plate stays for nothing of ours.
- Second look, asked for by the owner ("What about the rest of the UI pages? Like profile select and results etc."):
  - Results did not fit as well as noted above. Measured on the original (picture of 1280 x 720): grey 103 everywhere, frame of one dot, a soft
    dark glow round it, 4 dots of black inside, bars of 18 dots with black fields let into them, no stripes, noughts as white as the rest,
    dotted dividers (`genericHorizontalDots`). Draft for all pages after a mission: `draft_results5.png`. The names of the groups go.
    Owner, 28 December: "Yes". Written (`src/results.h`, all four pages, bribes and money too; "Restart", "Back" and "Continue" stand level
    with the table and have their signs), not compiled.
  - Profiles: page, letters and places are the game's own already; only signs are added.
- **Picture behind the profiles (owner: "find higher quality versions of the art online", "By picture I mean the 47 render", "A02 is the one").**
  Found on a press disc of the publisher (Germany, 2006, Internet Archive), `Cover_Back_Comp`, 2529 x 3500: the same 47 and the same sign. The
  game mirrored him and tilted his head. Sign three times as fine as the game's, 47 a quarter finer; the sides are no longer cut off. Put
  together again in the game's light: `out/picture47/comp.py`, `draft_profile.png`. It belongs to the publisher (see the end of this entry). Owner: "We don't have to match it exactly in this case. Just have it line up similarly": so the box picture stays in one
  piece (not cut out, not mirrored), 47 on the left, the sign on the right (`out/picture47/whole.py`). Then: "Needs to match the original one more in colour", "zoom in closer", "B is a better match" (47 as large as in
  the game). So: his size and the sign's place as in the game, joined behind the window; colours measured on the original (never brighter than
  40 of 255, bright spots paler: r/g 1.29 to 1.19, b/g .45 to .64). `draft_profile3.png`. Then: "Anyway to mirror 47 himself?": mirrored, the tie in front of the town as in the game
  (`mirror.py`, `draft_profile4.png`). "Looks good now. 47 still a bit too yellow though": brightness and colour of him alone taken from him in the
  game, light spots pale, jacket darker (`draft_profile5.png`; the finished picture is `whole.png`, 2560 x 1440). **Part of the mod by the owner's word ("It's in the game so just include it"): `art/profile47.jpg`,
  credited to IO Interactive and Eidos.** The other files of the disc stay out. Joining it with the game's own picture was tried once more and
  turned down ("I think just the drafts you showed before were better", "No cutting up like you were trying"): it stays the approved one, one
  whole picture as high as the screen, drawn by the first of the game's four pieces (`src/brief.h`, `FacePiece`). Under "New display and menus".
- **Option "Skip start-up videos" (owner: "skip the bootup videos and splash screens"):** logos, intro and the five seconds of the copyright
  page. An option of its own, off at first; "Skip cutscenes" already left out the two films, but not the page. Written, not compiled.
  To see in the test: with it on, the profiles come at once; with it off, everything as before.

## The map and the last pages, written (28 December 2026, owner: "yes, do the map next then the rest")

Nothing of it compiled or run yet, by the owner's word ("Don't do any checks yet", "test all in one go").

- **Our own map** (`src/ownmap.h`) after the approved drafts, on the game's own plans with their heights and tones. Controller: left stick
  moves, triggers or right stick zoom, A marks, X or D-pad down/right next floor, D-pad up/left the one before, Y legend, B, LB or Start
  close. Keyboard and mouse: W A S D or dragging, wheel (what is under the pointer stays there), + and -, right click or Space marks, Up
  and Down floors, L legend, Esc or M close. W and S no longer zoom. Marks: one for each player, seen by all, on the maps and in the views.
- **Small map in the corner** (`src/cornermap.h`, option "Small map in the corner", off at first). Each floor is photographed once when it is first
  needed; for that one frame a view stands still.
- **Bar of the event picture** (`src/eventbar.h`), **lettering of the scopes** (`art/scopeletters.py`)
  as in the drafts.
- **Newspaper page** (`src/news.h`, `art/newswords.py`): words with signs, "continue" can be clicked, sticks move and zoom. Found in the PC
  program: the wheel, W A S D and dragging were there already, but a notch of the wheel was about 2 % and no stick was asked. A notch is now the
  step of a click, 15 %. The two green lines and the light round the paper stay the game's: they are thin already, the draft only
  had them a little sharper.
- **Without a draft, in the same style:** signs in front of the chosen answer in every short message (Ok, Retry, Cancel, Delete, Continue; also after a
  mission), of "Back" in the credits and in the words of Death of a Showman, of "Continue" after the last credits; second sheet of
  the map (wide stairs, quarter circle) four times as fine.
- **Left as they are, with the reason:** "Press a new button" (whatever is pressed next counts, Esc too, so there is nothing to show), the save
  pages after a mission (same page, picture and letters as the profiles), the copyright text (already in our letters, "Skip start-up
  videos" leaves it out).

## A test version before the check (owner, 28 December 2026)

"Can you publish it so I can test? We can do the checks when we're allowed": published without `tools/key.sh`, once, marked as a test version on
GitHub (`UNCHECKED=<run>` for `tools/package.sh` and `tools/release.sh`), so nobody else is told to update to it. The check follows, and then an
ordinary version. The rule "no package without a passed check" stays.
Later the same evening: "Just publish it normally anyways so it's easier to get to". It is the newest ordinary version now; its page says that the
check has not been run.

## Leaning, and pointing on another button (owner, 29 December 2026)

- Leaning as proposed ("Sounds good though"): option under Enhancements, off at first, for all players; Z / C or LB held with the left stick;
  guards go by the game's own rule. Speed and distance are those of the original movement. Shooting while leaning: not built, not asked for.
- Pointing: "Can you put the marking on clicking say the right stick in instead?" A short click still changes the camera, held in it points.

## Things from Hitman 2: Silent Assassin (owner, 29 December 2026)

- "Probably a single weapon to start and maybe look at that level editor to see what we can do with it." First weapon: the katana.
- Files of the other games never go into the repository or the package; they are read from the player's own copy on the player's own PC, as with
  the music.
- Chosen while the owner slept, to be gone over: the katana is a weapon of its own, everybody has it in his inventory at the start (guards would
  fetch one lying on the ground). No katana in A House of Cards and Till Death Do Us Part. Its force is the sword cane's or a kitchen knife's
  until the value of Hitman 2 is known. It stays a trial (`port=1`), because a player's PC would also need the converter.

- Katana: "preferably own weapon with it's damage taken from silent assassin"; later, "for now let's go back to the cut content/original plan".
- Tools of our own to look for cut content: wished ("Or even just write some tools ourselves to do it").
- "yes, build it" (the albino disarms bombs, option, off at first). The helicopter key "probably refers to the you better watch out level": right, that
  level still has the zone `ExitBox_HelipadKeyCheck` and the guards `HelmetCheckGuards` with a search gate at the pilot's room.
- **Proposal, not built (29 December), number 3 of the list: the sweetheart's warning.** Read in the files: the line has a text and a recording in the
  mission (`M02_SAAG_01SweetAss`: a bald man killed a sweetheart, dragged her into a closet, is probably disguised by now, stop him); her
  script (guide: M02_M02_Sweetheartassassin.c) only ever says the other line, "Men are so easy". So voice and person are there, the scene that
  used them is not. Not known: when it was meant to happen.
  Proposed: if she is still alive and has seen 47 walk out of her room, or he has attacked her and she got away, she runs to the nearest guard, says it
  once, and the guards of the party look for his present clothes (the original's own way of passing on a disguise). With several players
  only the one she dealt with is meant. Option in Enhancements, off at first. Questions: this moment, or only after a real attack on her?
- **Proposal, not built (29 December):** the makers' recorder (NOTES, "Hidden settings"). With the inputs of all players added it could play a
  mission back exactly. Two uses: a crash of the players' evening could be repeated here from their file instead of being guessed at, and a
  mission could be watched again. Needed first: a test with walking and shooting players, four of them, and a restart; a run of an hour would be
  about 400 MB as it is. Question to the owner: worth building, first only for the crash reports?
- Night of 29 December: "Continue to work on the cut content while I'm away and try to find more in the game files. I'm very interested in what is
  unused or left behind in the packed files. If you're done with that then try porting something simple from hitman 2."

## Spare magazines, bipod and the look of the upgrades (29 December 2026)
- "yes, build the extra magazines and the bipod". Built as numbers 19 and 20 of our weapon upgrades, one step each, price and moment as the others with one step.
- Chosen: the magazines only for 47's own five weapons (the original gives extra magazines to no others) and on top of its own extra ammo, so five in all;
  the bipod for everything but pistols, 40 % less sway (the original's own number), also on top of what pistol grip and light frame take off.
  Not visible on the weapon.
- "Also can we update the load out screen. We need to include what the "Upgrades" section looks like."
- **"In single player the weapon selection screen just needs to look like an improvement on the default"**: with one player the game's own page stays,
  sharper and wider, and our upgrades belong into it. That takes back "Own loadout for each player also works alone (one column)".
- Drafts sent 29 December, waiting for an answer (`out/drafts/upg_draft.py`, `upg_one.png`, `upg_multi.png`):
  - One player: "Weapons select" and the Kruger Schmidt pages stay. New on the first: larger rows, a box for "comes along", signs of what is fitted, the
    fitted upgrades in the list on the right, money. On the second: our upgrades in the same row of signs, joints in the boxes gone, "$277,000".
  - Several players, first draft with three signs in a row: turned down. **"I think for splitscreen our old layout was better. Just need to make it more
    visually like the old one"**: the list stays, only its look is that of the original's upgrade section (`upg_draft2.py`, `upg_list.png`): metal
    bar with the weapon, black window in the grey frame, signs grey / yellow / red by state, the chosen row in the white frame, prices green.
  - Way to build it for one player: the original's row asks a small list for everything (guide: `IUpgradeInterface`: GetSize, GetTier, GetState,
    GetName, GetPrice, Select), so ours can be added at its end.
- **"yes, build both like the drafts"** and "Doesn't look like all the text is fitting properly." Built (`src/solo.h`, `src/loadout.h`, `art/column.py`). Chosen on the way:
  - New option "More upgrades" (Enhancements > Play, on): our upgrades and equipment for one player. "Own loadout for each player" counts with two or more only.
  - Weapons from missions had no upgrades alone any more, because the original's page lists only 47's own five. Those that come along (up to three) now
    have rows of their own there, above "Misc. equipment"; empty ones are not seen and passed over.
  - Signs of buttons only where the button does something: Back and Buy / Unequip. X for "Details" was in the draft, but the PC version does not know it.
  - More than ten rows (weapons from missions in the list): the original's narrower spacing and no small signs below the names; the names of what is
    fitted stay on the right.
- **"Maybe see about refactoring and tidying up for now. / Maybe do another round of checks against the source code to see if there's any bugs we haven't
  caught"** (29 December). Sixth audit and tidying, table in `docs/NOTES.md`. The weapon pages were held back until its faults were repaired.
- **"Need to make sure none of the original upgrades had their little previews changed"**: every original upgrade keeps the turning model of the game; only
  ours, which have no model, show a sign there. Compared page by page with the unmodified one before publishing.
- **"Also for some of our upgrades can we not reuse some of the models? E.g. the scopes, silencers etc."** Built: the page looks for the part by the
  upgrade's name, ours name a fitting one of the original's; of another weapon if this one has none (it goes back before the next is shown). Signs
  stay where nothing fits: recoil spring, heavy rounds, hollow points, marking rounds, bipod, soft soles, coin, wire, holster, first-aid kit.
- **"And maybe for our own scopes their own scope graphic?"** Drafts sent (`scopes_own.py`): Scope 1 three posts and a red dot, 2 a scale with figures, 3 a
  red ring with marks for far shots, night vision an arrow head and a rubber eyepiece. Then found in the source: bullets fly straight and never drop, so
  the marks for far shots would have been wrong. Second drafts (`scopes_own2.py`): Scope 3 shows the real distance instead, night vision has no figures.
- **"yes, build the four scopes like the new drafts"** (29 December). `src/reticle.h`. They show on every weapon that has the upgrade fitted, also on one
  with a scope of the game's: tube, glass, sway and zoom stay the game's. With Scope 3 and night vision together: night vision's marks and the distance.

**Players bump into each other (29 December).** The original's own rule for four players, found while comparing: it was never active because only the
first player's place was filled. Owner: "yes, add it as an option, off by default". Built as an option on the page of the rules. My choice: somebody who is
down or dead does not block the way, so that he can be reached.

**Own money for each player (29 December).** Owner: "Also can we add the separate money pools too". This changes "Money stays shared" of 27 December, as an
option, off at first. My choices, to be looked at together: the profile keeps its one account and each player has a share of it, so the shares always add up
to the money that is really there; what a mission pays is split evenly (owner, 27 December: "we all get the same payouts"); everybody buys with his own
share, what is bought is still for all; bribes are paid by all together; whoever is not playing keeps his share. Only with "Own loadout for each player",
because nowhere else can several players buy.
Written on the same day (`purse.h`), one set of shares per difficulty like the game's own account, kept in `upgrades.txt`. Whoever joins later gets an even
part of what the others have. With "Unlimited money" on there is one account for all.

**When all upgrades can be bought (29 December).** Owner: "maybe we can add an option to say when all upgrades are available". Built as "All upgrades
available" under Enhancements, for one player and several: as in the original (by the money all missions have brought in), after 8, 6, 4 or 2 missions, or
from the start; the training mission does not count, and they still cost money. The cheat "All upgrades for sale" stays.

**Copies of the saves (29 December).** Owner: "do we need all those copies". The installer now makes a copy only if there is none yet of the same saves.
It never deletes one.

**Own money: a bank and a full pay for each player (29 December, evening).** The owner about sharing one pay out: "Don't think a split like that would
work. All the upgrades cost more money than that. What I mean is that each persons bank is split but they all get different total mission earning depending
on their ranking." So nothing is divided any more: everybody has a bank of his own and gets a whole mission's pay, worked out with the game's own rules from
his own results (objectives, bonus for his own rating, less his own costs). Before that, on the same day, the pay was shared out evenly (published 16:02).
"Obviously options for such": "Own money: mission pay" is "By own rating" (at first) or "The same for all". My choices: player 1's bank is the money in the
profile, so the profile stays an ordinary one and everything is as before with the option off; the others begin with as much as player 1 has at that moment;
hints and bribes are paid by all together; what is bought is still for everybody.

**Own upgrades for each player, as an option (29 December, evening).** The owner: "Make upgrades per player and option too". "Own upgrades for each player"
(Team rules, off at first, needs "Own loadout for each player"; works with or without own money): what somebody buys is theirs alone, the others see it
with its price and pay for their own. My choices: what was bought before, or while the option was off, belongs to everybody; whoever has no list yet begins
with player 1's; switched off again, everything anybody has bought is for everybody, so nothing is ever lost.

## Unused music, and listening to music (29 December 2026)
- Owner: "Can we add the unused music maybe first? The title intros, sniper loop and ethnic mix?" Option "Unused music" (Enhancements, Music), off at first.
  Read from the player's own game files, nothing comes with the mod.
- Chosen without asking: Ethnic Mix 2 every other time one of the four long calm pieces begins; the fast sniper loop as soon as somebody aims through a scope,
  otherwise in turns with the slow one; the title intros in turns with the theme's own opening, main menu only.
- Owner: "add the ability to preview the music", then "yes that'd be good. Also allow for all on and all off settings": page "Listen to music", with a box for
  every track, "All on" and "All off". Off means never picked; the file stays. Remembered in `music\off.txt`; new files are on.
- Offered and not answered yet: 47's unused body sounds (climbing, breathing, being strangled) and the cut voice lines, groups 1 and 2.
- "Can we make ave Maria play with the other title themes?": yes. With "Unused music" on, the main menu takes turns between Ave Maria, the main theme
  and the theme with either other opening. "Main theme" and "Ave Maria" are rows on the listening page and can be switched off like the rest; with
  all four off, or the option off, the menu chooses as in the original.
- The slow sniper loop ends when somebody aims through a scope, and the fast one follows. In the original this place plays its piece once.

## Installer (29 December 2026)
- Owner: "Maybe give the user an option to back up their saves instead of always doing it." Both installers ask; Enter means yes. No question when an identical
  copy exists or nobody can answer ("nopause", no terminal: then it is copied).

## Randomiser (29 December 2026)
- Owner: "One thing I'd like to see is if we can do a randomiser", then: "just have the option to enable randomiser. It then adds a randomiser option to the level list at
  the top. From there randomise everything we can via an option." and "replacing the guards with random civilians in that specific level too?"
- Agreed ("yes, what you see, and start building in that order"): looks are shuffled, so every outfit still exists, and the clothes taken from somebody are the ones
  seen on him. "Maybe leave out that new UI": no display of its own. Targets have the game's own red mark on the map, their names stand on the briefing's page of
  infos with the game's "!" sign, the end is the game's own fade.
- "Can you randomise the original targets models too?": yes, they are shuffled like everybody. The red mark stays on the real one. A target is called after what he looks like.
- "Make sure this randomises weapons for NPCs too. Out of everything that's available/loaded": whoever carries a gun gets any gun the mission's file has, 22 kinds.
  The game itself throws out the models of guns it does not need while a mission loads; in a run they stay.
  Chosen by me: unarmed people stay unarmed, knives and clubs stay; left out are the five weapons of the agency (they hold the player's own upgrades, and the game
  counts each one in the level as left behind), the tranquilizer rifle (guards could not hurt anybody) and the Mausers (Curtains Down depends on them).
- Guns lying around are exchanged in the same way, in the same place.
- Chosen by me: the deck is shuffled and runs through once before anything comes back, never the same mission twice in a row; the first and last mission only with an option;
  money, ratings and the story's progress are not touched; the same run number gives the same run; a restart keeps the run.
- "Anyway to randomise it on restart?": option "On restart: Drawn anew". The mission stays, everything else is drawn again. At first: everything the same.

## Upgrades on the shared page, and how loud music is (29 December 2026)
- "I can't seem to access the upgrades even though they're on": several players without "Own loadout for each player" share the game's page. Chosen by me: it has ticks and
  the new upgrades as well, and everybody gets what is fitted there, as they already got the weapons.
- "I can't see recoil spring at all": our upgrades always show their name, effect and price, also while they cannot be bought yet. The game's own stay hidden as in the original.
- "The standard music is really quiet compared to the custom ones. Any way to match them?" Chosen by me: the players' own music goes down to the game's level, not the game's
  up: the original's music is mixed low on purpose, so that voices can be heard. "Volume of my music" and the game's own slider still change it.

## Signs and "Accept" (29 December 2026)
- "The buttons seem to be swapping between controller and mouse. And accept doesn't have an icon", "Maybe have accept be start on controller?"
- "Accept" has a sign on our option pages and on the game's own, and Start accepts from any row. Chosen by me: on the keyboard it is Space, as "Ready" on the loadout page
  (Enter goes on changing the chosen row; Space did the same as Enter there before).
- The signs change to keyboard and mouse only while the controller is quiet, and moving the mouse is enough.
  "The mouse doesn't seem disabled with controllers plugged in": while the controller is used the mouse rests in the menus (no pointer, chooses nothing), until it is
  clearly moved or clicked. In a mission it still turns the camera of player 1. A stick has to be pushed half way to change them back.

## Everybody armed, and where the mission list begins (30 December 2026)
- "Giving everyone guns seems to make them play an animation then instantly kill the player". Chosen by me: at most three civilians at a time against each player, the nearest first,
  one after the other; the first shot after 2 to 3 seconds; aim worse than a guard's. A hit makes them stagger for a moment before they fire again.
- "Yes, random guns out of whatever's loaded in the level": whoever has no gun of his own gets one by lot out of the Randomiser's list, never the same twice in a row.
  Also for people shot with rampage rounds. Left out as there: the agency's weapons, the tranquilizer rifle, the Mausers.
- "When we quit the game we were put in the hideout". Chosen by me: the list begins with the mission just left (after a finished one: the next), never with the hideout;
  after a run by lot with "Randomiser".
- Gun roulette gives no weapons of the agency any more, only guns the mission shows.

## Melee weapons in the Randomiser, and the questions on the Steam Deck (30 December 2026)
- "Yes, add the melee swap as its own box": "Melee weapons lying around", on like the others, never the same kind again in the same place. Only kinds the mission has a pattern, a model
  and every movement of. The box for guns is called "Guns lying around" now. Bringing movements from one mission into another is not done and nobody has looked into it.
- Chosen by me: a drawn loadout ("Your weapons", "All weapons") can hold a hammer, shovel, stiletto, meat cleaver or screwdriver too, under the same condition.
- "Improve the instructions on the shell script for deck. A simple y or n will suffice": every question is answered with y or n and Enter, anything else is asked again.
  Taking the mod out is a question of its own, asked only after "n" to the update. The Windows installer still has its own wording (Enter = yes).

## Wishes and reports of 30 December, night
- "The dark ones look good. The numbers e.g. L3 need cleaned up however": draft B for the Steam Deck's signs, numbers drawn anew. By itself on a Deck; option "Button signs" for every other case.
- "Results are also skipped in a randomiser": the results page comes, bribes and all, and afterwards the profile is as it was. A line at the lower edge says so. Chosen by me: no newspaper.
- "Randomise animation sets e.g. male and female where possible": box "Ways of moving", on like the others. Chosen by me: first the way of walking is drawn, then a person who has it,
  so that women's and men's come up equally often. Special acts stay the person's own if nobody else has them.
- "Give the player 1 handgun, 1 other gun they can holster, a two handed weapon and a melee weapon. The rest e.g. fiber wire, syringes stay the same." "Put the two handed on the players
  inventory. It won't be pulled out and two handed til they do." For every drawn loadout, in the Randomiser or not.
- "Rank tracker also doesn't say/track when you leave your suit behind": said on every difficulty, counted where the original counts it (Professional). Own weapons the same.
- "I can't skip the death timer": Start or Esc for the last stand once nobody is left to help, Start or A (Esc) for the scene. Who does not press keeps the original's three head shots.
- "The upgrades in the list don't appear until after you've bought the first": all steps are listed, a higher one costs what is missing below it as well.
- "I haven't matched to replicate that graphical glitch myself since restarting so just ignore it for now": left.

## Decided while Aidan slept (30 December 2026, from 02:20), to go over
- "Also maybe randomise upgrades for the loadout": box "Upgrades on them", on like the others. One to four upgrades on each of the three drawn guns, any step. Not drawn: tranquilizer rounds
  (nobody would die), folding stock (everything drawn fits anyway) and spare magazines. For every drawn loadout of a run, not for "Random loadout" outside the Randomiser.
  Their names stand above the weapon's picture for four seconds after it is taken in the hand, because there is no page to read them on.
- "Also maybe randomise sounds and music?": two boxes, "Music" and "Sounds of guns", both on. An alarm still sounds like an alarm and a silenced gun stays quiet, so that the ears are not
  deceived in what matters. Left alone: songs of a place or of the story (opera, singer, bars, wedding, funeral), short pieces for an event, voices.
- The black level on the Deck (report 172): the cause there is not proven. Built in: if most things found no light at the start, all are looked up again, three times at most.
- Speed on the Deck: the choice of how graphics memory is filled is measured there too, as on Windows.

## Answers of 30 December, morning
- "It was but maybe just better word the option": "Randomise every mission you pick" is now "Randomise normal missions too".
- "Flat line stairs. Instead of guessing check our map and the old one as well as it's code": done, see report 174. The original's own way with the basement stairs is kept.
- "The leaning could be a deck issue. The weird graphics I'm certain are a deck issue." Leaning closed. "Both times it happened on the deck the whole thing froze", "when I tried to exit the game".
- "Maybe we can make things like this separate?" The pages of options: Split screen, Controllers, Game modes (Contracts, Randomiser), Enhancements, Weapons and upgrades, Bug fixes, Cheats. "Sounds good for now".
- "Yes add the character lod disable": "Full detail for people far away", under Picture, off at first.
- "Enable disabling of certain effects like colour correction etc.": "yes, build the effect switches once it's published". Page "Effects" under Enhancements, each effect original, half or off,
  original at first. Chosen by me: "Red death screen" moved there from Picture; fades and that red picture are not part of "Colour correction". Later, each proposed first: picture controls
  (brightness, contrast, saturation, sharpness), contact shadows and smoother edges, sharper textures made on the player's own PC.

## 30 December, evening
- Targets: "Everything on or off" is now "All boxes on or off" and leaves "Targets" alone. A stored "Of the mission" is dropped once, on purpose.
- Upgrades on guns that are found: on at first. Wacky ones among them: off at first.
- Own music is read by the mod itself on the Deck (dr_libs, free to use).
- To be proposed first: kinds of people (197), voices (201), one drawing style for all menus (199).
- Missions without melee weapons: nothing instead ("Nothing is fine").
- Voices (201): "yes, build both boxes like that". Voices on at first, "What people say" off. Conversations stay. Several people with the same voice: "Duplicates are fine".
- Music in the Randomiser (206), "Sounds like a good idea": Original, Same mood (at first; title music among the calm pieces), Anything.
- Agency weapons (208): left to luck, as before. Owner: "I didn't want an agency weapon always. I just never seen them appearing often", "Which is probably just bad rolls". The guaranteed one is taken out again, never published.
- "Upgrades on items" (210): on at first. Three of our own item upgrades for each player, and a wacky one if "Wacky upgrades among them" is on. The original's own item upgrades stay as bought.
- "Other sounds" (209, 214): Same kind at first, as with the music; also Original and Anything. "What people say" now mixes short cries of pain among themselves too.
- Quick hands (211): 50, 100, 200 % instead of the approved 15, 30, 50, because it was not noticed. **To be confirmed by the owner.**
- Rampage rounds (217): a random gun of the mission instead of the same gun as the shooter's.
- Wacky things for the whole level (221), wish of the owner: "Maybe an option to include upgrade/wacky things that affect the whole level like big heads, small 47 etc." A box of its own, off at first, one thing in each run. Chosen by me: big heads, tiny 47s, low gravity, everybody armed, slow head shots, shared pain.
- Stimulant (223), approved ("Ok sounds good"): an item upgrade, a third faster for 60 s after painkillers or adrenaline, countdown by the health. "Maybe make the wacky one be a bigger speed": Energy drink 2.5 times instead of 1.8, 20 s as before (number chosen by me).
- Black hole mine reaches 25 m instead of 15 ("maybe make it a bit further", number chosen by me).
- To be proposed: one hand for two-handed weapons (216); people with guns who move and take cover like guards (217).
- **Order of work, from now on:** "stop keeping on trying to do these as I'm telling you. Go in the order they're logged on GitHub". New reports are only logged when they come in; work goes through the open issues from the lowest number up.
- Picture controls (192): brightness, contrast, colour strength, sharpness; "no just one and the same", so one setting for all players.
- Kinds of people (197): "sounds good". One hand for two-handed weapons (216): "yes".
- **Sound options of the Randomiser come next, before the menus** ("Can you do those randomiser options next?", 30 December evening): 228 every sound out of one pot, with 235 menu sounds and 231 club music. After that the GitHub order again.
- Who people are (197), chosen by me: every fifth civilian (eight at most) and every fourth guard; off at first; not switched by "All boxes on or off", like the other wild ones.
- Starting places (246): any walkable place inside the level, restricted and open areas alike. Map signs (251): check all signs of all missions. Skipping (252): the scenes inside the levels.
- Every sound by lot (228): "I want every sound randomised as an option."
- Every sound by lot (228): "Just randomise all sound", "And allow it to be customies" (customised): a main switch and a box for each kind.
- Modifiers for a run: blackout, identical, one hit and no guns are brought over from Contracts ("can be bought over for now"); all other ideas are kept for later (report 260).
- Every sound by lot (228), chosen by me: off at first, not switched by "All boxes on or off"; drawn anew every time unless "Once for the mission"; speech comes three times as often; the sound boxes of the Randomiser moved to a page "Sounds" of their own.
- Wording (263): "Weapon recovered" instead of "Weapon taken again".
- Menus (199): "How they look now is fine. I think they just all need consolidated and fixed that's all": no new frames and no redesign, only the same sharpness, white and signs everywhere, single player first.
- One-handed grip (216), chosen by me: the weapon is seen from as far away as before, because the original's sight goes by the same number and nobody agreed to a rifle that is harder to notice; reloading keeps the weapon's own movement with both hands; put away it goes into the left hand as before; not offered for the MP7, the Ruger MP9 and the TMP, which need one hand anyway; sign and price like the other upgrades with one step.

## Armed people who fight like the original's (31 December 2026, report 217, issue 55)

- Approved by the owner on 30 December ("Yes go ahead"): the original's own fighting for "Everybody armed"; for rampage rounds as far as it works against others; at most three at a time against each player.
- Chosen by me: they fight like guards (the original also has civilians who stand still, empty the magazine once and run; that is not what was asked for), but aim as badly as its civilians. After 25 seconds without seeing the player they stop.
- Chosen by me: whoever starts to run away because of a shot he only heard draws a gun as well. The option always said "who would run from a player"; before, only those counted who had seen it.
- Left as it is, a question to the owner: in the original nine of ten hits by anybody but 47 do nothing to people (`ignoreDamageChance` 0.9). So a rampage kills few.

## Colours of 47 and 47's model in the Randomiser (night of 31 December 2026, reports 274 and 276, issues 112 and 114)

- The owner: the exact colour that was chosen instead of a shade ("Any way to just get it coloured as per what the user puts in?"); everything can be coloured, ties and glasses included; "Colours are strong enough"; editing by a map of the parts: "Yeah sounds like a good idea and worth a try."
- Chosen by me: the colour of lamps no longer tints a coloured cloth, only how bright it is. White uniforms take the colour fully too.
- Chosen by me: a disguise without a hat, glasses and so on leaves that colour unused; a hat without a colour of its own takes that of the jacket.
- Chosen by me: eight places for own looks, numbered; names for them come later.
- 47's model, agreed ("Yes that's fine"): two boxes, both off at first and not switched by "All boxes on or off". Guards see 47 in his suit as before; in a disguise he looks as always.
- Chosen by me: people like 47 wear their own clothes (the game has a finished 47 for all clothes that can be taken), because 47's own suit left them without a tie. One person in eight, at least one, at most twelve. Women and people whose clothes cannot be taken are left out there; for "47's body" everybody but animals is drawn.
- Roguelike (282): only logged; to be planned with the owner.

## Page with the colours, second round (31 December 2026, reports 283 and 285, issues 121 and 123)

- The owner: less empty room, a little higher, stronger themes, hex codes, 47 himself turning beside the lists. In the main menu "Just use what's in the menu": the 47 who lies in the church there. No pictures of him are shipped.
- Chosen by me: in the main menu he stands upright, starts from the front and wears the white suit he has there. Turned by hand he waits 2.5 seconds before he turns on by himself.
- Chosen by me: his white suit (main menu, Requiem) counts as his own suit, not as a disguise: it takes the player's colours with every setting of "Disguise colours", and stays white where nothing is chosen.
- Chosen by me: themes by hand, since the lists on the web contradict each other.

## Bug fixes and the map (31 December 2026, reports 251, 253, 277 to 281, 284; issues 89, 91, 115 to 119, 122)

- The owner: "Yes go ahead" to the five faults as one release, then "Let's do the map ones".
- Chosen by me: tranquilliser and sleepy rounds put a person to sleep at once instead of after two seconds.
- Chosen by me: only the player who paused moves the pause menu. If that controller goes away everybody can; keyboard and mouse always work.
- Chosen by me: newspaper as on the consoles: left stick moves, right stick zooms, about a second from one end to the other (it was a tenth of a second).
- Chosen by me: the list of equipment at the start of a mission has at most eight lines, then "and N more".
- Signs the original leaves off the map on the harder difficulties stay off. The owner: "It's fine not to enable them just wasn't sure professional did that". An option for it was tried and taken out again.
- The owner: tranquilliser and sleepy rounds make no sound at all, "either" (report 287). Done like decoy rounds: silent for people and for the players. Whom a dart only flies past does not notice it.
- The owner: "maybe increase the range upgrades range", "Same with precision", "figure out if we can make bullets go further" (report 288). Chosen by me: Long barrel 2, 3 and 5 times the range (was 15, 30, 50 % more), Match barrel 40, 70 and 90 % (was 15, 30, 50 %).

## Trick rounds, second version (31 December 2026)
- Swap, magnet and party rounds do the normal damage of the shot, and the trick happens even if the shot kills; magnet and party rounds make a rag doll at once, swap rounds do not
  (proposed, owner: "Yes to those trick rounds"). Replaces the choice of 27 December that they do no harm.
- Cannon rounds throw further (owner: "maybe make the cannon rounds throw even further").
- Next, agreed: rounds to buy that throw people back (#127), an upgrade for throwing things further (#128), before the menus.
- 31 December, "Play songs to the end": "That's fine. Play them to the end." Alarm songs too; the option is off at first; an alarm still begins at once.
- 31 December, colours: "Basically let's go level by level til we're happy with this": one level at a time, pictures to the owner, the next one only when they are happy with it. Death of a Showman first, the people's faces included.
- 31 December, colours: "Make sure everything uses the new method when coloured": the shades of the picture laid over the chosen colour, measured by the picture itself; no spot by spot any more.
- 31 December, agreed ("Let's do that"): knockback rounds to buy in three steps, 2, 4 and 6 m, not for submachine guns; in a disguise the random body stays, the disguise counts. Chosen by me: "Throwing arm" is one item upgrade without steps; knockback does nothing together with tranquilliser rounds.
