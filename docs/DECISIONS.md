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
- **Test games without a picture:** wish of the owner, 27 December, to spare the PC and the other sessions. To build after the release, for tests that only read the log (points, keycards, saving, restarting), perhaps faster than real time; first compared with ordinary runs. The full check before a release keeps its picture.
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
- Mouse pointer, "Mission failed", loading screen, security camera (owner, 28 December: "yes, build them, camera with the finer grain"). Pointer:
  the original's arrow, smooth, with a thin dark edge. "Mission failed": like the pause page, a box for each player with how and where he died
  and his rank. Camera: the same green, finer grain that does not repeat, no picture lines (draft A).
- Loading screen: figures and painted background stay as they are; a freer, redrawn map was tried and turned down ("That stuff is fine. It just
  the extension to 16:9 that looks funny"). Only what lies beside the original's 4:3 picture is new. The dial there has two
  rows of numbers like the original's (owner, 28 December: "it's like there's two sets of numbers not one", then "Yea the loading screen looks good").
  Letters and numbers there (owner: "The wording/font can be cleaned up. It looks a bit rounded", "The Q and apostrophes need cleaned up",
  "And the B"): every letter drawn from corners and fitted to the original, numbers in a font with straight ends and a 1 with a foot.
- Main menu of our own, when its turn comes (owner, 28 December: "we'll probably want to make our own main menu"): without "Eidos Online", whose
  service is gone. "Credits" stays unless the owner says otherwise. The entries come from `menu/frontend.xml` in `HitmanBloodMoney.ZIP`, a
  text like the ones `menu.h` already changes while the game reads them.
