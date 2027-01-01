# Hitman: Blood Money - local split screen (2-4 players, one game process, no networking)

History of the work, oldest first; the newest section is the last one. `PLAN.md`, named in some headings, was the plan of 23 December; it is done and only in the git history. The same goes for files that no longer exist.
What counts today: `../HANDOVER.md`.

Goal set by the owner 2026-12-22: 2-4 players, one PC, one running copy, no multiplayer/networking.
Playbook: cranebeaker/coop-anything AGENTS.md (commit 0d47b39), "split screen inside one copy".

## Game identity
- Steam app 6860, build id 251797. HitmanBloodMoney.exe SHA-256 b45bf59665f98b6547152218f33a0fe006836290f004960a49c37918f22d2713
- Engine Glacier 1, 32-bit, D3D9 + DirectInput 8, image base 0x400000, no relocation seen. Packed on disk (PECompact 2).
- Build string: blood-build3-20060601-26089 at 0x7552C0.

## Observed
- The start-up wrapper loads Steam's own steam.dll by search path. Started directly: "Failed to find Steam". With the Steam folder
  first on PATH (`tools/launch_trace.py`) the copy boots; Steam's own ownership check still runs. SteamAppId alone does not help.
- Unpacked image: out/dump/image_running.bin (offset + 0x400000 = address). 1344 RTTI type names.
- vtables: ZHitman3 0x78FE8C (written at 0x600546, 0x602CAA), ZPlayer 0x7760E4, ZHM3GameData 0x7A7B4C, ZSysInputWintel 0x75E75C,
  ZRenderWintelD3D 0x7628EC, ZRenderEntryCameraD3D 0x76509C, ZCAMERA 0x768A44, ZHM3CameraClass 0x78CF5C,
  ZHM3CameraEventCameraClass 0x78DD24, ZHitman3ControlConsole 0x795038, ZHitman3ControlMouse 0x794FAC.
- ViewPortPos/ViewPortSize belong to a UI element that also reads UpgradeSelector/UpgradeInfoOffset, NOT to gameplay cameras.
- MainCamera2..4 are property names in all 13 main missions' PRP files, but the names do not occur in the exe.

## Derived / guesses (to verify)
- ReHitman says GameData+0xA40 and +0xA20 hold the hitman. About 617 and 22 instructions use those offsets; not all need be GameData.
- MainCamera2..4 are probably unused leftovers.
- ZHitman3ControlConsole is probably the gamepad control scheme.

## Contradictions with sources
- ReHitman targets blood-build3-20060616-26123. Its addresses do NOT apply here; use it for structure hints only. It has no licence.

## Dead ends
- Dumping right after the first memory change gives a half-unpacked image with wrong addresses. Wait until code stops changing.

## Stage 1: two views (2026-12-22) - works
Observed, test copy only, mission M01, src/split.cpp as stand-in dinput8.dll (exe not modified):
- DefaultScene=M01\M01_main.gms in HitmanBloodMoney.ini starts a mission without the main menu.
- Frame: ZRenderWintelD3D[44] 0x468AC0 calls ZRenderDrawD3D (renderer+0x2FC) slots 17 begin, 16 draw 0x4B0030(renderer), 18 end.
  Slot 16 can be called twice per frame. It plays a command list; command 0 = set camera (3x4 view, 4x4 projection), 1 = viewport.
- Main camera is ZHM3CameraClass, view 0.0 in the draw object's view list (+0x88 count, +0x8C views; view +0x60 count, +0x64 cameras).
  Overlay/HUD is a separate ZCAMERA (view 2.0). Both are drawn in every pass.
- Camera transform is read through 0x4E5E70 (rot[9], pos[3]). Changing its result in pass 2 moves the view; culling follows. Y is up.
- The game draws into its own surface, not the back buffer, and presents through the swap chain.
- Timing, 1920x1080, same scene, 4 s windows, frame cap 60: two views 59.2 / 60.0 / 59.7 fps, one view 60.0 / 60.0 / 60.0.
  CPU about 3-6 ms per pass. Headroom above 60 not measured. Three and four views not measured.
Limits: each half is the middle crop of a full-size view, so HUD parts near the edges are cut off; pass 2 is only player 1's camera
turned 40 degrees; one mission tried; device reset (alt-tab in full screen, resolution change) not tested.
Mistake to avoid: turning only the camera record (+0x48) does nothing visible; the transform helper is what counts.

## Stage 2: a second 47 (2026-12-22) - he exists and moves on his own
Observed in the test copy, mission M01 only:
- Two ZHitman3 objects run side by side; the engine has four player slots (game data +0xA20..+0xA2C, chosen by the player number at 47+0x408). +0xA40 is "the current 47".
- Recipe (`Spawn()` in split.cpp): copy the whole "Hero" group (ZGROUP slot 100) under its parent, set player number 1, call slots 0x3BC(0) and 0x614 (movement handlers; the scene loader does this in slot 0xC, copies miss it), share the PostFilterAnim tables, group setup (slot 16), start (slot 23), restore +0xA40, link the camera (47+0xB50) AFTER setup.
- Flags: 0x434030(base, set, clear). Copies lose 0x1000 (hidden) and need it back.
- 47 is moved by moving his group. Two 47s in one group fall through the map together.
- Setting the camera link before setup makes the camera follow player 2 (useful for a camera per player).
- Input: 0x44B0D0 reads axes by name (MoveVer, MoveHor, TurnHor, TurnVer, Stick1h/v, Stick2h/v), 0x44B020 reads buttons, 0x44B000 only makes handles. 47's movement code writes to the current 47, so +0xA40 is swapped to player 2 during his update (slot 0x15C = 0x6044B0).
- Run bot1: simulated input moved only player 2, then only player 1, in alternation; 47 s after the spawn without engine errors.
Crash at 0x473530 (fixed as far as tested): shadow passes (0x4B4110) draw a body's attached parts once per shadow on the body; player 1's tie held 1 shadow while the body had 2. `SyncShadows` refreshes the parts first.
- Dead ends for that crash: flag 0x1000, hiding or omitting the copied tie, attachment ids in the copy (its lists are empty), two views (it also happens with one view). A clean run of 10-60 s does not prove a fix: some crashing versions had them.
- Control without a second 47: 72 s, no crash. WHY the tie lags only with two 47s is not known.
- Runs after the fix, no engine errors: syncC (two views, 65 s, standing still), bot1 (two views, 47 s, both walking), botpics (two views with screenshots, 52 s), botsingle (one view, 52 s, 60 fps).
- Unexplained: syncD (one view) stopped logging at 73 s with frames at 218 ms, process still open at 112 s, no engine error. Not seen again in botsingle. Focus was not logged then, so lost focus versus a real freeze is unknown.
Limits: player 2 has no tie; both views use player 1's camera angle; buttons, HUD, guards' reactions, damage and items for player 2 are untested; saving/loading and leaving a mission with a second 47 are untested.
Test note: the intro cutscene takes about 22 s, so runs need about 95 s to be useful.

## Unknown
- Can a second ZHitman3 exist without the engine asserting? (stage 2)

## Stage 2b: own camera, controllers, tie, single menu (2026-12-22)

Guide: Open Blood Money (github.com/RobiasTheTieper/open-blood-money, commit 502fcd8, MIT), read only, copy in the output folder under `out/guide`.
It is a PS2-based decompilation. Names carry over; offsets must be checked against the PC game (cloth fields sit 4 bytes later).
`tools/pcnames.py` collects the PC addresses its notes name (152; 44 of the 46 that can be checked sit in a table of the class they name: observed),
`tools/names47.py` names 47's virtual functions from its headers (slots can be 4 bytes off: derived, check before use).

- **Input.** Everything is read by name: axes 0x44B0D0, buttons 0x44B020. Both hooked; answered per player (`src/pads.h`, XInput). Layout is the original
  console one with bumpers and triggers changed over. Sticks named Stick* are blocked for player 1 on the keyboard, or any pad would drive him.
- **Camera.** 47+0xB50 = ZHM3Camera (0x14C bytes) with eight modes of fixed size at +0x9C..+0xB8. Player 2 has a second copy of their contents, swapped in
  (with +0xA40) around slot 0x6C (0x5DE990) and around his 47's update (slot 0x15C). +0x3C = m_rFollowGeom must name player 2: missed at first, both
  cameras followed player 1. The owner saw it; the test log only had angles. It now logs each camera's distance to its own 47.
- **Menu.** While a menu is open 47's update stops; after 3 frames without one, a single full view is drawn.
- **Tie.** A cloth keeps its state in a data block with room for one wearer (m_iMaxNrVisible = 1), and hangs on bone 4 through ZPhysicsLinkage events on
  'ColiPlanes' and 'Tie_LOD1', which copies lack. Player 2 gets his own block, mapped anchor box and planes, and new linkage events (0x4613F0, slot 0x10C,
  0x4E08D0) with owner and bone name filled in before they start; the neck offset is copied from player 1. Limit: both ties share one drawn mesh (prim 542B).
- **Stuck animations** (reported by the owner, not reproduced). Before this stage both 47s reacted to player 1's buttons: likely cause, not proven.
  Disproved: helpers of player 2 naming player 1 (0 found). Functions called on player 2 outside his turn are nearly all drawing (`outside=1`).

Runs (M01, 1280x720, simulated controllers): cam1 separate turning and walking, one menu; tie4 tie visible on both; mash1 18 random button presses, nobody stuck
(one "walked 0" while the window was in the background); cam2 cameras 340-358 from their own 47 throughout, up to 1238 apart. No engine errors in these.
tie3 crashed: my half-built tie after a failed check, fixed. The game stops drawing while its window is not in front (tie1: frozen at frame 1): affects timings.
Not tested: a real controller, other missions, combat, player 2's inventory/pick-up/action menus (the HUD only serves the current 47 = player 1).

## Stage 3a: after the owner's play session (2026-12-22)
Owner's session: no controller seen, no on-screen display in either half, crash after leaving through a menu, "animations not playing properly", owner shot player 2 dead on purpose.
- **Observed**: state 19 = HM3MC_DEAD, 20 = HM3MC_KILLTARGETLINEUP (guide enum). Player 2 was dead but on his feet for 24 s.
- **Crash (derived)**: the mod kept calling functions of both 47s after the level was unloaded. Now `hSceneChange` (engine slot 0x98, 0x45E320) lets go of everything before the unload and spawns player 2 again in the next level. Tested by asking for a restart (run life1): no crash, player 2 back with his own camera. The owner's exact menu path is not re-tested.
- **Player 2 hurt or killed**: hits, bites and orders reach a 47 through ClassCommand (slot 0x164, 0x600760), which ran with player 1 as the current 47. `hCommand` switches to player 2 first. Tested with the "die" order (run death1): he falls, his own death camera (mode 7) runs, player 1 unaffected. Not tested: real bullets; whether "mission failed" follows (not seen within about 20 s).
- **Display**: it is laid out for the full width and sat in the corners that the split cuts off. `hHud` (ZOSD slot 0xE0, 0x661BB0) moves it in while drawing; health per player (47+0xFA4 of +0xFA8, setter 0x661860), compass per player (0x661140). ZOSD fields = guide + 4. The weapon box is player 1's only; subtitles, menus, map in split view not looked at yet.
- **Controllers**: XInput plus any joystick Windows lists whose layout is known (Switch 2 Pro 057E:2069, PlayStation 054C). Read on a thread; a player takes a pad by pressing a button; a converter's copy of the same pad is ignored. Switch 2 button order: from the Linux hid-switch2 driver as reported by a web search; its up/down direction and right-stick axes are guesses. Not tested with a real press.
- Test settings: `kill=s`, `restart=s`, `restarts=n`.

## After the owner's second session (2026-12-22, log local/session3.log)
Current state, open reports and plans: see HANDOVER.md. Ended without a crash after two restarts and leaving through the menu; saves identical to the backup.
- **Sticks (observed)**: stick right walked left; on the Switch 2 pad R is the right stick's up/down and U its left/right. Both corrected in `pads.h`, built, not run yet.

## Three and four players, first person, vanishing (2026-12-22, evening)
- c3/c4: view 3 was black, then crashed: the camera's draw record is deleted by the clean-up after every pass. Waiting until the last view fixed it.
- First person, wrong turns: (1) the camera's room; (2) a bent upper body per player (`Bend`; committed as the fix, it was not); (3) hidden body parts. My first measure looked for bright sky and
  reported 0 faults in 66 pictures while the shreds were plainly visible. What settled it was hiding one body at a time (run w1): the shreds were player 2's, who stood 600-1900 away.
- With the old fault switched on (x0) his bones reach about 940 from his body, 303 times in 5 s; without it (x1) about 100, never more. Four players: x4 found one more case (menu open), x5 and x15 none.
- dx=3000 puts players outside the level (empty sky): useless as a test. `at=` uses real people's places (guide: ZGameData::actor_vec, +0x008; 71 in M01).
- n1/n0/n4: nobody missing from his own view, with or without his own camera room.
- g0-g7: guards. My first version did nothing because of a flag that never goes back to false (`g_loading`).
- g2-g4, l0, l1: crash in frame 0 because the PC was locked, not because of the guard code (l0 had it switched off).

## Guards, weapon box, menus (2026-12-22, night)
Guide = Open Blood Money; names from there, addresses checked on PC. Fields of the display = guide + 4.
- **Script names**: the table at 0x7F1D20 names 716 PC functions (`tools/scriptnames.py`).
- **Display (ZOSD, game data +0xA4C)**: +0x12 draw it, +0x20 only health, +0x198 map, +0x1C0 pick-up, +0x1D4 drop hint, +0x1E8 action, +0x1FC container; each small menu +0x4B = off.
  Action list entries: 40 bytes from +0x64, +0x18 action, +0x1C object, +0x20 kind.
- **Interface (ZGui, +0xA50)**: update 0x670FC0; +0x4D/+0x4E/+0x4F interface, inventory, map off; +0x50 what is open (1 inventory, 2 pick-up, 4 pause, 8 map, 0x20 briefing, 0x40 action).
- **PC pause menu**: "IngameMenu" only opens it; closing goes through ZW_CANCEL. So Start counts as ZW_CANCEL while it is open (pm1 failed, pm2 works).
- **Map (CIngameMap, table 0x79F8E4)**: slots 0xB8 opened, 0xBC closed, 0x6C each frame. It does not pause the game. A hit closes it: only the victim's now.
- **Map and pause menu in the same instant** left both stuck (mash1). The map is put away first, then the menu opens (coll1). My first fix called 0x6603D0, which is the cheat list.
- **Held buttons** of another player closed a fresh pause menu; they no longer count until released.
- **Binoculars in a test**: `give 266; wait 1; pick 266 3` (M01, one player) raises them, choosing them in the inventory is enough (guide: ControlUseOneAlone, camera mode 9). Their rim is `Frame_01` in the group `Scope_Binoculars` (292 corners): two circles, 149.2 round, 125 beside the middle, cut flat at 136, crest 148 to 151, outside 155. Draft: `out/drafts/binoc_draft.py`.
- **Masks (scopes, binoculars)**: camera event +0xBC. bino2 crashed at 0x4B0267 when it was removed and added within a frame; it now stays in the list and is emptied instead (bino3).
- **Second scope camera ("USECENTER")**: camera event +0xC0, active bit 0x20 at +0x2C, place in the picture at +0x164. Blur: filter set at scope mode +0x7C, strength +0x34,
  set with 0x535340, worked out with message "ForceUpdatePostFilter" (id at 0x99EDAC). snip1: others blurred, with a square. snip2: still blurred, because I read the set from players who never
  aimed; and a square stayed, because I switched the camera on in player 1's own state. snip3: right, one blurred picture at the end. snip4: 106 pictures, none with all four blurred during play.
- **Before a death** the game slows down for everybody and lets the player shoot back (guide: ActivateDeathSequence).
- mash2 (180 s, 4 players, 58 fps): every menu closed again; player 3 died, "Mission failed" followed.
- long1 (300 s, 4 players, `bot=3 grab=1`): RESULT ok. Player 2 was at 0 health from 286 s and dead at 298 s; the run ended at 299 s, so the failure screen was not reached there.
  In mash2 it came: 0 health at 96 s or before, dead at 109 s, one full view for good from 132 s, with menus pausing the game in between.

## The "not checked yet" list (2026-12-22 night to 12-23)
Guide first for everything here; addresses were only looked up to match its names.
- **Disguises**: judged per player. The clothes tracker (game data +0x699C) is one object; each player has his own list (`g_cloth`), swapped into it while his code runs.
- **Bullets**: same steps of 3, 6 and 12 % per hit seen on players 1-4 (run damage).
- **Closets, body containers, search gates**: work per player (er_closet for 1-3, er_body and er_gate for 1-4). Lift: the button is offered to all four; riding not shown. Weapon box: only offered with a gun in the hand (guide: CanUseWeaponStorage).
- **Guards choose on the game's own scale** (guide: Alllevels_Perceptionconverter): threatening = dragging a body, changing clothes, past a gate unsearched, visibly armed, attacking, human shield, picking a lock off limits;
  suspicious = off limits, climbing, picking a lock, in a closet, running or sneaking too long. A guard leaves his man only for somebody worse; a tie stays with the first. 0x2000000 (weapons not allowed) is always set in the suit, so it is not "armed"
  (my old ranking took it for that). Runs g8-g13.
- **Object tables** (guide: ZFixedSizeMemoryManagerBase): +4 step, +8 places, +0xC data, +0x10 short ids. Objects `*(*0x8B90C0 + 0xC)`, step 112; events `*(*0x8B90B8 + 4)`. Negative id = free. Base: +0x3C control, +0x50 parent, +0x5C/+0x5E previous/next, +0x60 object, +0x6C name.
  Group: +0x3C first, +0x40 last.
- **Saving** (`ZEngineDataBase::SaveGame` 0x45E770, slots of ZSavePC table 0x7A188C: 0x44 save, 0x48 load, 0x70 which). Loading makes objects that are not in the mission file anew but empty: an extra player's tie crashed at 0x57FE01 (load3).
  So the others are left out for the moment of saving (`HideOthers`), with everything they own: an item is not in his group, it names its owner at +0x58 (guide: m_rItemOwner); without that 0x464390 (load5). One player alone loads fine (load6).
  After loading they are made again from player 1 and get place, clothes, health, items and bullets back (`GiveBack`, from memory, per slot). load10: all four back, two disguised, three with a gun of their own. If nothing is kept for a slot, they are copies beside player 1.
  Accessories +0xFDC (3 x object, bone), count +0xFF4, bloody +0x1344. CInventory: AddItem 0x5C4C00, RemoveItem 0x5C4F80, RemoveAll 0x5C5400, GiveItem 0x5C4830; ZItemAmmo count +0x84; ZItemWeapon magazine +0x94, chamber +0x98; ForceRHandItem = slot 0x510 of 47.
- **Copy of the colour-filter event**: its tables (+0x8C..+0xA8) are now always taken from player 1. A new event has leftovers there, not zeros, once memory is reused (load9, 0x5355B4).
- **The game keeps a mission's saves only while it is played** (m_bKeepSave); after quitting the slots read "Empty save file" (load1, load2).
- **Test copy has its own user folder** `W\home` (USERPROFILE is set for the game's process only), so tests save there and never into the live profiles.
- **bot=11 keys=...** presses through menus with pad 1: U D L R A B X Y, S start, K back, digit = wait seconds, `*` = until all players are in, `/` = until the level changes. `tools/saveload.sh` has the way from the main menu into mission 1.
- **Things borrowed from a supply** (guide: ZAllocMany, here `HMB_Breath` in mission 2) cannot be copied one by one: 0x4FF147, no extra players at all (lv_M02). Left out of the copy.
- **Other missions**, four players, about a minute each (lv_*): M00, M02, M04, M05, M08-M13 load and play. Fixed on the way:
  - M09: players were put beside the walkway and fell off the map. `Beside()` (gather.h) looks for floor and free way first, else player 1's own spot. Rescue button F9 / both sticks for 1 s (`Gather`): only the function was tested (lv_M09b, rescue=14), not the button itself.
  - M02: the breath supply is too small for four; its check at 0x604A4D is switched off in memory, one of them goes without a cloud. Run again only as lv_M02b, before that change.
  - M13: player 1 lies on the table (state 24) and the others wait until he is up; everybody's stick counts for the bar (lv_M13c). The bots do not shoot back, player 1 dies after 25 s and "Mission failed" follows.
- **Starting weapons**: the game gives them to player 1 only (guide: PostInit2, m_BeginningItems), so players 2-4 were unarmed in M13. `Share()` (saves.h) gives everybody what only player 1 has (lv_M13g: all 18/36, picture checked).
  Two pistols are ONE item, `Custom_Pistol_PICKUP`; the two in the hands are made from it: DualWeaponsEquip 0x604270 (ref, unequip, at once), IsDualWeapon 0x5EBD30, right/left hand weapon = slots 0x4CC/0x4C8. Saving with a pair in the hands uses the same code but was not run.
- **Playing mission 1 to its end** (`bash tools/finish.sh <run>`, end1, end2): targets killed by the test, player 3 takes the plane, cut scene in one picture, statistics ("Silent Assassin", $550,000), then `M01_News`. No crash. NOT seen: anything after the newspaper.
  It says "press Enter"; button A did nothing in 20 tries. The test profile's Profile.pro was not written up to that point.
- **Not explained**: in M13 the white wall and some benches turn black in some views after a while (lv_M13g, shots 9-11). Not known whether the game does that with one player too. M13 runs at 20-43 fps with four views.

## Night of 2026-12-23
Guide first again. Addresses are PC, found by matching the guide's names and constants.
- **From mission to mission** (`bash tools/finish.sh`, end5): mission 1 ended, results, newspaper, profile saved, `saveandcontinue`, briefing, M03 with 4 of 4 players and four views. The newspaper reacts to a controller now (bot=11 key `!` = A every 3 s until the level changes).
- **Launcher** starts the game normally, through its main menu, with the saves folder `W\home`; tests use `W\home_test`, reset from the backup before each run.
- **Statistics per player** (`stats.h`, table 0x9B2538, results row hook in table slot 0x7A4CC4): what changes during a player's turn is his. The results page shows "P1 0 P2 1 P3 1 P4 0 ALL 2" and one rating for all (stat1). Bodies found, witnesses and camera are team-only.
  Shots and hits can happen outside the shooter's turn (later rounds of a burst, bullets in flight): `hRound` (0x62DDE0) and `hHit` (0x63CE60) credit the owner of the gun. Kept with saves (save9: test numbers 1-4 and 10-40 came back).
- **Players 2-4 did no damage with about half their hits.** `About()` was skipped when the current 47 was already right, but during a player's own turn only `+0xA40` is his, not the scripts' `..._savedHitman`. The script `Alllevels_Basefunc_on_actordamage` ignores 90 % of damage from anybody else.
  Now both are compared. hunt12: 31 hits, none without effect; one player alone: 18, none (solo33). This also concerns everything else guards are told during the turns of players 2-4.
- **Whom does a guard take?** (staged with bot=13, ai1-ai5) Two equally bad: the nearer one; order does not matter; he does not waver. An attacker beats somebody only armed. If his man disappears he chases him and leaves the others alone, even a trespasser. One shoots, three behave: all 113 guard lines name the shooter, only he is hurt.
- **Players can hurt each other** (duel1, about 2-5 % per MP5 bullet), and stray guard bullets hit bystanding players. Left as it is; the owner decides.
- **SDL 3** (`sdl.h`): used if the official `SDL3.dll` lies beside the mod (libsdl-org release 3.4.22, win32-x86, zlib licence, sha256 of the zip e6b549ab...), else the old XInput and winmm way. A pad that is unplugged and comes back keeps its player; after half a second without a pad he can take another free one (that is when he is told so).
  **28 December, controllers again.** A pad is recognised by serial number and place together (`SdlMark`; a DualSense says "1.0" as its
  number); only the very same one gets its player back by itself, any other needs a press. A free pad that is pressed within 80 ms of a
  player's own is a copy of it (Steam's), not only right after it was given out; so a free one waits 60 ms. One player: whichever pad he
  takes up. `sdltest=6` (four of one make, two asleep and back in the other order, a late copy), `sdltest=7` (one player, two pads: c7).
  sdl1: DualSense found by SDL; pretend pads (`sdltest=1`) unplugged and back. The Switch 2 Pro is not known to SDL 3.4.22 here and still goes the old way.
- **Camera matrix**: the ROWS are the camera's axes: 0 = along the view, 1 = up, 2 = right. A body looks along its first row, backwards.
- **Collision masks** (guide ECollisionMask): background 2, shot 4, sight 0x20, hero 0x40, camera 0x80, NPC 0x100.
- **More test settings**: `bot=12` everybody hunts (`hunters=` bits, `rounds=`, `apart=`, `duel=player`), `bot=13` staged guard test (`d1..d4=` distances, `flee=` who, `fleeat=` s, `fleeto=` distance, `looksbad= from= how=1 attacks/2 armed/3 off limits until=`, `looksbad2=...`), `gun=` player 1's gun, `sdl=0`, `sdltest=1`, `differ=1`.
- **Slow runs** (2-3 fps) that night were another program using the graphics card, not the mod: a bot=2 control run was as slow.

## Later that night: hearing, places that watch 47, conversations, black walls
- **Hearing** (`ears.h`, `ears=1`). The game hears from one camera (guide ZDllSound::RenderFrame), so everybody heard what is around player 1. In GetAudiable (0x4C58B0) a sound that is clearly nearer to another player is now
  played as it would be for him: same distance and direction from player 1's camera. Player 1's own hearing is unchanged; for the others walls do not muffle. ears1-ears4: moved sounds are really played. How it *sounds* has not been judged by a person. `earslog=1`, `mute=1`.
- **Places that watch "Hitman"** (`zones.h`, `zones=1`, `slot0=1`): security zones, metal detectors, "is inside" boxes and rooms, swinging doors, the crowd, security cameras. They looked only at player 1 or whoever was current. Addresses in the file.
  tour12: 33 zones, trigger zones and the metal detector notice player 4. Not tried: what a guard does when an *armed* player 2-4 sets off the detector.
- **Conversations** (`talk.h`, `talk=1`; guide ZHM3DialogControl). Started by player 4 they locked player 4 but filmed and unlocked player 1, and left black bars in every view (oval4, M12 Oval Office; engine check 52705e: unlocked once too often, after which the next lock would never end).
  Now the whole conversation is his, the bars are only in his view (camera type +0x1C and viewport +0x164 are kept per player), and a surplus unlock is ignored. talk1, talk4: ok. Strangling from the roof of a lift got the same treatment but has **not** been seen in a run.
  `AsPlayer(i, f)` is the complete "do this as player i": camera, menus, current 47, scripts' name, slot 0, and everything back afterwards.
- **Black walls after shots (M13): the mod's own fault, fixed** (`keeplight=1`). Each draw entry has a mark "work out the lights again" (entry +0x30, bits 0x10 and 0x20). After view 1 the mod put the old flags back, which dropped that mark for things only visible in other views; they stayed without light.
  Black pictures before: 8-14 views per run (blkb-blkg). After: 0 and 1 of 136 (blkk1, blkk2); the 1 is black suits close to the camera. Count them with `python tools/black.py <run>`.
  Refuted on the way: the limit of 12 lights per object (at most 11 were used, dark4), the shadow pictures, `sync`.
- **Speed on M13 with four views**: 33 to about 40 fps by leaving out the shadows of bodies on themselves (`selfshadow=2`: only with 3-4 views, once it has been below 50 fps for two seconds, until the next level; 1 always draws them, 0 never).
- **Players far apart**: 4000 to 11000 units, M02 and M05: everybody in sight is drawn (far4, far5) and 60 fps (sp1, sp2). `farcheck=1` slows the game down, do not measure speed with it.
  `Blocked(from, dx, dy, dz, ...)` takes a **direction**, not a target point; the first version of the check got that wrong and counted nobody.
- **Light switch**: the game never offers it as something to use, not even to one player (ls1), so there is nothing to do. M05 has no lift the errand bot can find (lf1).
- **Lifts** (guide elevator.cpp) ask for the one Hitman only to shake his controller, and for who called; nothing to change.
- **More test settings**: `bot=14` puts player `tour=` into every zone in turn (`stay=` ms, `tourfrom=`, `tourname=` text in the name), `lightlog=1`, `shadowlog=1`, `relight=1..3`, `poke=ADDR:value,...` (writes into the game's own debug switches).
- **`tools/all.sh <name> <seconds> ["M00 M02 ..."] [settings]`** plays every mission in turn with four random players. Its first long run did nothing at all: it handed its own first two words on as settings. A run without a RESULT line has not run.

## Early morning: every mission with random buttons, frozen rooms, small leftovers (2026-12-23)
- **Long run** `mash` (the 12 missions besides M01, 4 players, random buttons, 75 s each): no crash, saves unchanged, average 49-59 fps, lowest 31 (M02), M13 52. It found two things: M00 needs its first text box confirmed (only the test bot did not do that), and M13:
- **Players 2-4 vanished outside the room they appeared in, and were hardly ever hit there: the mod's own fault, fixed** (`moved=1`). Copying player 1's group also copies the mark "is in the list of moved objects" (0x20000000 at base +0x3C) if he is just moving.
  The copy is not in that list (0x7F4AA8: refs from +4, count +0x204), so the engine (guide ZEngineGeomControl::GeomMoved) never noticed that he moves: rooms, lights, place for hits and security zone stayed as at the start.
  M06, M10, M11 and M13 were affected, the others only when player 1 moved at that moment. The mark is now removed unless the part really is in the list (removing it always gave the engine check 460c8c).
  sweep4: missing at 14 of 30 places. sweep7: at none. Hits in M13 on players 1-4 before (mash_M13): 21 / 2 / 2 / 0, the last on players 2-4 after 28 of 75 s. After (m13f): 15 / 2 / 21 / 16. Random play, one run each: a strong hint, no proof.
- **Search gates** (guide ZFriskBox): "searched, may pass" is noted per suit, and all players share the suit object. Players 2-4 now have their own notes (`g_may`), and a guard who is too busy to search no longer blocks the gate for good. gate2: refusals are per player. "Searched and let through" was not seen.
- **M13**: the level script tells every guard every few seconds to fight player 1 by name; each now fights the player he deals with. The order itself was not seen in the test runs; the spread of the hits (above) is what was observed.
- **Scripts of things** (checkpoint, radio, cameras) go on in the name of whoever set them off (m12t: all by player 4). **M12 metal detector**: player 4 unarmed: nothing (met2); armed: the guards go for player 4 (met3).
- **Things to combine** (+0x1058) are copied to players 2-4. No mission tried had any (0 in M01, M04, M13).
- **M11 blades, M10 exit with the diamonds**: written after the guide, missions load and play, the scenes themselves were **not** reached by the bot.
- **Event picture** (`pip=1`; guide ZHM3CameraEventCameraClass, SetViewPort 0x5E7B00): it is in every player's own view; with two views it moves into the visible half. pip4, pip2; speed unchanged.
- **Thrown knives** belong to the thrower (knife1). The crash at 435acb when a Bowie or throwing knife kills somebody in M01 also happens to one player alone (kn40, kn200): those knives do not exist in that mission, `give=3` conjures them up. Same with `gun=3` (pistol pair) in M01: dp1.
- **Weapon crate** (box2): all four put their gun in, and are offered what others put in. It is only offered with a gun in the right hand (guide CanUseWeaponStorage). The two engine checks 64ae6b/64afb9 also come with one player (box1).
- **Human shield**: all four, hold and let go (shield2, shield5). **Closet**: player 4 (closet4). **Rescue button**: both sticks of player 3 bring player 4 back from under the map (stick1).
- **Saving with a two-handed gun in the hands** (pair1): place, clothes, gun in hand, 20 of 20 things. With the pistol pair: not testable here (M13 does not allow saving, see above for M01).
- **Nothing else missing on players 2-4** (`gaps=1`: fields filled for player 1, empty for the copy): only running values.
- **Death to "Mission failed"**: 27 s with one player (die1), 32 s with four (die4). The game's own pace: last stand, fall, 7 s more, all in slow motion.
- **Memory**: ten restarts with four players, 1159 to 1149 MB left (mem4). **SDL** costs no speed (spda0-spdd0).
- **Launcher** started for real: asks, boots to the profile screen with the owner's two profiles, sees the DualSense and the Switch 2 Pro. Its time limit was 4 hours, now 24.
- **More test settings**: `sweep=ms gx= gz= gsx= gsz= gnx= gnz= gy=` everybody on a grid of places, who is missing; `shield=1` (bot=10, give=1); `gun= gun2= gun3= gun4=` item type per player; `give=3 throw=1` things to throw; `draw=s` players 2-4 draw; `sticks=s sticksof=player`; `piptest=s pipof= piptype=`; `gaps=1`; `first=player` for errands.

## The untested list (2026-12-23)
Tested with `bot=15` (`tools/play.sh`), as a rule with player 3 or 4, and compared with a one-player run where something looked wrong.
- **How long guards hunt: the game's own rule** (guide: Alllevels_Human HuntTargetState and StandDownState, DifficultySettings.xml). Out of sight a guard knows for 5 s where 47 is, longer within 1000 units in the same clothes; then he searches hiding places nearby;
  then he is on alert for 20/30/45/60 s (Rookie to Professional); then EnterIdle sets his alarm to neutral. The mod keeps him on his player until that happens (`Guard.mad`, tension at actor +0x92C). gate5 before: he lost player 3 and shot innocent player 1. gate8 after: player 1 unharmed.
- **Search gates** (guide ZFriskBox). In his suit 47 is searched and let through at M02 ElevatorFriskBox (seen: s2, gate14, gate15). By the gates' own judgement (step `judge`, no guard involved) the same holds for one gate each in M08 and M12 and four in M11; "something is missing with these clothes" at M08 Stair/DoorGuardBox, M09 mansion, M10 VIP; forbidden elsewhere.
  One is searched, the others wait and are searched after him (gate15). While a guard searches he does not turn to somebody equally bad. M05, M09 and M10 refuse alike with one and with four players.
- **Trespassing by two at once**: each guard takes the worse one, if equal the nearer one. Only one guard per level warns, up to three times over about 30 s (tres1).
- **Lift**: all four ride together (lift3); strangling from the roof (roof9) with the camera only in his view.
- **M10 way out** (exit3): offered to player 2 and 4 only while they stood there, taken by player 4 while player 3 had the case; mission ended.
- **M11.** Eve fights with swords only if 47 comes to the VIP room in the CIA agent's clothes (`HM3AS_GuestMale_01_CIA`) and stays; otherwise she shoots. eve3: works for player 3. eve4: with player 4 beside him in his suit she held the agent's conversation with player 4.
  Now whoever talks to a player finishes that first unless somebody becomes dangerous (`Guard.talks`), and Eve talks to the one dressed as the agent (`TalkWith` in talk.h; eve5). Her blow takes 55-75 health; one player dies as fast (eve6).
  Bartender: challenge, walk, conversation, scene, duel, all for player 3 (duel12, duel14). Guards who come in through the door: the same with one player (duel15); it is because the bot is dropped into a forbidden room. Knife woman: flirts, locks the door, kills player 3 in her scene (angel1).
- **Display in the 2x2 grid** was too small to read; it is drawn at 160 % there (`hud=`).
- **Test traps**: 0x5A0D50 moves people only, with a thing it crashes (use `take`); names also match placeholders that are not awake (use `NAME$`); a player dropped inside a gate or a forbidden room gets shot in the original too.
- **Not done**: saving with two pistols in the hands.

## Audit: taken from the game, or made up? (2026-12-23)
Asked for by the owner. Read: the guard, zone, talk, hearing, light, statistics, controller and placing code against the guide; the points marked PC also in the unpacked PC program. Nothing in the mod was changed.

**From the game, checked**
- What counts as suspicious or threatening (flags in `Bad`), guide. The suspicion bar: 0.998, +-0.5, colours at 50 and 75, guide and PC 0x65F8D0.
- Alarm levels 0 / 30 / 60 / 100, guide SetTension, PC 0x6369D0. Above 10 the guide's code stops the calming down, so our "10 or less = calm" is the game's own line.
- 5 s and 20/30/45/60 s: difficultysettings.xml of the PC game.
- Two-handed weapons seen up to 3000; the fibre wire only when tightened, PC 0x632050.
- Statistics: every counter in `COUNTER` is the right field of the guide's sStatStruct; total kills are added up as in ZMissionBreakDown.
- Death to "Mission failed": seen for each player number (mash_M13, grab6, mash2, aud4). aud4: 22 s.

**Differs from the game** (`Armed`, `Bad`; used only to compare players, the game's own check still runs for the player a guard deals with)
- One-handed weapon: the game takes 500 x SmallWeaponVisibleMultiplier: guards, targets, police 1.0/1.0/2.0/2.5, civilians 0.4/0.8/1.2/1.6 (Rookie to Professional). Hideable weapons at most 500. We: always 500. PC 0x632050; settings through 0x69D000, +0x68 civilians, +0x6C guards.
- The left hand counts too (PC 0x6321EA). We look at the right hand only.
- Lockpicking is noticed within 3000, by civilians 800 (PC 0x6322D0). We: at any distance.
- Civilians do not mind trespassing or climbing (guide, PERCEPTION_FLAG_CIVILIAN_PERCEPTION). We: everybody does.
- The bar is held at 60 at most while the game says so (m_bClampTension, set by the fight controller). We ignore that.
- Several listeners: the guide's RenderFrameMulti takes the nearest camera within a sound's reach. We measure from the bodies, with factors of our own (0.85, 0.6, reach x 1.5).

**Made up, because the game has one player only**
- Two equally bad players: the nearer one in the first 0.5 s, after that only if he is nearer than 60 %, at most every 3 s; looked at every 250 ms. An attack counts 5.
- A conversation may pause 4 s; M13 "fight Hitman": 10 s and 60 %; things keep who set them off for 8 s; who a talker means: 600 units; Eve: 1000 units and "_CIA" in the clothes' name.
- A kill belongs to whoever hurt the victim last. Display 160 %. Shadows on oneself off above 20.5 ms for 2 s. Stick dead zone 0.24, run above 0.85, places beside player 1.

**My mistakes found on the way**
- Alllevels_Perceptionconverter_ComputePerceptionPriority is NOT a choice of target. It sets how often a person's script gets its turn (SF.SetPriority). The game has no rule for choosing between two players.
- "Statistics of every player" was more than was seen: covers blown never counted for anybody, close combat and accidents for one player each.
- Six claims in HANDOVER section 4 named no run; five do now, the launcher was tried by hand.

**Never tested**: any other difficulty than the test profile's.

## Additions: guard rules corrected, saving partners, own inventory, options page (2026-12-23)
Decided by the owner after the audit: fix the differences, then a warning guard per player, guards who share out the players, and five additions, to be switched on and off in the game's own options menu.

**The audit's differences are gone** (`Armed`, `Bad`, bar limit, nearest listener now follow the game). **Correction to the audit:** pistols, the Desert Eagle too, are "hideable" and are noticed from at most 500 (5 m) on every difficulty. The 1000 and 1250 of the two higher ones are only for one-handed weapons that cannot be hidden. Civilians: 200 on Rookie, 400 on Normal, at most 500 for hideable ones.
Tests run on **Rookie** unless `diff=` is given.

| Option (`options.h`) | What it does | Runs |
|---|---|---|
| `warn` | a warning guard for every player instead of one in the whole level | warn0-warn4 |
| `share` | guards do not all go for the same player | split1-split3 |
| `slowmo` (off) | the game's slow motion for everybody when one player is dying | dy1-dy9 |
| `revive` | a dying player has 20 s; a partner saves him by pressing the action button beside him and staying 3 s (30 % health) | dy1-dy9, look5 |
| `owninv` | inventory as a list in the player's own part of the screen, the game runs on; off = the game's own over the whole screen | inv1-inv6, look3-look5, case4 |

20 s, 3 s, 150 units and 30 % are ours; the game has no such rule. The options are kept in `options.ini` beside the dll; test runs (`bot=`) use `options_test.ini`, deleted at the start unless `keepopt=1`; a key in `splitscreen.ini` forces a value.

**Options page** (`menu.h`; menu1-menu6). The game builds its menus from text. `hParse` sits on the call at 0x562D57 to the reader (0x4307D0) and puts an entry and a page into that text, in the main menu and in the pause menu; no file changes. Words: text table slot 0. Values: options interface, table 0x7A67F4 slots 0 and 1. "Back" keeps a change, "Cancel" puts it back: the game's own pages do the same.

**Lettering of the game** (`overlay.h`). Fonts "Header", "Menu", "Text" are found by SetupResourceGroups (0x5647E0, called at 0x565F64) and kept at +0x20 of the resource manager. They are ZKerningFont (0x77EBA4), not ZTTFONT. Letter: slot 0x238 (0x14 bytes: letter, texture number, corners in 1/128, size, start, step), spacing: slot 0x244. Texture: render object 0x8ABA30, +0x14, slot 1, D3D texture at +0x2C.
The list is drawn with the measures and colours of the game's inventory window (org2, look1-look5).

**Seen on the way**
- Players 2-4 get everything player 1 starts with, ammunition and weapon upgrades too: silencer and laser (pair11), and the rifle in its case (case2-case4: both players unpack it, 6 of 6 rounds).
- A custom weapon only has its model when it was chosen in the menu: "Start mission" announces it (0x6782E0). Given in the quick start it crashes when drawn (430eb4). So test custom weapons through the main menu: `pack=` type, key `P` in `keys=`, `packmask=` upgrades. This also explains the old crash with the pistol pair in M01 (dp1).
- The regular pair of Silverballers, taken along from the menu, works for both of two players: draw, shoot, reload (pair9, pair10).
- New bot steps: `inv N s [all]`, `pick TYPE s`, `give TYPE rounds` (top of `src/test/play.h`).

**Not tried:** keyboard and mouse with the own list; saving with the pair in hand; packing the rifle again.

**Round through all missions with the finished state** (reg_M00-reg_M13, reg2_M08, reg2_p1; four random players 30 s each, one player in M01): no crash, saves unchanged, lowest 35-49 fps.
In M03, M08 and M09 the check first said `STUCK`: the bot had the briefing or the map open. It no longer counts while the game is stopped.

## The owner's first session with four players (23 December 2026) and what came of it

Log: `local/session 2026-12-23 14.12 (own play).log` (not in the repo). M03, about ten minutes. Labels as in HANDOVER.md.

**Characters froze or fell seconds later** (my fault, observed and measured). `ValsLine()`, a leftover test line, read the ini file after every character's turn; the scheduler then ran out of time and most of them had to wait. Longest wait for a turn 20156 ms (fall_old), now 922 ms (fall_new); one player in the original: 1625 ms (fall_one). `check.py` fails above 4000 ms or a usual wait above 1000 ms. Test runs now have the sound engine on (mute), because the owner plays with it.

**Holding to throw did not build up strength; 90 bullets in a Silverballer** (observed). The upgrades of player 1's weapon were applied once per player (`upgrades.h`, `upgradesonce=0` = old).

**Music stopped** (derived from the log and mus4). A mission's alarm piece lasts 2:41 in M03 and is played once; with four players the alarm lasts far longer. `MusicAgain()` starts the list again while the tension is still above 90 (`alarmloop=0` = old).

**A 47 is invisible in the others' views while he looks at the map in first person** (observed, fpmap-fpmap8). With the map open the game's camera record takes over a move one view late, so the question "is the camera inside this body?" was asked from the previous view. `CamRecord()` (`camrecord=0` = old).

**First person changes the lighting for the others** (observed, fpl1-fpl7). Entering first person makes a new drawing record; all its parts get layer 0x10 (0x476B70). The light that casts shadows on the body itself is only added to parts of layer 1, so the others saw him without it: head 173/120/79 -> 106/61/31. `PartLayers()` gives the parts back their usual layer (0x89) in the others' views; now 173/120/79 throughout (`partlayer=0` = old).
Refuted: lights worked out in the wrong view (`relight=1` changes nothing); the list of finished shadows (+0x587A0) kept over from his own view (it is emptied in every view).
The shadows on oneself also brighten a body a little (heads 173 instead of 151). `selfshadow=2` switches them off when it is slow: everybody gets a little darker at that moment. That is what the later drop for all four in fpmap was.

**Speed** (all measured in M03, four players, 1920x1080, a shootout).
- How: `prof=1` (a second thread notes what the main thread is doing), `prof.py` now also names the innermost function. `ab=16` switches between the old and the new way every second *within one fight* and says the average of both (`compare` lines); two separate fights differ too much (35-60 fps with the same build).
- People have their own cleaner, 0x4783C0 (`ZRenderEntryBonesD3D`). `hCleanup` called it after every view; whoever was not in sight there lost his models and got them again in the next view: 160-260 a frame. Now only the parts that are not about detail levels are done per view (`keeppeople=0` = old).
- Mark 0x400 of a drawing record ("holes or wounds changed, build them again": 0x477780, 0x477BD0) was put back before every further view (`keepholes=0` = old).
- New models are copied into one 12 MB buffer (and one of 4 MB for corners), and the game locks all of it every time. DXVK copies what was locked: 26 % of the drawing time. `vbuf.h` locks only the piece. Windows' own Direct3D gets slower from that (26 -> 23 fps: each lock costs about 25 microseconds), so it is only done with DXVK.
- `Readable()` asked Windows for every key of every player (3 %); a yes now holds for the rest of the frame.

| one and the same fight | old | new |
|---|---|---|
| with DXVK (ab_dx) | 34 fps | 52 fps |
| Windows' own Direct3D, without the pieces (ab_na2) | 41 fps | 46 fps |

**DXVK** 3.2.1 (github.com/doitsujin/dxvk, checksum of the release page compared) lies as `W\game\d3d9.dll` in the test copy only; the owner agreed. Without anything else changed: 26-29 -> 35-44 fps in fights, nothing in quiet scenes. Menus, saving, loading and level change look and work as before (dx_save); 230 MB less free address space (about 900 MB left). To go back: delete or rename that file. It is not in the repo.

**Round through all missions with this build and DXVK** (rg1_*, four random players, 44 s each): all twelve run, lowest 45.9 fps (M06). Two reports were the check's own: M03 counted the pause menu as waiting (`check.py` now leaves pauses out), M12 said STUCK after three tries in 17 s; repeated for 47 s of play (ms2_M12) player 1 walked on nine of ten tries.

**Lines from the heads: still open.** In the owner's picture only the four 47s have the line, all from the same point in the same direction, nobody else. Derived, not proven: one damaged point in the template all 47s are built from. Never seen in a test run. `mesh.h` is meant to watch that template (`meshwatch=1`, `meshlog=1`), but it does not find it yet (`MeshTake` returns early, reason not looked into); it is off.

## 23 December, evening: contracts race, everybody at the exit, sounds of places, detail levels

**Contracts race** (`contracts.h` and the files after it in `split.cpp`, rules in CONTRACTS.md). Observed, all in M01 unless noted:
- Gun (ct2), shot to the head (ct10: three points in a row, winner's banner, new race), fiber wire (ct7), knife in hand (ct8), thrown (ct12, ct13: the level's own hammer and kitchen knife, by players 2 and 3), accident (ct11: the game's own mark set by the script, not a real accident).
- Wrong way = no point (rc1_M02: a gun where a knife was wanted). A player who goes down is back after five seconds with full health (rc1_M02, ct2).
- The map starts again between two rounds with all four players (ct1, ct2, ct11). The mission's own targets are drawn (ct11: DonChileanSon in M01; rc1_M02: PornBoss).
- **Crash with thrown knives** at 435acb (kn40, kn200, knife1, ct9): when a thrown knife kills, it stays in the body, and the game asks its template for the first part to see how it is turned (guide: knifethrower.cpp, `m_pGroupFirst`, `GetMat`). A knife whose model is not in the mission has no parts. `hKnifeMat` answers "not turned"; one harmless engine check at 64afb9 is left (its size is asked for). It can only happen with the test setting `give=3`.
- So a tool is only handed out if its template has parts in this mission (`HasModel`). Blades with a model: M01 kitchen knife, hammer, extinguisher; M02 kitchen knife, nail file. If a mission has none of ours, another way is drawn.
- With `samemap=1` a dead target of an earlier round was taken for one of the mission's own; fixed (`g_c.last`).

**Everybody at the exit** (`exits.h`, option `together`, off at first). All missions call the way out "Escape" (action type 6); M10 adds it to 47 himself, same name. ex2 (M01): player 3 alone is refused, everybody is told who is missing; with all four within 10 m the mission's own ending plays.

**Sounds of places** (`ambient.h`). Three kinds ask for one listener: indoors/outdoors (0x5AA5A0), areas (0x5469A0), lines (0x545650). **Every new 47 makes himself the listener** (guide: `ZGameData::SetPlayer`, called for index 0), so since the third stage it was the last one made, player 4, and not player 1. `ManyListen` puts it back and logs it. `ambientlog=1` counts who asks.

**Music** runs its update as the player whose place counts, because missions ask for the clothes and the case of "the" 47 there (M02, M04, M05, M06, M09, M10, M12). Player 1 only, left as it is: dancing after 30 s without moving (M06), dance (M09), music on top of the lift (M10).

**Settings were read from the disk in every frame**: `arm`, `give`, `differ` (test helpers, also in a normal game) and the time limit of the race. `Ini` now remembers every answer.

**Detail levels** (`lod.h`). The game's own table by distance (guide: `SetLOD`), PC 0x4767EC (things) and 0x478BF9 (people), render object +0x10 and +0x110. In the 2x2 grid it is read at twice the distance, because everything is half as large. The finest level keeps its range, a zoomed view keeps the usual table. `lod=0` old, 1 people, 2 things, 3 both; `ab=32` compares.

**More settings for tests** (all in splitscreen.ini through the run scripts):
`contracts, samemap, racepoints` or `points, way` (one digit, or one per round: 367), `contracttime` seconds, `racewho=a,b` parts of names for the first rounds, `racestory` percent, `contractlist=1`, `together=1`, `ambient=0`, `ambientlog=1`, `dumpmenu=1` (the menus' texts as files), `aim=` height the hunting bot aims at (125 chest, 168 head), `gun=`..`gun4=` item numbers,
`turnms, turnlog, vals=2, prof/proffrom/profsec, alarmloop, musicleft, musicall, soundclock, tenselog, hidelog, camrecord, partlayer, selflog, askonce, keeppeople, keepholes, vbuf, rangelock, locklog, ab/abms, meshwatch/meshtest, survey, upgradesonce, lod`. `NOBUILD=1` in front of a run script uses the finished build, so the source can be worked on meanwhile.
New script steps (`bot=15`): `race N`, `behind NAME distance`, `mishap NAME`, `press rt 1.5 0.4` (walking meanwhile), `@target` as a name.
**The game does not start without Steam** ("Problem starting up Steam", exit after 0.4 s).

## 23 December, night: finishing the open tests (step 1 of PLAN.md)

**Contracts.** Observed in M01:
- Poison syringe (ct19, player 1): works, point for the right player. Conditions (guide: `ZHitman3::CanSyringe`, zhitman3weaponscontrol.cpp): the camera has to point at the victim, he is the nearest one within reach in front, looks away (more than 90 degrees), and the last attack is over a second ago. So a script needs `behind @target 60 0.1; turn @target; press rt 0.4`.
- A syringe kills with the damage type of the wire (guide: `SendDamageCommand`, STRANGULATE). `WayMet` now tells them apart by the weapon.
- Remote bomb (ct19, ct20): put down with **drop** (Y), not with the trigger; then the detonator within 2500 units (5000 with the upgrade) and the trigger; a few seconds later it explodes. **A real fault came out: the bomb of player 2 was player 1's**, for the race, the statistics and everything that asks who "the" 47 is, because a bomb explodes in its own turn. `bombs.h`: every 47 has a list of his bombs (+0x12B8 number, +0x12BC three of them); the bomb's turn (0x650B00) and orders (0x650000) run as the one who has it in his list.
- An explosion names the bomb itself as the owner of the weapon, so `ContractHit` asks `BombOf`.

**Checks that were wrong, not the game:**
- "GONE" while a player falls (rc1_M03: the hunting bot had put player 4 below the floor, he fell for 11 s). Left out in state 7.
- "Characters wait 13 to 20 s" (rc1_M03, rc1_M06): the old measurement followed remembered scripts, whose memory had been used again. It now walks the game's 16 real queues (`turns.h`). M03 with everybody shooting, four players (turn8): longest 969 ms, usually 250 (one player on the original turn time: 1625 and 297). 20 people shot, they fall 31 ms after the last hit (middle), 47 at most.
- "WRONG TARGET" and "TEMPLATE CHANGED" in fin5: the cut scene at the end has no players' cameras; the last piece of the template table has no known end, so what changes behind it belongs to something else.
- The hunting bot stood empty-handed after a restart (rst1), because the test gave the weapons only once. Now after every start of a level.

**Who can be drawn.** Observed in M10: Scientist, Sheik, their guards and Kemal wait at 0 -600 0 until the story brings them in (the owner: "He arrives later on in the map"). They are fastened to something (base flag 0x200000). `NotHere` leaves out everybody who is hidden, inactive, not drawn or fastened; they can be drawn once they have arrived (m10c). A target who leaves the map is replaced after 3 s if nobody is within 10 m.

**Results, end of step 1** (4 players unless noted):

| Run | What | Result |
|---|---|---|
| rc1_M02 to rc1_M12 | race in every mission | no crash, 41 to 57 frames per second on average |
| fin5 | end of mission 1 with DXVK, results page, newspaper, mission 3 | whole chain works, figures of all four on the results page |
| one, two | 1 and 2 players with DXVK, M04 | 59.8 and 59 frames per second |
| rst1, rst2 | the map starts again after a point | all four back, memory stays at about 906 MB free |
| optp, optm2 | options page in the pause menu and the main menu | rows line up, the slider works, the race starts when it is switched on in a mission |
| ct19 to ct22 | syringe, bomb | point for the right player |

Not proven: a point for a **pushed** target. In acc3 the armed target was disarmed instead (the game's own move against somebody with a gun), in acc4 a gang member whose post that railing is came between them. One start of the game (first turn8) ended without a log and without a Windows error report; the same run worked afterwards. Cause unknown.

**Groundwork for step 2** (read in the menus' text and the guide, nothing built yet). The game's menus already have what the three pages need:
- `SliderText`: a slider with a word for every step (`ToggleTextItem`), for example player number, colour, controller. `ToggleTextSimple`: No/Yes. `HM3ToggleOption`: switches in place.
- `Slider ... Option="MouseSensitivity" Text="Options/TurnSpeed"`, `Option="Vibration"`, `Option="AutoAim"`: rows of the console versions, hidden on the PC by `<Platform>`. Their words are in the text table.
- `GUIList ... Interface="ButtonConfigurationList"` with `NewButton` ("press a new button"): the page for the keys, a pattern for the controller's buttons.

## 23 December, night: three pages in the Options menu, names, installing (step 2 of PLAN.md)

**How the pages are made** (`options.h`, `menu.h`, `names.h`). `hParse` adds windows to the game's own menu text while it is read (menus 3/8 pause, 4/9 main menu), built from the same rows the game uses: `HM3ToggleOption` boxes, `SliderText` sliders. One list (`OPTION[]`) holds page, key, text, default and words; `options.ini` beside the DLL keeps what was chosen. A `splitscreen.ini` overrules it (tests), and tests write to `options_test.ini`.

**What the PC program taught us**
- A menu has only 12 pictures for ticks (observed: the 13th ticked box crashed at 0x564F13; the lookup 0x564EC0 returns nothing, its only caller asked for the size of nothing). `hPicture` copes with that, our boxes do without the "Disabled" picture, and long pages have sub-pages ("Names and colours", "Allowed ways to kill").
- A row is written once when the page opens (0x562550, row +0x94 name of the text). `NameShown` writes it again after a name was typed.
- 47 gets a hit as message +0xF68 of his own object ("ProjectileHit"; 0x600760): place, shot, weapon, owner. An explosion names the bomb. That is where friendly fire is switched off.

**A serious fault that no test could show:** without a settings file players 2-4 never appeared. `spawn` was read in two places with two defaults (60 and 0), and every test sets it. An installed copy has no settings file. Found by `bare`, a run without any test setting. Now one function (`SpawnAfter`). **Lesson: always make one run the way a player starts it.**

| Run | What | Result |
|---|---|---|
| bare | mission 4 without any setting | four views, names over the heads, defaults right |
| cp4, cp5 | every page, main menu and pause menu | open, all ticks there, the row shows the new name |
| np2 | 2 players, 4 chosen in the menu, restart | 4 of 4 players in the level |
| ff1, ff0 | player 2 shoots at player 1 | on: 100 to 62 health in 9 s. Off: "player 2 hit player 1: does not count"; the 18 he lost came from guards (named in the log) |
| cway | race with only wire and bomb allowed | five rounds, only these two were drawn |
| coff2 | race switched off in a mission | map starts again, all four back |
| nam1 | name typed with the stick | works; not tried with a keyboard |

**Installing** (`install/`, `tools/package.sh`): two .bat files with the PowerShell script inside, tried on a made-up game folder in six cases (install, update, remove, remove with one changed file, not installed, somebody else's SDL3.dll, another version of the game). **Not run on the owner's real game**, that is the owner's to do. DXVK 3.2.1 needs a driver with Vulkan 1.4 (its release notes for 3.0 and its wiki page "Driver support"; the read-me said 1.3 at first, which was a guess). Its d3d9.dll is the official file.

**Test runs and a busy PC:** the game needs 30 s to start, or 60 when the PC works on something else. `run_test.py` now gives a run that much longer, counted from the first level change. Speed must not be judged from such runs.

## 23 December, late night: every person remembers every player (step 3 of PLAN.md), the last long waits, statistics (step 5)

**What the original remembers about its one 47** (guide, addresses confirmed on the PC): actor +0x99C seen since, +0x9A0 running since, +0x9A4 at a gate, +0x9A8 sneaking since, +0x9D8 marks; in the script's own values: dress [6], level [0xE] (3 suspicious, 4 threatening), reason [0x12] (4 sneaking, 5 trespassing, 6 running, 7 attacking), target [0x13]. Whoever is both target and in the remembered clothes is attacked on sight, for good. Limits: running 6 s, 1.5 s within 300; sneaking 3 s.

**What was wrong with several players:** there is one such block for each person. Turning to player 2 wiped what he knew about player 1.

**Now** (`split.cpp`: `Track`, `Known`, `TrackTo`, `Notice`, `Turn2`, `hSend`; `memory=0` is the old behaviour, for comparing): each person keeps the block and the clothes for each player, and swaps them when he turns to somebody else. A report over the radio is noted for the player it is about. When his script has chosen its own enemy (a shot he heard, a call for help), he deals with that player (`wants`). The dead are left alone. No limit and no rule of the game was changed.

**The last long waits explained** (`turns.h`, guide: `DoesPriorityRun`, PC 0x466610). Characters wait in 16 queues. Each round the first queue that is not empty gets 256 shares, the next 128 and so on, in whole numbers: from the **tenth** one that is not empty on, the share is 0. One player alone gets there seldom (waits of 1.3 to 3.3 s), four players spread the people over up to 12 queues (12 to 16 s). `TurnFeed` gives each of these queues one turn in every frame, only with 2 or more players (`tail=0`: off). Earlier notes called such a wait a measuring error; that was wrong.

**Staged scenes** (`bot=13`, `hunt.h`): `acts='sec player what; ...'` in order of time, with attack, arm, trespass, run, sneak, calm, die, wear NAME, own, out, in N. With one player the same scene shows how the original does it. Use M03; in M01 everybody trespasses.

**Statistics** (`records.h`): `records.ini` beside the DLL, one part for each name. Added up when a level is left; the mission itself counts at the results page, a race when it is won. Table: Options, Split screen, "Statistics of the players". Tests write to `records_test.ini`.

| Run | What | Result |
|---|---|---|
| again0 (`memory=0`) | player 1 attacks and leaves, player 2 attacks and leaves, player 1 comes back | the guard sees him and does nothing; one character waited 15.4 s |
| again1 | the same with the memory | he recognises player 1 and attacks |
| again2 | the same with memory, own enemy and `TurnFeed` | the guard follows the one who did it, not the player he happened to deal with; nobody waited over 1 s |
| again1p | one player, for comparison | **no use:** another guard, who saw nothing |
| sneak1p | one player sneaks 10 s near a guard | alarm 60, then 70, calm again (level 3, reason 4) |
| sneak0 (`memory=0`) | player 3 sneaks, the guard dealt with player 2 before | nothing happens |
| sneak1 | the same with the memory | alarm 60, then 70, calm again, as with one player. **Open:** the reason stays 0 instead of 4 |
| dead1 | players 1 and 2 attack, player 1 dies | he goes on with player 2 and leaves the innocent player 3 alone |
| cway2 | race with four hunters, M03 | longest wait 0.77 s (cway before: 16.4), people fall within 31 ms |
| rec1 | race to 2 points, players called Anna and Ben | points, race and win stand under the right name |
| rec2 | mission 1 finished with four players | mission and kills under each name, names on the results page |
| rec4, rec5 | table in the main menu | opens, closes, readable |
| bare2 | final build, mission 4 without any setting | four players, about 60 frames per second |

**Not proven:** that the wrong way really costs a point (`racefine`, since 27 December `raceother=0`). In rec1 the bot's artificial kill belonged to nobody, in pen2 nobody shot, in cway2 only one round was finished. A menu-only run always ends with "the extra players never appeared"; that is no fault.

## 23 December, evening: kill and escape, all resolutions, rank, shorter words

**Contracts, new normal type "Kill and escape"** (`racerules=0`; wish of the owner, rules in `CONTRACTS.md`). State `C_FLEE` in `rounds.h`; `PlayersHurt()` decides about friendly fire; exits are the places of the mission's "Escape" actions; the real exit action works too (`exits.h`). The first version is "First to kill" (`racerules=1`).

**Resolutions** (`res.h`). *Cause (read in the program):* at 0x48BAC0 the driver's sizes are only kept if they are on a fixed list of 16 (0x7F5D68), up to 1920x1200 and 2560x1600. 2560x1440 and everything ultrawide is missing. *Now:* `hModes` in place of slot 0x7628EC+0x164 gives every size the driver has from 800x600 up (20 bytes each, our own array). In window mode it is limited to the size of the desktop, plus the game's own 16. The text behind the size ("16:9") is made at 0x6952C2 and only knew four shapes; ours is worked out from the size.

**Rank** (`ranks.h`: `RankOf`; `contracttext.h`: `RankText`). The game's names are not loaded during a mission ("** ERROR **"), so the 49 names are copied into the code. The original counts witnesses at 0x6AC280 (guide `AddWitness`): whoever sees 47 attack, drag, pick a lock, hold somebody or carry a visible weapon, and whoever sees through his clothes. `hWitness` notes for which player that was. For the team's rank all of them count.
`play.sh` with `behind` and `mishap` kills without anybody seeing it, which gives Silent Assassin; with `give=1` witnesses appear at once.

| Run | What | Result |
|---|---|---|
| flee1 | two players, M03, kill and escape, then the marked one dies | 1 point and restart; no point and restart |
| flee2 | three bots with guns | marked player shot by the others, no point, restart |
| flee3 | four players, clean kill | Silent Assassin, 2 points, restart, second round |
| ff1 | friendly fire during the hunt | **no use:** nobody had a gun |
| ff2 (`give=1`) | the same with guns | every hit of player 2 on player 1 refused; both were hurt by guards; player 1 went down and came back with full health |
| res1, res2 | Graphics page, resolution row | 22 sizes incl. 2560x1440, the present size is found, no jump to 800x600 |
| mn1 | menu | **my mistake:** `scene=` without a value crashes the game while loading. Leave it out |
| mn2 | menu | keys too early, the menu came later than usual; use `94DA1A5...` instead of `4DA1A5...` |
| mn3 | all pages with the new words | Contracts, Allowed methods, Enhancements open and close |
| solo3 | one player | rank above the health display, Silent Assassin |
| ex_M01 ... ex_M06 | clean kill, then put at the exit | marked, 2 points in each. The bot is placed there: this shows that the exit is recognised, not that the walk to it is possible |

**A crash of our own, found and fixed the same evening:** the first build with the rank for one player crashed as soon as players 2 to 4 appeared (the text of a player who was not counted yet). `check.py` had called those runs ok, because a game that ends by itself leaves no exception in the log. Now `run_test.py` writes "GAME ENDED BY ITSELF, code ..." into the log and `check.py` fails on it (run chk). **Look at the length of play too, not only at RESULT.**
`run_test.py ... full=1` starts in full screen; the owner's own game is set to that.

| Run | What | Result |
|---|---|---|
| ex_M08 ... ex_M12 | the same for the later missions | marked, 2 points in each. M12 needed a second start (the first gave no new log, probably the time limit of the script) |
| fs2, fs3, fs4 | resolution row in full screen | value changes; 1920x1440 -> 2560x1440 accepted, in use and written into the game's ini |
| old1 | First to kill (`racerules=1`) | the kill ends the round, no marking, restart, next target |
| rk1 | four players shooting | a different rank for each and one for the team |
| uw1 | 2560x1080 | not stretched. Display was small there; scaled since, not looked at again |
| ui2, ui4 | display scaled, 2560x1440, two and four players | right size, in the right corners |

**Size of the interface.** The owner's real complaint was this, not the missing sizes: the game draws everything in dots. `UiScale()` = the smaller of width/1024 and height/768, option "In-game display size" (`uiscale`, Original or Scaled to screen).
- *In-game display:* done, with one, two and four players (`hHud`, `hSprites`).
- *Menus:* done the same evening. They are laid out for 1024x768 and only moved to the middle of a bigger screen. Each window works out place and size once, keeps them and hands them to the draw buffer every frame (guide: `ZWINOBJ::Draw`; PC slot 4 of ZDrawBufferSimple 0x7619AC = 0x4751D0). `hSprites` makes both bigger around the middle while a menu is up (`MenuUp`: main menu, pause, inventory, briefing). The mouse pointer is such a window too, so it grows and moves with them.
- Tried before, all wrong: the menus' own cameras (record +0x48, +0xA4: no effect; longer axes: text grows by about the third power; moving them: nothing). The owner does not want cameras touched.
- **Map (8) left at its own size:** it fills the screen, bigger it shows only a piece.
- **Mouse pointer:** `ZWINDOWS::SetMousePos` is 0x551C80 (slot 0x298, position +0x60/+0x64). `hMouse` keeps it in the part that is seen, the middle 1/k (run um10: visible in the main menu).
- **Open:** clicking with a real mouse was not tried; by the guide it uses the same coordinates as the windows. Not looked at with scaling: results page, newspaper, inventory, weapon upgrades.

| Run | What | Result |
|---|---|---|
| ui2, solo4 | display, two players and one | right |
| um7 | main menu, profile page, 2560x1440 full screen | right size, centred |
| um8 | pause, map, briefing | pause and briefing right, map too big -> left out |
| bare3 | mission 4 without any setting, 2560x1440 full screen | four players, 58 frames per second |

## 23 December, night: first evening with four real players, controllers, pipes

The owner played the 9 pm package (e892c68) on another PC with several controllers. Reports: all controllers moved player 1; a crash after a restart and a death; everybody teleported when somebody climbed a pipe; the suspicion bar ran past its end.

- **Pipes (observed, fixed)**: what a 47 climbs is one value for the whole game (guide: `ZHM3MovementGuideTools::m_pActiveGuide`, `m_pPreviousGuide`; PC 0x9AFB24, 0x9AFB28) and the drain pipe's `WantControl` (PC 0x6251F0) only asks whether there is one and whether it is a pipe. So all players were put on it. Now swapped per player in `SwitchTo`, with `g_SuperDuperInputVect` behind it (0x9AFB2C). `guides=0` = as before. Ladders, ledges and fences use the same value (derived, only pipes were tried).
- **Suspicion bar (observed, fixed)**: the end at 100 was missing when the clothes are seen through by more than 100 (guide: `ZOSD::UpdateDisguiseBar`). Test `worn=180`.
- **Two people pressing in the same moment (observed, fixed)**: the second pad was taken for a copy of the first and ignored for good. Now a "copy" that is pressed alone for more than 70 ms is a pad of its own.
- **Controllers stood still for 0.19 s every three seconds (observed, fixed)**: `joyGetDevCaps` takes about 25 ms for every joystick that is not there, eight in a row on the controllers' thread. It has a thread of its own now, one question at a time.
- **All controllers moving player 1 (derived, not proven)**: Steam Input as keyboard and mouse. Beside that, Steam puts 445 makes on a list in the process's environment (`SDL_GAMECONTROLLER_IGNORE_DEVICES`, all Xbox pads among them) as soon as the game starts with Steam running, and SDL leaves out what stands there. The mod clears it now. Pretend pads are not affected by the list, so only a real Xbox pad can show the difference. Behind it: if Windows has more Xbox pads than SDL shows, they are read the direct way (`XRead`).
- **Swapping controllers** (`src/swap.h`, wish of the owner): View and Menu held for a second, F8, or Options > Enhancements > Controllers > Assign controllers. Whoever has no controller is told so in his view.
- **Crash after a restart: not found.** Died and restarted three times in a row in M03 and hanging on a pipe in M04 without one. The log of the other PC is needed; from now on the log before the last is kept as `splitscreen_before.log`.
- "Mission fails: if everyone dies" is on no menu page yet (three faults, run dead1). `fails=1` in a test.

| Run | What | Result |
|---|---|---|
| swap1, final1 | `sdltest=1`: four pads, unplugged, replaced, given out anew | right each time; swap1 lost two presses (the 0.19 s), final1 none |
| swap2 | `sdltest=2`: all four press at once | one gets a player, the others at their next press |
| swap3 | `sdltest=3`: the same pad twice, 20 ms apart | stays ignored |
| swap4a, swap4b | `sdltest=4`: numbers of Xbox pads, with and without Steam's list | four players each: **says nothing** about real pads |
| pipe4_g0, pipe4_g1 | M04, player 2 climbs, old and new | old: all four on the pipe; new: only player 2 |
| crash1 | death, failed, restart | **no use:** the question "are you sure" was not answered |
| crash2 | killed and restarted three times, M03 | no crash; bar with `worn=180` never above 100 |
| crash3_g0, crash3_g1 | restart while somebody hangs on a pipe | no crash either way |

## 23 December, late night: more reports from the evening with four players

Every cause below was found in the guide first and then checked in the PC program. "Off" is the setting that brings the old fault back.

- **What is visible was worked out for player 1 only (observed, fixed; off: `viewplanes=0`)**. The six planes that decide what lies inside a picture are kept in the camera (guide: `ZCAMERA::SetCam6ClipPlanes`; PC 0x4E3830, table entry 0x234 at 0x78D190) and set once a frame at 0x4B16BD, before anything is drawn, from player 1's viewing angle and picture shape. Two reports at once: "weird culling in first person" (80 degrees against 67 in Flatline: walls missing along the edges) and "the ceiling goes white whenever another player is in the cutscene" (black bars: shape 0.568, the others lost top and bottom). Now `ViewPlanes()` for every view.
- **Players missing in each other's scopes (observed, fixed; off: `scoperecord=0`)**. The W2000 and the Elephant Rifle draw the enlarged picture with a second camera. Its drawing record moves one view late, so "is the camera inside this body?" was asked from the eyes of the player before, who was then left out. Same kind of fault as fpmap8. The name tags ignored the second camera too (`Spot()`, off: `scopetags=0`): a name with nobody under it.
- **Two shoves at once (observed, fixed; off: `shoveflag=0`)**. "Contact or end?" is one switch for the whole game (guide: `ZHitmanActionPushActor::CallBack`, `static bFirst`; PC 0x605DE0, 0x800C29). The contact of the second player counted as his end, the end of the first as another contact: his shove never ended and he was offered nothing any more. It is the only such switch among the actions of 47 in the guide.
- **Room of a player close to another (derived from guide and PC program, not staged; off: `zoneat=0`)**. Guide: `ZHitman3::UpdateClearance`, `static vLastPosition` (PC 0x5F4420, 0x9AF8F8).
- **Actions of a level for players 2 to 4 (observed, fixed; off: `rangeas=0`)**. "May he use it?" (guide: `ZHM3LevelControlM04::CanHitmanOperateGenericAction`, also M02, M05, M11, M13) asked where player 1 stands. Player 3 talks to Agent Smith, injects him and sabotages the gas while player 1 is far away.
- **Searches (observed, fixed; off: `gateturn=0`)**. Another player's crossing gave the searching guard new orders, in one run every frame. Now they wait until the search is over. First version was wrong: a finished search still counted, so the next player was never searched (srch2); it ends now with game data +0x69A0.
- **Cut scenes in a mission** play for the player who sets them off (`src/film.h`, option), everybody can set them off. **Laser dots** per player: guns with a laser aimed at another player's dot (`src/laser.h`). **Last picture** per view (`src/keep.h`): no more ghost of another view while dying; option "Red screen when dying".
- **Memory**: no leak over restarts with fights (mem1, mem4, fight4).

| Run | What | Result |
|---|---|---|
| fpc1, fpc3 | M04, three in first person, looking round; old, new | white edges; all walls there |
| cul0, cul1 | M04, player 1 talks to the agent; old, new | white strips for players 2 and 3 as soon as he talks; none |
| snip5, snip6 | one or three different scopes | everybody visible; tags in the wrong place |
| snip9, snip8 | four W2000 at once; old, new | 2 missing for 3, 3 missing for 4; everybody visible, names over the heads |
| shv4, shv6 | players 3 and 4 shove the same man 0.1 s apart; old, new | 3 stays busy; both free, both use a door |
| gas2 | player 3 at the gas bottle, player 1 far away | "Sabotage gas", then "Fix gas" |
| srch0, srch1 | 4 and 3 at the gate of M02; old, new | order 846 36 times in a row; once |
| srch4 | 3 is searched, 4 crosses and comes back | both searched, both may pass |
| flat8 | player 3 injects the agent and phones | plays in his view only |

New test steps (src/test/play.h): `leave`, `do`, `acts`, `shove`, `walk ... all`. `playon=2`: the script plays inside a run that goes through the menus (`tools/ends.sh`). Close-up actions need the body turned, not only the camera: `turn`, then a short `walk 0.18 0 1`.

## 24 December: the crash after restarts, one map each, results as a table

Every report of the players has a number in `REPORTS.md`. Theirs was the build of commit b2e8b4a.

- **Crash after a restart or at the end of a level: not reproduced.** Tried with exactly their build (runs war2, gun1): gunfights, real deaths by guards, seven restarts from the menu, 2560 x 1440, full screen, 8x AA, sound, scenes. No crash. A crash seen in war1 was the test bot's own fault (a stale goal in `src/test/hunt.h`). What a test here cannot have: real controllers with rumble, Steam's overlay, other people's hands.
- **Clean-up when a level is left (observed, fixed; `ForgetAll` in split.cpp).** After a restart about 150 of the mod's notes about people still pointed into the old level (left1), among them guards, scripts and who had hurt whom. The game hands the same memory out again, so a note can then lead to something else. Now everything about people, guards and scripts is forgotten. `leftovers=1` lists what is left (`src/test/leftover.h`). Whether this was their crash is not proven.
- **Stores of fixed size (guide: `ZPoolAllocator`; `src/pools.h`).** Six stores hold sounds, moves, items and so on for one player; when one is full the game stops itself (int 3) and goes on with nothing. Never full in a test (highest: items, 78 % in M10), but the mod gives them three times the room at the first level change (`stores=0`: not) and writes STORE FULL into the log.
- **Crash reports (`src/crash.h`).** Folder "crash reports" beside the game: text and small dump, written at the first real fault; the usual place for this, the filter for unhandled exceptions, is never reached in this game. Also for a freeze of more than 20 s (not tested). Test steps `crash`, `freeze`.
- **One map for each reader (`src/maps.h`; off: `maps=0`).** The game has one map object. What belongs to a reader is what lies between +0x20C and +0x2B4 (guide: `m_v2MapPosition` to `m_pLastMap`), where the map's cameras stand and the floor they look at; each reader has a copy that is put in place for his turn and for his view. The first one opens the window and the last one closes it, whoever comes in between only gets what `OnWindowOpen` does to 47 himself. `ZOSD::ShowMap` (0x660430) is where both start. Not possible: while somebody looks through a scope (its second camera is switched by the window), and the list of floors (A) with more than one reader.
- **Map moved by somebody else (derived; off: `mappad=0`).** The game reads the map's sticks from "gc", the first controller it finds. Now only from the reader's own.
- **Y in the map (observed, fixed).** Legend when pressed, "back" when let go: the map closed at once. For everybody, since the beginning.
- **Vibration (observed in the code, fixed).** Pointing shook everybody else's controller, on purpose; the heartbeat of an alarmed guard who had met nobody went to everybody. The suspicion bar still shows such a guard to all, as before.
- **Results page.** A page of the game holds 44 elements (check at 0x56AD46); more, and the last ones are missing, "Continue" too (ends6). So the columns are drawn by the mod, in the page's own measure. The page is known by its table 0x780A84 and is open while +0x8C is set.
- **Two sizes instead of one (wish 34).** `uiscale` for menus (`UiScale()`), `hudscale` for the display (`HudScale()`): 0 the game's own, 1 fits the screen, 2 and 3 larger (menus x1.2 and x1.4, display x1.25 and x1.5 on top of it). More than 1.4 cuts the title of the profile page off (observed, size2; the menus are 640x480 for a 1024x768 screen). The mod's own words follow (`OvScale`).
- **The rank goes with the display (wish 35).** Guide: `ZOSD::DrawBufferViewUpdate` draws nothing when `m_bDrawOSD` is off (PC +0x12; `g_lShowOsd` 0x8031D0), nothing but subtitles during a scene, and no bottom part (`m_bDrawBottomOSD`, PC +0x19) while there are subtitles. `HudSeen()` reads these after each view: `HudLow(v)` for the rank, `HudTop(v)` for names and the contract mark.
- **Previews in the weapon screens (observed, fixed; off: `previews=0`)**: `hPreview` in `src/res.h`, two places in the program (0x67DE8B details, 0x689DE7 upgrades).

| Run | What | Result |
|---|---|---|
| war2, gun1 | their build: fights, deaths, restarts, as on their PC | no crash |
| left1, left2 | what still points into the old level; old, new | about 150; none that matter |
| pool1, poM10, poM13 | fill of the stores | empty after each restart, at most 78 % |
| crsh2 | a crash on purpose | both files written |
| ends7 | Flatline left in the middle of a gunfight, sound and scenes on | results, newspaper, next mission |
| ends10 | results page, on to the next page and back | four columns and the team, buttons work |
| map1, map2 | three readers: other floors, legend, sticks, B, Start | each his own; the last one closes it |
| st1 | Start pressed by somebody else while two read | maps away, pause menu opens |
| prev1, prev2 | weapon details, upgrades, 1920 x 1080 | inside their frames |
| war4 | four gunfights, four deaths and restarts, some with maps open | no crash |
| size1, size3, page1 | menus at the largest step, main menu to results page, options | all inside the screen |
| size2, size4, size5 | display at the largest step, four, two and one player | right place, rank above the health display |
| hide1, hide2 | scene of player 2, pause, death of player 3 | rank and names go and come back with the display. Subtitles: by the guide only, none came up |
| con11 | contracts, map open, end of the round, next round | marks and points as before |
| asg1, asg2 | `sdltest=1`: four pads at the start of a mission | the screen opens by itself, each gets the pad he pressed; unplugged, replaced, given out anew |

## 24 December, later: elusive target, and the wishes after it

- **Elusive target (wish 36, `racerules=2`).** `Elusive()`: no diamond, no distance, no role mark on the map. "Show last seen" (`raceseen`, off, wish of the owner): `Sighting` names the room the target is in, once a minute. Room of a person: 0x432900 (guide: `ZBaseGeom::GetOwnerRoom`). `PlaceWord` turns codes into words: the bars of M06 by the mission's own texts (BluesParty = Blues Oyster Bar, SalsaParty = Latino Fever Bar, RockParty = Rockers Choice Bar; observed in LOC and in the people's names), M12 WW/EW/MB = west wing, east wing, main building (derived from the rooms), M05 "Bottom" = outside (derived from who stands there). `contractlist=1` logs every raw room name.
- A test kill only counts for a player as an accident: `way=7`, then `behind @target 120; mishap @target; die @target`. `die` without that counts as nobody's.

| Run | What | Result |
|---|---|---|
| pl_M01 to pl_M11, elu4 | every mission once with the elusive target | target and place in each. M00 and M13 have no contracts |
| elu3, elu4 | last seen off, on | name and method only; with the place |
| elu7 | four players, M03: escape in round 1, marked player dies in round 2 | 2 points; "was stopped", no point, restart |

## 24 December, night: suits, ties, crowd, colours of places, audit against the guide

- **Suit colours (wish 33; `suits.h`, `suitpick.h`).** The pictures (textures) of jacket and trousers are copied and dyed when the game asks its state manager (*0x909F0C, slot 8 SetTexture) for them while a 47's parts are drawn (0x473770, call 0x4B0C53). Skin, shirt and tie are left out by place in the picture and by brightness. 24 colours, `suit1` to `suit4` in the options. A slider of the game holds eight words only, hence a panel of our own.
- **Black ties (report 40). Three causes, all observed.**
  1. *Our own fault, with DXVK only.* `vbuf.h` locks only the piece of the shared point buffer that is filled. For a model whose light lies in a piece of its own (light object: class 0x763EF8, +0x18 points, +0x1C place, +0x20 bytes, +0x30 one piece or two; update 0x49ED40) the game locks the light's piece, writes the points (0x49D230, other piece: ours unlocked the first) and then the light. That light never reached the card, which used what was left from the step before. Now both pieces are locked together if they lie side by side, else the light's piece is taken again at 0x49EE44 / 0x49EE73. `tielock=0`: old.
  2. *A fault of the original.* 0x4B8870 (lights an object just before it is drawn) leaves out the lamp of a body that throws a shadow on itself (0x4B898A), because the shadow step adds that lamp. The tie shares the body's pair but gets nothing from the shadow step: colour before and after that step is the same. Run one1: one player, `vbuf=0`: tie black in the shade. Now the tie keeps the lamp. `tielight=0`: old.
  3. *First person.* `ZHitman3::HandleTieState` (0x5F3270) hides the tie (+0xB0) while its owner looks through his own eyes. The draw asks 0x57FBA0. Now only his own view does that (`TieView`).
  - How it was found: each draw of a tie was measured (points on screen, colour before and after). Matrices, states, pictures and depth were the same in the red and in the black view; only the light per point was not. Looking at the values the shaders read first would have saved most of the night.
- **Pause (37), everybody down (12):** see `dying.h`, `names.h`. All down: the game's own ten seconds.
- **Colour correction per player (39; `colour.h`).** Every area has its own `ZPostFilterBoxEvent` (table 0x778764, FrameUpdate slot +0x6C = 0x538A60), all sharing one list of boxes (M06: 72). The first one called in a step runs the whole group once for every player; each view gets the result of its own player.
- **Crowd in Mardi Gras (38).** `ZHFlow` and its two relatives (0x786BE4, 0x786E0C M06, 0x78702C M11) reserve places for 1000 figures and 256 skeletons a frame (0x5B3562, 0x5B3567); every view takes 120 skeletons, so views 3 and 4 got none. Four times the room now. The crowd's behaviour hooks only covered the first of the three classes: now all.
- **Audit against the guide, corrected:** disguise tension for every player; event pictures of others; a lock opened twice; weapons carried out (0x6AED1D) for everyone alive; two syringes of each kind for everyone (level control +0x2FC..+0x304); explosions name themselves as the culprit (`ZHM3ItemBomb::ProjectileHitEvent`), so those kills were nobody's; "covers blown" (0x9B2614, counted in the cloth tracker, 0x5BDB53) and "bodies found" (0x6AC650) now count for the rank of the player who caused them; an alarmed guard takes offence at any weapon the clothes do not allow (`Perceptionconverter`, alertLevel >= 3); in a closet is "suspicious" only; the dead area of the sticks is round.
- **Audit, tested (runs au1 to au7):** kills, witnesses and ranks go to the right one of four shooting players (au2); the sleeping syringe of player 3 counts for him only (au7); body found, noted for whoever hurt him last (au4).
- **Explosions, corrected again (au4, au6).** The first version listened to message 0x921. An explosion stronger than what is left of the victim's life kills at once inside 0x63E630 (guide: `ZHM3Actor::OnZHM3Damage`, kind +0x80 = 7, base damage +0x88) and never sends it, so three kills of a mine were still nobody's. `hBlast` now sits at the call 0x63EA35: owner of the bomb, else whoever fired in the last three seconds. au6: the mine of player 2, kill for player 2. Not seen yet: a gas can that was shot.
- A syringe in the hand is seen like a weapon: a person who has seen it turns round, and then the game refuses the syringe (guide: `CanSyringe`, angle below 90). `Guard_Sentry_Warehouse` in M01 stands still and works.
- **Diamonds in M10 (dia2):** as in the guide (`ZHM3LevelControlM10::Command`): player 3 has the case, player 2 takes "Escape": counted; "4 of 4 players brought home what they carried". A mission that is started directly has no next level: afterwards the game closes itself with code 0, that is not a crash (check.py calls it FAILED).
- **Whole way and speed (next1, ab_*):** from the menu through M04, results, newspaper, M05 with a gunfight, results: no fault, figures per player right, suit colours seen. M05 at 1920x1080, old and new build in turn, twice each: new 52 to 60 fps, old 30 to 60; the dips came from other programs on the PC, the new parts cost nothing measurable.
- **Audit, was still open (bombs: see `BombsKeep` in `saves.h`, later on 24 December):** remote bombs of players 2-4 after loading a save (their list +0x12B8 is not kept; happens only if somebody saves between placing and setting off a mine); own suit and custom guns left behind are judged for player 1 only (DECISIONS.md, 6).

| Run | What | Result |
|---|---|---|
| flow0 to flow2, flow3 | Mardi Gras street, old and new store | views 3 and 4 empty; crowd in all four, also with player 1 still in the hotel |
| one1 | M01, one player, untouched drawing | tie black in the shade |
| tie19, tie21, tie22 | M01, four players: cause 1 only, all, player 2 in first person | view 1 still black; all ties red in all views; same |

## 24 December, morning: the owner's decisions, and what was still "player 1 only"

**Decided by the owner** (all in `DECISIONS.md`): left-behind things count once, whoever left them; ties as in the original (`tielight=0`); one colour per player for suit and name; "(Player) died."; build "who and why", look settings per player, rating shares.

- **Mission failed (`fell.h`).** The words are fetched through 0x679DA0 (called at 0x6ABF82 in MissionFailed 0x6ABF00). Everybody who goes down is noted with cause and room; a revived player is taken off again. A punch or bite carries no attacker (guide: `ZHM3ActorPunch::SendDamageMessage`): the guard who is after him and stands closest, within 200, is named.
- **Left behind (`left.h`).** MissionCompleted2 0x6AEC80 calls the rating 0x6CFE80 at 0x6AEF0E; just before, the table 0x9B2538 (+0xF4 weapons, +0xA4 suit) gets the team's figures. Weapons at the start and at the end are counted with the game's own 0x6AE000 for each player.
- **Rating shares.** The same function 0x6CFE80 is run with each player's own deeds; the team's loss is divided in that proportion.
- **Player 1 only until now** (audit of every `GetHitman()` in the guide outside the player's own code; off: `everybody=0`, `dance=0`):

| What | Guide / PC | Now |
|---|---|---|
| Body found "with 47 beside it" | `GetBodyFlags` / 0x6342E0, camera 0x5BB370 at 0x5BBF3F | whoever stands closest to the body, within the game's 500 |
| Dragging a body | `UpdateDragCarry` / 0x638380, +0x91C | runs for whoever drags, not for whoever knocked the person out |
| Living person dies in a container | `CBodyContainer::FrameUpdate`, damage kind 16 | kill of whoever dragged him last |
| Training: the gate moves "the" 47 | `ZHM3LevelControlM00::Command` / 0x6B45B0 | the others come along |
| Harmless people stay with the first player they see | many scripts, "Hitman" within 200 to 300 | they turn to the player who stands beside them, if nobody does wrong |
| Run over by a car | `Zcar__Hithitman` / 0x6A33F0 | the player closest to the car, not player 1 |
| Dancing in M06 after 30 s | `ZHM3LevelControlM06::TimeUpdate` / 0x6C0570, 0x6BFDE0 | own clock for each player |
| Square dance in M09 after 60 s | `ZHM3LevelControlM09::FrameUpdate` / 0x6C2CD0, 0x6C2400 | whoever has stood still longest near a dancer; one at a time, there is one partner |

- Left as it is: birds fly up for player 1 only; the lift music of M10 sounds muffled when player 1 is on the roof (there is one music for all).

## 24 December, later: second round of wishes

- **Backup (`backup.h`).** One waiting time and one fighting style for all fights together (guide: `ZFightController::BalanceCombatStrength`): now for each player; armed partners beside the target are counted.
- **Blood (`blood.h`).** Lists of 32 splashes (tables 0x76CE14) and 32 pools (0x76D00C), trails 0x76CC04; common store 128 marks and 256 pieces (draw base +0x12C, counts at +0x5E0C and +0x7E10). A mark is cut along the triangles of what it lies on: at most 32 triangles for each object and 8 objects (guide: `ZGeometryDecal::Create`), so some cut edges are the original's. Puddle under a person: 0x63BBC0 (test step `stain`).
- **Splashes look cut off or too shiny (report 41).** Three things: (1) observed: a splash next to a corner of the room ends in a straight line, the wall round the corner gets nothing (every surface gets its own flat piece, guide: `AddSingleDecal`; the original's way, not yet seen with one player). (2) read in guide and PC program, not seen in a picture: a splash that runs down and lies on several things has pieces that grow differently, 0x4F4630; corrected in `hRun` (off: `bloodrun=0`). (3) shine: bright wet specks also with one player; four players on one spot get the same blood in views 1 and 2 (same number of pixels and brightness, run sp5), so nothing is taken from another view. Test steps `splat`, `stain`, `to`.
- **Sharp surfaces.** `MaxAnisotropy`, read at 0x48B10C into 0x7F5F34, used at 0x4964AB; 1 in the game's own settings.
- **Live map (`livemap.h`).** A fifth reader (number 0 of `g_maps`) of the game's own map window, opened through player 1.
- **Colours of the picture come one view late when the camera is off.** The filter works out its colours only while its camera is on (guide: `ZPostFilterEvent::FrameUpdate`, IsActive). With a map open, or in a scene, the game's camera is off between the views. `FilterNow` asks for them again (message 0x99EDAC) for each view. `filternow=0`: as before.
- **Layout.** `Stacked()`: the whole picture is drawn wider and its middle strip is shown. Names and marks (`Spot`) with two players were computed for the whole picture; now for the part that is shown.

| Run | What | Result |
|---|---|---|
| own1 | M03, own targets, random places | four targets, four places; new target only for the one whose target died |
| war5, war6 | M03, four armed players, 45 s | 59 to 60 fps; with "More blood marks" 92 to 100 marks at once |
| fpv1, fpv2 | M04 outdoors and indoors, player 2 goes into first person | views 1 and 3 unchanged, no walls missing (view 4 was useless: he stood in a tight corner) |
| shp0, shp1 | M04, sharp surfaces off and on | road in the distance clearer; same speed |
| fell5 | "Mission failed" at 1920x1080 | right size, own lines inside |
| sl1 | saving and loading | everybody back, 18 of 18 things |
| sqd3 | M09, wedding dance, player 3 | dances for 15 s with the asked dancer in his own view, the others play on; ends when he walks |
| own3 | M03, own targets | target of player 2 killed by him: marked, escapes, 2 points, map restarts, next round |
| own4 | M03, marked player 2 shot by player 3 | log: "marked player 2 did not get away, stopped by player 3"; the message on screen not looked at |
| rev1, rev2, rev3 | limit of one revive | rev3: revived by **holding** Use (0.6 s); second time down "No revives left" in every view, player 2 dies. Before, only a short tap counted (rev2) |
| lay2, lay3 | two players, top and bottom | health, prompts, compass, rank, weapon, inventory in place. Before: moved twice |
| live3 to live6 | three players with live map, 1920x1080 | stays while others use their maps, comes back after the pause menu, 59 to 60 fps. Two faults found: title and captions were still shown and the background was gone; the red picture of player 2 showed in views 1 and 3 |
| gate2 | M00, scene of player 3 | plays in his quarter only |
| flm4 | M04, scene of player 2, the others indoors | all walls and ceilings stay in views 1, 3 and 4; picture a little warmer for the others while the scene ran |
| pages4, pages5, pages6 | options pages, 1280x720 | Split Screen (14 rows), Contracts (10), Enhancements (11, also at Large) fit |
| live7, live9 | live map again | red picture only for player 2; background there, title and captions gone (camera of the window system, +0x58) |
| flm5 | M04, scene of player 2, measured every 0.2 s | mean colour of views 1, 3, 4 unchanged to the digit |
| aim2, aim3, aim4 | M04, first person, same place, three shots with one and with four players | same kick after each shot (the view goes up), holes spread the same way |
| lay4, side4 | two players, 1920x1080, top/bottom and side by side | 59 and 58 fps (lay3 was slow because the PC was compiling) |
| hq1, hq4 | first person measured (`aimlog=300`, `src/aim.h`): one and four players, turning, walking, all at once | the point a shot goes to lies exactly on the middle of the own view (0.000 degrees, about 500 values); nobody turns by himself; same turning speed (5.7 degrees a second for a quarter of the stick) |
| las2 | M03, four in first person, all with laser rifles, looking different ways | each fires at his own dot; the shared one, used before the fix, was up to 220 units away |
| reg2, reg3, reg4 | gunfights: M10 two players top/bottom, M02 three with live map, M04 four | no fault; 59, 33 to 57, 60 fps |
| lv1, lv3, lv11 | player 3 takes the exit in M01, M03, M11 | the scene at the end fills the screen for everybody |
| eve2, eve3 | M11, player 2 in the scene with the woman with the knife | plays in his view, then "Player 2 died." (before: "Agent 47 died.") |
| slb, slb2, bom1 | bomb of player 2, saved, loaded, set off | his again, explodes as his. The trigger has to be held 0.4 s or more: 0.2 s does nothing |
| bl1, bl4 | M04, the same puddle with one and four players | the same, whole and matt |
| sp1, sp4, sp5, sp6 | M04, splashes all round, one and four players | see report 41 above |

## 24 December, afternoon: memory test, second audit against the guide

- **Memory test (`src/test/heap.h`, setting `heapcheck=`, only for tests).** All memory of the game is taken at 0x446510 and given back at 0x4465E0. 1: what is given back is filled with DD and kept for a while (`heaphold=160` MB); 2: fresh memory is filled with CD; 3: both. Reports writing after giving back, writing past the end, giving back twice, and names the piece a crash points into, with who made it and who gave it back. Costs hardly any speed (60 frames with four players).
- **Copies with old contents (observed, fixed; `src/pools.h`, off: `eventzero=0`).** The things attached to a 47 ("events": his marker on the map and about 80 others) are copied with him. For most of them "copy the values" does nothing (slot 0x48 = 0x57B600), because the original never copies a 47. So a copy keeps what lay in that memory (0x4610C0; guide: `ZEventBuffer::AllocEventRam`). With CD in it, player 2 could not be made in M03 (0x6633F8, kind of map sign) and M04 (0x462B4E from 0x57C81D, a reference), and the game crashed within a moment. Now the memory is emptied first.
  - **Not proven to be the crash of the players.** In plain runs without the fix 61 of 79 pieces held something old, at the first start as well as after a restart, but the map sign was 0 every time (ez1, ez4).
- **A copy that fails** used to leave a half-made 47 behind; the game crashed within a frame (hh2, hh3, the old load9). Now what he entered is taken back and the level starts again, twice at most (`LevelAgain`; test step `badspawn`).
- **Four helpers compared our code with the guide.** Full reports: scratchpad `audit24` (not in the repo). Checked in the PC program, then fixed:

| What | Where | Off |
|---|---|---|
| Blood trail: two players dragging at once write behind the fifth drop; behind the fifth trail that is a crash (0x5DBE78) | `blood.h`, byte 0x5DBE18 | `trailend=0` |
| The list of things to draw was never cleaned up while the last view is left out (its player is dead and watches somebody) | `CleanLate` | `cleanlate=0` |
| Rows of the options pages were kept after the menu was gone | `RowsForget` in `menu.h` | - |
| Look speed while zoomed in (0x801B20) was one for all | `SwitchTo` | `zoomown=0` |
| "Is he on the net of paths?" (0x800A2F) was one for all | `SwitchTo` | `netown=0` |
| When a guard leaves a fight, the one who takes his place in the list got his target (0x654EF0) | `hFightOut` | `fightlist=0` |
| A guard who hears a colleague shoot at players 2-4 did not join in | `hSend` | `hearfight=0` |
| An order to a player while the mod deals with another one ran with the wrong current 47 | `hCommand` | - |
| Deaths as a scene (M02, M11) were ignored once somebody was dead ("if everyone dies") | `hFail` | - |
| Saved while a player was dead: he came back standing without health | `saves.h`, `Kept.dead` | - |
| A save loaded with one player was used again at a later start with four | `LoadOver` | - |

- Checked and in order: the way a level is left (nothing old is used, nothing given back twice), numbers of arguments of all hooks, threads, resets of the graphics device, suit pictures, the fight list's 50 places.

| Run | What | Result |
|---|---|---|
| hh1 | M03, one player, `heapcheck=3` | no fault: the game itself is clean |
| hh2, hh3 | M03, M04, four players, before the fix | copying player 2 fails, crash |
| hh4, hh5 | the same with the fix, two deaths and restarts each | no fault |
| ez0, ez1, ez4 | without the fix, plain memory | no crash; old contents in 61 of 79 pieces |
| dead7 | two players, player 2 dead, `fails=1` | cleaned up again every frame; the fight list keeps the right target |
| all_M02, all_M05 | fight, death, restart, scene, `heapcheck=3` | no fault |
| all_M00, all_M06 | same | **no use:** M00 waits at its first text box; M06 loaded too slowly for the restart |

### The crash at the moment the others appear, and the ties (24 December, afternoon)

The owner remembers: the level had loaded, player 1 was **alone** in the picture, then it crashed. So: the second before players 2 to 4 are made, or the making itself. All runs with four players; "off" = without the memory fix (`eventzero=0`).

| Run | What | Restarts | Result |
|---|---|---|---|
| early1 (off), early2 (`heapcheck=3`), early3 (off, real deaths and menu) | buttons pressed from the first moment of the level, other ones after every restart (`early=1`, 2 = everybody) | 9, 9, 3 | no fault |
| fast1 (off), fast2 (off), fast3 (`heapcheck=3`) | the others appear after 1, 6 and 2 frames | 9, 9, 9 | no fault |
| mob1 (off), mob2 (off), mob3 (`heapcheck=3`) | M03, fights; bringing people in hardly worked: 10 to 14 near | 8, 3, 2 | no fault |
| mob4 (off), mob5 (off), mob6 (`heapcheck=3`) | M03, big fights (`mob=30`, `src/test/mob.h`): up to 41 near the players, up to 44 after them | 6, 3, 2 | no fault |

- 72 restarts, 50 of them without the memory fix. So the crash was not caught, and **its cause is not proven**. The owner regards it as fixed as far as can be observed.
- Not done: the build the players had (b2e8b4a) in the same big fights. It was prepared (scratchpad `old`, `hh13.sh`) and stopped on the owner's wish before the level had loaded. `heapcheck=3` was not run in M12, M13 and M01, and is of no use yet for M00 and M06.
- **Wait before the others appear:** was 60 frames, which is 0.4 s at 144 frames a second. Now the time (1 s) has to have passed as well.
- **Ties (`suits.h`).** M04, M05, M06 and M09: an object of its own (+0xFD8). M02, M03, M08, M10 and M11: part of the jacket. Both take their colour from the picture of the jacket (512 x 256), where the tie is the only red thing: closed jacket u 0.137 to 0.258, v 0.44 to 0.99; open jacket (with the hanging tie) further right, u 0.21 to 0.5. With the first box only an edge of it was coloured (tie70). In the shade the hanging tie was black (tie70), so a coloured one keeps its lamp now (`tielight=2`; 0 = as the original). Runs tie30 and tie31 looked for a tie object in M03, where there is none.
- Seen afterwards: tie80 (M05, all four ties and knots coloured in the shade); sl80 (M01, four players saved and loaded: places, health and 18 of 18 things each, own saves untouched). Not tried: a save with a dead player, with the changes of this afternoon.
- **First person and climbing: no straight line (report 58; observed, fixed; off: `fpstraight=0`).** The PC's steps for first person (`ZHitman3ControlMouseStrafe`, 0x62C410) and for everything one hangs on or leans against (0x62C600, while 47 +0x7C0 is set: pipes, fences, ledges, back to a wall) turn MoveHor/MoveVer into "side" and "forward" with a limit of 0.0001, made for keys. The original with a controller: first person, side from 22.5 degrees on (`ZHitman3ControlConsoleStrafe::UpdateMovement`); climbing, side from 35, up and down as far as 55 (`ZHitman3ControlConsole::SetHitmanMovementStatusStrafe`). Commit 24a328d replaced the dead zone per direction, which had hidden this, by the original's round one. Now `Straight()` in split.cpp. Every other use of the stick was looked through: ordinary walking uses the exact direction, aiming and holding a human shield go by angle (45 degrees). One player alone is not touched.
  - Run fps2 (M04; player 1 old, player 2 new; `fpstraight=2`, `aimlog=` writes what the game thinks he does): stick 10 degrees off, old "forward right" and 45 degrees off course, new "forward" and 0; 45 degrees is a diagonal for both; the same on the drain pipe. Ledges, fences and walls use the same place in the program, not run. The warning GONE p1 comes from the test (taken off the pipe in the middle of climbing).

### First-person sleeves and the slowed sound (24 December, late evening; reports 59 and 60)

- **Sleeves (`suits.h`; observed in runs sn1, hn1 to hn3).** In first person the arms are parts of the same body with materials of their own: `Hitman_01_1st` (1.0) and `Hitman_01_1st_black` (own suit); `_yellow`, `_red`, `_brown`, `_grey`, `_gold`, `_reddark` in single missions. All use one light grey picture (197 bright on average); the pixel shader makes it dark with one constant (register 7: 0.098). So not the picture is dyed but this constant is replaced (state manager slot 18, `hSetPC`): colour / 197. Only while he wears his own suit (`SuitLeft`), as a black disguise would have the same sleeves (derived; seen only with a grey one).
- **Slowed sound (`slowed.h`; cause observed in run sn1 with `soundkeep=0`).** The dying sound (`ZGameData::eDying`) is four "group modifiers" (guide: `audiocontrollertype_groupmodifier.cpp`): each notes the pitch of a group of sounds, lowers it by 1000 and puts the noted value back at the end. When a second player goes down meanwhile, the lowered value is noted as the usual one (-965) and stays for good. Now the second one takes over what the first one noted, and the group stays low until the last one is up. Run sn2: 0 after both are saved (it fades back over 2 s).
- The sound also never stopped for a player who dies for good while the others play on (guide: only `AbortDeathSequence` stops it): stopped in `hDie` now (sn2).
- Not tried: sound with a cutscene at the same time (the same kind of modifier, so covered in theory); by ear, as the tests run muted. `engine check failed at 5f5de0` in sn2 comes from the test step `wear`, which forces a change of clothes while in first person.

### Clothes on the floor, reviving, scenes at a restart (24 December, night; reports 62 to 65)

- **Bundles (`bundles.h`; observed, `bundles=0` is the original).** `GetClothBundle` (0x5D0260, called at 0x605D3B) takes a free bundle from the stock of the outfit (HMAS +0x4C) or, if none is free, the farthest one in use. `HitmanCloth` has one; M04 has 2 to 3 for each disguise. All are copied (slot 100, then setup, slot 16) until there are as many per player as the original has. Copies are left out of a save and put back after loading (`g_lyingKept`, in memory).
- **Clothes lying ready** (bundles outside the stocks) are placed again (0x5B4090) after somebody took them, until each living player has had them once; hats only for the first. This holds in all missions, not only M04. Clothes taken from a body are unchanged: one person gets them.
- **"May change here"** is 47 +0x102D, set by the mission for the current 47 only. The trigger that does it is recognised by the mark changing right after somebody came in (`zones.h`); then each player in it has the mark. Seen in M04 (`LockerRoomBox`); effect on guards not tested.
- **Reviving** moves the start of the last stand (+0x13F8) along with the clock.
- **Scenes (`film.h`, `FilmEnd`; derived, a precaution).** `filmend=0` is the old way. Switching a scene camera off with a count of 0 reaches `int3` at 0x543BAF. Whether this was the crash of report 63 is not known.

## 25 December: climbing, second safeguard (report 66)

- **Scenes (observed from the objectives and pictures)**: M06 is The Murder of Crows, M08 is Death on the Mississippi (the riverboat). M08 has 2 balcony jumps, 26 boxes, 16 obstacles, 3 ladders, 2 climb walls.
- **`climb.h`** hooks `WantControl` (slot 15) of all nine climbing movements. Pipe and balcony (read in the code: 0x6251F0, 0x6297A0) say yes at once if the active guide is of their kind, at any distance. Refused now: a balcony while he is not in state 23, any other place more than 500 plus its size away from him. A 47 asked outside his turn gets his own values first. `climbnet=0` is off, `climblog=1` writes why a balcony jump does not start.
- `LEAP` in the log: a player moved more than 200 in one frame, with state and climbing place. Test steps that move a player cause it too, and the one-frame `STRETCHED` with it.
- A balcony jump needs running, or starting from standing with room to do so; pressed against the railing it does not start.

| Run | What | Result |
|---|---|---|
| cb2, cb3 | M06, first person, run-up | jumps and lands, others stay |
| cb4 | M06, `guides=0`, safeguard on | player 4, 48 m away, would be put on the balcony: refused |
| cb8 | M06, player 2 reads the map, player 3 is down | player 1 jumps, others stay |
| cp2 | M04, two players on two pipes at once, to the top | no wrong refusal |
| rb1 | M08, player 1 vaults a fence | others stay. His own old guide is refused 6 m further on, no effect seen |
| rb2 | M08, balcony (player 1) and ladder (player 3) at once, others walk | each only himself |
| rb3 | M08, `guides=0 climbnet=0` | player 4 goes to state 23 for a moment, player 1 falls out of the level; nobody carried along |

Not run: a jump right after a restart, with an inventory open, ledges and windows with several players.

check.py marks rb2 as failed: three engine checks on bone turns (0x5EC306, 0x5EC3A9, 0x436B65) and one `STRETCHED`, all in the one frame in which the test put player 3 beside the ladder; not seen in any other run.

## 25 December: people put to sleep by the level (report 67), notoriety (report 68)

- **Cause (observed, hc2).** M10: trigger `CasinoPauseTrigger` around the upper floors sends 0x812 (sleep) to everybody in the box `CasinoPause`, 0x813 (wake) on leaving. Our triggers count the team as inside from the first who enters to the last who leaves, so one player upstairs stopped the casino for all: about 116 active people down to 35.
- **`asleep.h`** hooks the two calls (0x6A9BB9 -> 0x654AA0; crowd of M11 0x6AB589 -> 0x6C5FC0). A box stopped when somebody ENTERS a trigger sleeps only while every living player is in that trigger (0x5D44A0). A box stopped on LEAVING stays awake only for a player inside the box. The M11 crowd of Hell stops only while Hell sleeps. Checked again every 200 ms. With one player, and with `sleepers=0`, as the original.
- "Ready" in the log is the number of active people and scripts; it also changes with distance and scenes.

| Run | What | Result |
|---|---|---|
| hc2 | M10, before the fix, player 1 on the 7th floor | ready 116 -> 35 |
| sl2 | M10, fixed, player 1 up | 114-116 stay awake |
| sl3, sl9 | M10, one up, then all up, then player 2 back in the lobby (sl9: final build) | awake; asleep (35-40 ready); awake again within 0.2 s. check.py ok |
| sl7 | M11, player 1 to Heaven, the others at the start | Heaven wakes, Hell is not put to sleep. check.py ok. **Nobody was in Hell** |
| sl8 | M02, start only | no sleep message came, so the rule was not used there. check.py ok |
| sl5 | M11 | not valid: the players fell through the floor at the chosen place |

Not tested: a player in Hell while another is in Heaven; M02's boxes; saving and loading while the casino sleeps. Known gaps: the memory of what sleeps is kept per save slot only until the game is closed; entering Heaven in M11 also switches off the fire and confetti effects of Hell for players still there.

- **Notoriety (read in guide and program):** one number in the profile (`notoriety=N` sets it for a test). Each guard's list per player takes it when the list is made. nt2 with 95: player 2's list has 95, speed 1.40, distance 1.50; player 1's had 0 only because the test set the number after his list existed. The tape (0x5C7220) clears the recording for the team and stops further recording. See nt4 and nt6 below.

**Level names, corrected:** M02 is You Better Watch Out, M03 Curtains Down, M04 Flatline, M05 A New Life, M08 Death on the Mississippi. Run sl8 (M02) was therefore You Better Watch Out.

## 25 December, later: laser and shots in first person (report 69), balcony (66), notoriety (68)

- **Cause (observed, lq1).** A player in first person has a pose of his own. Every other view or scene camera that sees him poses the body again, and what was drawn last stayed. The game measures laser and shot from the bones, so they came from the normal body: gun 24 degrees too high, muzzle 34 above the eye instead of 6 below it. The drawn gun looked right.
- **Fix (`ArmsNote`, `ArmsBack` in split.cpp; off: `fparms=0`).** At the end of his own view the bones are kept, and put back after the last view. Same for every weapon.
- **Guns handed out by `give` have no model** and point about 90 degrees away, also with one player. Their angles can only be compared with each other, not with the middle of the view. Real ones come from the menu (`pack=2`, then `pick 2`); only the Silverballer arrives that way in the test. ls1, ls2, lf1, lp3 and las2 say nothing about the laser.

| Weapon, first person | One player (ls3) | Four players, fixed (lr1, lr2) | Four players, before (lp6) |
|---|---|---|---|
| SMG | -90.8 / 120.4 | -90.8 / 121.0 | -89.1 / 49.3 |
| M4 | -91.9 / 123.5 | -91.9 / 123.5 | - |
| Shotgun | -92.4 / 156.6 | -92.4 / 156.6 | - |
| Sniper rifle | -92.3 / 177.9 | -92.3 / 177.9 | - |
| Silverballer, real | - | -2.4 / 0.6 (lq2) | 24 too high (lq1) |

(Degrees right / up of the middle of the view.)

| Run | What | Result |
|---|---|---|
| lq2 | M04, real Silverballers, four players, one sets off a scene | dot within 0.3 degrees of the middle, shots go to the dot; third person exact |
| lf2 | M03, SMG, two scenes set off by others | angle of player 1 unchanged through both; player 4, third person, exact while aiming. The scenes lasted under half a second |
| ja1 | M08, first person, players 1 to 4 jump the balcony in turn | each only himself |
| ja3, ja5 | the same in third person, players 1 and 2, then 3 and 4 | each only himself, up to the landing |
| nt4 | M04, notoriety 95, restart with 0 | all four lists 95, then all four 0 |
| nt6 | M01, player 3 takes the tape (order given by the test, not by the button) | counts for the team |

Not tested: a long scene with the fix; a one-player run with the real Silverballer; the bribe page. `ja2` is not valid (the test walked diagonally).

## 25 December, night: somebody dies in a cut scene (reports 70, 71, 72), audit of all level scripts

- **Scenes and conversations (`cut.h`; off: `cutdown=0`).** Neither asks whether anybody in it is still alive: with one 47 nobody can shoot during a scene. Checked every frame now: its player is down or dead, or somebody who took part alive was killed. Conversations end through StopDialog 0x6450F0, then DoStopDialog 0x644AB0. Scenes (guide: ZCutSequencePlayer, CCutSequenceList): the performers' list gets "CutSequence_End", the position is set behind the last part, and the camera goes off through the game's own order, so whoever waits for "cutend" (M06 Angelina, M09 wedding) is told.
- Who takes part: noted when the scene names its performers (0x5300E0, 0x52FB10), and whoever started it. The mark +0x88 is not set for them.
- Register a message by name: engine vt+0x78 takes FOUR arguments (name, 0, file, line). The fifth zero before it in the game's code belongs to the next call; with five the program crashed (cd4, first try).
- **Subtitles (off: `subown=0`; `subs=1` switches them on for a test).** ZOSD::SetSubtitle 0x6616F0; display +0x13 "there is a text" hides the lower part. One text for all views, now shown only to the one whose scene it is. A scene for everybody keeps it for everybody.

**Audit: what the missions note about "Hitman" in one place** (guide: all level controls and those scripts that name Hitman; `level.h`, off: `levels=0`; `zones.h`)

| Mission | What was wrong | Now | Shown by |
|---|---|---|---|
| all | A dead player's body kept a trigger area "occupied" for the rest of the mission: nobody could set it off again | dead players do not count (`deadzone=0`) | lv4 |
| M04 | "Dressed as therapist, patient, guard..." was that of whoever changed last | each player his own (+0x778, script functions 0x7F25A0 to 0x7F25B4) | lv4b |
| M04 | The rescued agent noted player 1 once as the one to follow | follows the player he deals with | not seen in play |
| M04, M10, M13 | "Is Hitman near?" of the therapy targets, the woman at the bar, the journalist measured player 1 only (ZCheckDistance, 0x78965C) | the nearest player (`distances=0`) | hooked (lv4b), effect not seen |
| M05 | Rigging the underwear or the barbecue only worked with the bottle in player 1's hands | any player's | lv5b |
| M09 | Priest's clothes and what door guards allow: of whoever changed last | each his own; the ceremony is offered while anybody is the priest, only he can do it | lv9b |
| M10 | Check in and the waitress vanished when somebody else changed clothes | offered while any player is dressed for it | lv10 (the marks; not walked up to her) |
| M12 | High Noon locked one player and could unlock another, the first stayed frozen | the one who was locked is unlocked | lv12; the crossed case was not provoked |
| M03, M06 | The rehearsal and the assassins' leader look at the clothes only of the first one to come in | of each one who comes in (`zoneagain=0`) | za3, za6 (the message; not in the right clothes) |
| M02 | Leaving by helicopter could play for one player only | for everybody | not run |

- Not a fault: M04 counts in +0x724 how many of the two boxes of the medical wing are occupied. A recount per player was tried and taken out: lv4b shows 2, 1, 0 as it should be.
- Left as it is: M11, the accident at the fire show can hit the player the arranger deals with instead of the one at the show (rare); M05, the FBI vans stop for good once a player has died (helps the players); M10, floor keycards work for the one who carries them; M03 and M04, a few marks for hiding dropped weapons.
- Death in a scene with "if anyone dies", mission failed, restart: no crash (cr2). `check.py` reports GONE in runs with a scene, because the body of its player is hidden meanwhile.
- New test steps: `tell NAME MESSAGE` sends a message of the game by its name; `wear` refuses things that are not clothes (it crashed the game).

## 25 December, day: one keycard for the team (`src/cards.h`), second comparison with the guide

- Lift buttons: level control slot 0x7AF07C (`CanHMOperateElevatorButton`). Card readers: `GetKeyCard` 0x5C7E40 (call 0x5C82B3); somebody else's card skips the swipe (call 0x5C83A1) and goes to `PerformValidOperations` 0x5C74B0. Doors: 0x5B6830 (call 0x5B8AEF). Checkpoint guard: script function 0x7F22BC.
- kc4: player 3 in the lift is offered two buttons, three as soon as player 2 has the card; the guard lets him pass. kc6: eight room doors, without a card "none", with player 2's cards all eight open. The locked door without a reader (0x5B8AEF): hooked, not seen.
- New test steps: `find TEXT`, `use TEXT`. An action with receiver 0 goes to its own object (guide: ZAction::AddAction).

**Second comparison with the guide: climbing, suspicion and notoriety, first person and aiming** (asked for by the owner; `audit26.h`, `split.cpp`, `gather.h`, `saves.h`, `pads.h`)

| What was wrong with several players | Now | Off with | Shown by |
|---|---|---|---|
| A guard only looked through the disguise of the one player he dealt with | he looks at every disguised player he sees (`LookOver`; guide: OnObjectVisible, PC 0x63871B) | `inspects=0` | in7: two guards on player 1's list while both deal with player 2; one without it |
| Rescue button while player 1 hung on a pipe or jumped: the others landed in mid-air | they come to where he last stood | | rs3 |
| The wardrobe a player hides in vanished for everybody | only in his own view | `closetview=0` | cl2 |
| The small event picture went away for all when one used scope, binoculars or map | only in his own view, and not over the shared map | `pipown=0` | sw4 (scope; binoculars, talk and map not looked at) |
| The scope hardly ever swayed with a controller (it waited for mouse steps) | sways with the stick beyond 0.7 | `sway=0` | sw1: 1.0 up to 10, then back down |
| Player 1's mouse speed and "invert mouse" also turned every controller | controllers are free of them | | not run with other mouse settings |
| "He slipped past the gate" was put on the wrong player | on the one who did | `gateblame=0` | not seen |
| Notoriety, "is he recognised": one roll a second for all four; warnings for trespassing and lock picking once for all | each player his own | `ownrolls=0` | values found in M01 (cl2), effect not seen |
| Somebody right in front of one camera vanished for the others too | only in that view | `closeup=0` | not seen |
| Player 1's open map kept others from putting the scope away | each his own display | | not seen |
| Saved while player 2-4 climbs: loaded hanging in the air. Loaded while player 1 climbs: he lost his hold | saved where he last stood; player 1's hold given back | | not seen (an ordinary save and load: sl26) |

- Event picture: both its cameras must be off for one view: its own is on while +0x1BC and not +0x691, the frame's is at +0x1E4 (flag 0x20). SetOverrideScissor is never read on PC (sw1 to sw3 failed on that).
- Checked and the same as in the guide: movement of each 47, all camera modes, crosshair, zoom, needles, wire, laser; run, sneak and weapon distances, suspicion bar, witnesses, tape, notoriety after a mission.
- Left alone: two players taking the same body within half a second; the second lock picker walking away resets the first; two bodies into one container at once; stick turning speed (there is a slider).
- Test settings: `inspectlog=1`, `swaylog=1`. A disguise is only seen through from close by: beyond about 2.5 m nothing happened in M10 (in6).
- Regression: reg26 (four players, random buttons, M04, 59 to 60 fps), sl26 (save and load).

## 25 December: third audit, whole code and every mission

Six read-only passes (missions M00 to M03, M04 to M08, M09 to M13, characters, display and cameras, saves and contracts), each finding checked again in the PC program before anything was changed.

| What was wrong with several players | Now | Off with | Shown by |
|---|---|---|---|
| Saving while player 2-4 carries something that belongs to the mission (diamond case, a guard's gun): after loading it was a copy the mission does not know. In M10 "Escape" would then read a missing object (0x6C3D8B) | the very same object stays in the save and goes back to him, also into his hand; if the case is missing all the same, the mission ends without reading it | `missionitems=0` | si0 (old: objects gone), si2 (the same objects back). The exit of M10 itself was not played |
| After loading, everybody counted as dressed like the last one who changed (M04, M09, M10, M12) | kept per player and save slot | | not seen |
| M09: "perform the ceremony" often not offered: every message was judged by the clothes of whoever's turn it was, and only the first one in the area was looked at | only "clothes changed" (0x81F) is personal; each one who comes in is announced | `levels=0`, `zoneagain=0` | pr2 (marks and announcement; not up to the wedding) |
| M03 cloakroom guard, M08 waiter, M11 party arranger, M12 marine entrance looked only at the first one in | at each one | `zoneagain=0` | the same code as pr2, these four not run |
| M03: the worker at the winch did not notice the bombs of players 3 and 4 (two boxes, one bomb each) | a box follows the bomb that lies in it | | wb3 |
| M04: the guard of the metal door blamed the player he dealt with for the stolen keycard, not the thief | the thief, if he sees him (0x8A1) | | kg1 |
| M04: no change of music when a reader was opened with somebody else's card | as with one's own | | not heard |
| M11: thrown knives of the assassin hurt only player 1 with friendly fire off | hurt everybody | | not seen |
| M09: a dancer with nobody near for a minute could stop the game | the clock waits | | not seen |
| Contracts stayed on after being switched off, or with one player | off | | co1, one2 |
| A second conversation left the first player locked | the first one ends | | did not come up: the receptionist in M10 waits by herself (tk3) |
| The body of a dead player still kept some places occupied | a living player is asked about | `deadzone=0` | not seen |
| Harmless passers-by: every second entry of the list of those just told off was skipped | all | `everybody=0` | not seen |
| Heartbeat while aiming through scope, binoculars, keyhole or from a wardrobe: read at the wrong place for players 2-4, missing with one player | as in the guide | | not seen |
| The small event picture: pause menu and inventory counted against each other, it could stay away | separate | `pipown=0` | it1 (pause), wb1 (inventory): back at 0 |

- Keycards in every mission (`cards=2` is the default now): seen in M03 (kd8), M04 (kd4), M08 (kd3), before in M10 (kc4, kc6). Other missions: the same four places, not run.
- Reported by the passes and wrong: "ranks forget deeds after loading" (`left.h` keeps them).
- Suspected then, settled on the same day: last section.
- Two mistakes of the first version, found by the tests: P[1].ref is still 0 before the players are made (si1), and the two messages are fixed numbers, not names (pr1).
- Regression: reg27 (four players, random buttons, M04, 59 fps on average, lowest 54.6), si2 (save and load with four).
- The crash of 10:05 on this PC was a wrong call of `tools/play.sh` without a mission; the script refuses that now.
- Test helpers: `take NAME hand`, `winchlog=1`.

## 25 December: general improvements

Asked for by the owner after a look through the whole code; five points chosen, all observed in runs unless noted.

- **Version.** First line of `splitscreen.log`, every crash report, and bottom right on our option pages (vr1): time of the build and commit, "+" if made with changes that were not committed (`Version()`, `tools/build.bat`).
- **Older logs.** At the start the last log goes to "older logs", named by the time it ended; the newest ten stay (sf1: 12 planted ones and an old `splitscreen_before.log`, ten left, a file with another name untouched).
- **Extras that fail** (`extras.h`). Names, rank, notices, contract display, pointing, controller hints, inventory list, our panels, pause line, results columns, live map and vibration each run inside a guard: the fault is written down, the current player is put back, that extra stays away until the next level. sf1: rank, names, live map, vibration, pointing and the lettering failed on purpose (`break NAME` in a script), the game went on with three views, no crash report. Not covered on purpose: the game itself and what the mod does for it. `extras=0`: nothing is caught.
- **Standard check** (`tools/key.sh`): save, restart, contracts, cards, extras, buttons; `package.sh` packs nothing else than a build that passed it. Its test for saving was tried on the log of the old fault (si0) and fails there, as it should. "restart" is the players' report 61 (Flatline, three dead, then a restart): no crash here (rq1 too), so the crash on the other PC is still not explained.
- `check.py`: "WRONG TARGET" no longer counts for the camera of a dead player; it floats freely between bodies that lie close together (rq1).
- Speed after the change: key_buttons 60 fps on average, lowest 59.2 (M04, four players, random buttons).

## 25 December: the source tidied

Asked for by the owner. Five steps, one commit each; the mod does the same as before.

- `split.cpp` (1470 long lines) is cut up by topic; what these notes call "`X` in split.cpp" is now in one of the files listed there (`grep -n "X(" src/*.h`). The list in `split.cpp` has a line about each file.
- One style, one statement per line, comments at most 130 wide (`.clang-format`, `tools/format.sh`). About 4,050 lines became 23,850; `git blame` for older lines: `git log -S`.
- Test code in `src/test`. What the mod itself needs from it went to `people.h` (`Dead_`, `People`, `Carried`).
- Removed: six unused names, 43 throwaway scripts `tools/q*.py`, `tools/untested.sh` (all in the git history).
- **Proof** (`tools/same.sh`): the compiler's listing before and after, compared by name: 1547 functions, all the same. One exception, looked at by hand: `hRate` no longer reads a value that nobody used. The DLL file itself differs, because the compiler orders data by file names.
- `tools/key.sh` on the tidied build: all six checks passed.

## 25 December: death, cut scenes and restart read through; the suspected faults settled

Asked for by the owner ("without extra testing"). Read: everything the mod does when a player dies, a cut scene is cut off or a level restarts, next to the guide (ZHitman3 Die, death sequence, AbortDeathSequence; ZFriskBox; the level controls and scripts named below).

**One real fault on the way: a dead player's body flew up through the level** (`rest.h`, off: `bodyrest=0`).
- Seen in fs4, fs5, fs8 and fs9 (M11, player 3 dies, the others play on): from the end of the death animation on he climbed about 1,360 a second without end.
- Cause, measured picture by picture in fs9: a limp 47 is put half his height above his own hip (ZHM3MovementDead::Move, PC 0x61B910), and the hip comes from the list of drawn figures. He was in no view and so not in that list (number 0); then the game takes the hip of the standing pose, 97.5 above his feet. In the original the mission is over by then.
- Now he stays where he is for as long as he is not in that list. Seen: fs10 (stays for 6 s; drawn again when player 1 comes; settles; stays when player 1 leaves), fs11 (picture: he lies on the landing, a guard finds him).
- Two wrong tries before that: "rises by the same amount" (would also hold a body in a lift) and "bones unchanged" (there are no bones at all then).
- `tools/check.py` now fails a run in which a dead body climbs.
- **Crashes 61 and 63:** both came after players had died, so this may have to do with them. A guess only: it is not known whether the others were still playing then, and no run crashed, with or without the flying body.

**Restart itself: nothing else found that could explain those two.** Derived from code:
- Every pointer the mod remembers that `LetGo`/`ForgetAll` does not clear is refilled before use, tied to `g_changes`, or used within one picture only.
- The lock of the game's speed (0x443320 / 0x443330) is counted correctly by `CarryOn`; it is reset at every start of a level.
- "RemoveBaseGeom" at death only makes the game list the figure anew for the next picture. The four player slots (+0xA20 to +0xA2C) lie in the game data, which is made anew with every level.
- `P[z->who]` in zones.h is never player 0. In the scripts nothing listens to HITMAN_DEAD.
- For about four seconds after a death the pause menu does not open (seen in dl1); that is the game's own rule.

**The suspected faults**

| Suspected | Result | Off with | Shown by |
|---|---|---|---|
| Search at a gate interrupted | real. The gate notes one searching guard for the level (+0x69A0) and only the end of his search takes it back. A guard who never got to it (knocked out, order lost) switched off all searches. Now the note goes when he is not awake, or awake and not searching (mark 8 at +0x290 of his script), for 150 pictures | `gatefree=0` | gl2 (`gatelose=1` loses the order: free after 2.5 s, the same guard gets it again) |
| M08, guard of the key; also the captain, M03 painter and carpenter, M12 tourist | real, twice. "Your thing was taken" (message 0x823) was held against the player he dealt with; and "who has my thing?" compared only with that player. Now he goes for the one who took it if he sees him, and turns to the one who has it | `thief=0`, `hasit=0` | kg4, kg5: the message arrives, he does not see who it was, player 1 is not blamed. Not seen: that he goes for a thief he does see, and that he turns to the one who has it |
| M11, fire on the stage | real. The arranger orders the player he deals with to die, wherever he is. Now it is everybody who stands in the fire (trigger KillBox) and nobody else | `firewho=0` | fs4 to fs11 (`firetest=1`): the order names player 1, player 3 stands in the fire and dies, player 1 is spared |
| M13, human shield | fine: only player 1 lies on the table, and that is the only place that starts it | | read |
| Loading a save made while player 1 was down or dead | down: he came back with 0 health, neither alive nor dead (the save does not hold the last stand); now he gets 1. Dead: fine | | dead: dl2 (player 2 pauses, saves, loads; 1 stays dead, 2-4 as before). Down: not seen |
| Hideout with several players | fine: the only thing done with "Hitman" is laying out the double pistols, before players 2-4 exist | | read; hide4 before |

- "He slipped past the gate" was logged in every picture while somebody stood in a gate he may not pass (1,304 lines in 20 s, gl1); now once in five seconds. The game does say it every picture, that is right.
- Test helpers: `turn @player3`, `keysof=2` (whose controller presses the menu keys), `gatelose=1`, `firetest=1`.

## 25 December: a crash at the restart, seen here for the first time, and its cause

The standard check `key_contracts` (M06, two players, the level starts again) ended with c0000005 at 0x44D29E, writing to address 4. It had passed many times before.

- **Cause (read and measured):** at every start of a level the game takes two blocks in one piece each: the whole zip of the mission (M00 52 MB, M11 52, M06 51, others 39 to 50) and all textures (M11 96 MB, M00 92, M06 and M05 90, others 73 to 87). HeapAlloc at 0x44D28F gives nothing when no free piece is that large; the game stops on an int 3 and then writes there all the same. The program has 2 GB of addresses. In the crash 862 MB were free, but the largest piece had 126 MB before the level was left, and less than 93 when the textures were wanted.
- An ordinary run (bb3) had 124 MB for these 93. So it hangs on luck, on what else is loaded (DXVK, graphics driver, overlays) and on how long one has played.
- **Fix (`bigblock.h`, off: `bigblock=0`):** 56 + 104 MB of addresses are set aside when the program starts and only these two blocks get them.
- **Shown:** `bigsplit=88` cuts the free memory into pieces of at most 88 MB before the restart. bb4 with `bigblock=0`: the same crash, same address, same amount. bb5 with the fix: the level starts again, both players there. `key_contracts` now always runs with the pieces.
- **The owner's crashes** ("almost always after a restart or a level finish", 23, 61, 63): this fits, but it is not proven. A crash report of the other PC would show it: `CRASH at 0044d29e`, or `NOT THERE` in the log of a newer version. If a report names another place, it is another fault.
- Smaller blocks (models up to 24 MB) are not set aside. The log says for each big block how large the largest free piece was.

## 26 December: tidied up

Asked for by the owner. The mod itself is unchanged; the package of 25 December, 13:24, is still the newest.

- Deleted: test runs up to 25 December, crash reports of our own tests, old test builds, working copies of the source, stage copies in `local` (in git as `stage*`). The names of runs in these notes stay as a record.
- The builds the players had before there was `out/released` are in there now (`2026-12-24_b2e8b4a`, `_423de93`, `_78430e5`; the first without a list of functions).
- Tools removed: `asm.py`, `clean.sh`, `dump_image.py`, `launch_probe.py`, `steam_check_diag.py` (first day, replaced by `hbm.py` and `launch_trace.py`). `play_two_view_test.bat` is now `Play test copy.bat`.
- One branch, `main`; `turns`, `additions`, `menus` and `untested-scenes` were contained in it. `join` was taken out too on the owner's wish and is kept as a file in `local`. Documents are in `docs`, `PLAN.md` is gone, what was still open in it is in `DECISIONS.md`.

## 26 December: public, check for updates, reporting a problem

- **The repo is public** (owner). Before that the whole history was searched: no mail address, passwords, game files, decompiled code or logs in any version; the first name of the owner stands in folder paths.
- **Check for updates (`update.h`, option "Check for updates", on).** GitHub's `/releases/latest` leads on to the newest release; its tag holds the time of the build (`tools/release.sh`), compared with `Version()`. Asked once at the start on a thread of its own, the answer is only that address, nothing is downloaded. Seen: upd1 (`updatetest=1`: message in the main menu and the profile pages, 1280x720; GitHub answered within half a second). Without internet: "no answer" in the log, derived from the code, not run.
- The option is a slider with "Off" and "On", not a box to tick: the game has only so many pictures of boxes (`hPicture`).
- **`install/Report a problem.bat`**: newest four crash reports and older logs, `splitscreen.log`, settings, kind of PC, one line of what happened, as a zip on the desktop. The Windows name is taken out of text files, not out of a `.dmp`. Tried on a made-up game folder: right files, nothing else, name replaced; without a log it says so. The two questions at the end (open the page) were not tried. For tests: `HBM_REPORT=` folder for the zip.
- **Released:** `package-2026-12-26-1353`, all six standard checks passed. The first try failed in "restart" only because the game took 44 s to start (usually 13 to 18, before the mod had anything to do) and the time ran out; the restart itself was right. The check has more time now.
- **Seen against the real release:** pic5 (`updateold=1`) asked GitHub and showed "26 December 2026"; with the option off nothing is asked (updoff). For a few minutes after a release GitHub still gave its old, stored answer to that address; the mod then says nothing.
- **Pictures** in `docs/pictures`, made with the script bot at 1920x1080: pic2 (M05, four), pic6 (M05, three with live map), pic4 (M06, contracts), pic7 (menu). Names and colours for a test run: write `options_test.ini` and start with `keepopt=1`. The profile page shows the owner's profile names: not for pictures.

### Live map, ties, names on the map, other file names (26 December, afternoon)

- **Flicker of the live map (74; `livemap.h`).** `CIngameMap::UpdateMapPosition` (0x664C40) with a new size shows the zoom frame (map +0xE8) and sets the progress (+0x27C) to 0; `PositionUpdate` (0x667050) hides it when the progress ends. A second call with the same size sets the progress to 1 at once, so it was never hidden. The game's own controller code sets 0.99999 after each call (0x6678F3) and has no such trouble. Now the size (+0x278, limits +0x238 and +0x244) is written before the call: no zoom, no frame, no zoom sound. `livezoom=1`: as before. Refuted on the way: colours of areas, the picture filter (not run for this view), depth of the sheets (a nearer near plane changed nothing), camera (it stood still while the tint changed).
- **Markers (76; `onmap.h`).** 0x663F36 in `DrawIcons` (0x663B80) writes the colour of a kind into each marker; kind 10 = 47. `mapicons=0`: green.
- **Names on the map (77).** Call 0x664156 in `DrawText` (0x664000) works out how far a text hops up; the distance to the name below is added there. `mapstack=0`: off.
- **Ties (73; `suits.h`).** The cloth's picture (stage 0) is dyed evenly; the stripes also lie in the picture of what shines (stage 2, one byte per spot, 71 on the tie, 8 on the jacket), which gets the jacket's value on the tie.
- **Other file names (75; `stand_in.h`, `forwards.inc`, `split.def`).** Observed: Windows takes `dsound.dll` (asked for by the game) and `winmm.dll` (by `binkw32.dll`) from the game's folder, and at that moment the program is already unpacked, so the one call of DirectInput8Create (0x44F1A6) can be caught. What is asked of the file goes on to Windows' own file of that name. If the program were not unpacked yet, the log would lack "build ok".
- **Tests that stop at frame 0** (pic2, key_extras, key_buttons): the window lost the front while the level was loading; the first picture comes the moment it is back (foc_old with the released version, foc_new). `run_test.py` now brings it to the front after 6 s of waiting.

## 26 December, evening: other mods, fourth audit, faults of the original game (the game was not started for any of this)

**Other mods for this game (their GitHub pages; Nexus and PCGamingWiki do not let programs read them):**

| Mod | What it is | What it means here |
|---|---|---|
| [hbm-coop](https://github.com/OrfeasZ/hbm-coop) (October 2026) | two players online, installer only, no source; as `dinput8.dll` | adds a second 47 like ours: never both. The installer refuses. Its reports are worth reading: same kinds of faults |
| [Requiem](https://github.com/Stenda-Group/Requiem) (December 2026) | picture, HD textures, wider view, outlines, 3D sound, mods of its own; loaded as `nvCPL.dll`, brings a `dsound.dll`; no licence named | never tried together; the installer says so. Its source led to the collision fault below |
| [RouletteBM](https://github.com/Stenda-Group/RouletteBM), [Blood Money Roulette](https://github.com/getrogamer/blood-money-roulette) | random contracts for one player | the competition for our "contracts alone" idea |
| [Blood Money Timing](https://github.com/getrogamer/blood-money-timing) | game at 60 steps a second, picture faster | see "timing" below |
| [GiveAll fix](https://github.com/96dot/HitmanGiveAllFix-Fork), [ZombieFix](https://github.com/azeeeee/HBM_ZombieFix) | bigger stores for items and moves | ours are three times as big since 24 December (`pools.h`) |
| [ReHitman](https://github.com/ReGlacier/ReHitman), [BMEdit](https://github.com/ReGlacier/BMEdit) | the game taken apart, level editor | names and addresses |

- **The crash at the start of a level is the original game's.** Report 27 of hbm-coop (Windows 7, with and without DXVK; "the old problem of crash at the newspaper screen") has three logs that end at 0x44D299 with esi = 05A5C8A0 and 05732040: the bytes wanted, 90 and 87 MB, the texture block of a level. The same place and cause as ours of 25 December, so `bigblock.h` covers it.
- Report 11 there: throwing a mine with a suitcase in the left hand stops at 0x60E3A2 (int 3: something is still in a hand that should be free). Not looked into here yet. Report 23: people do not react to the second player at a keyhole. Not checked here yet.
- The guide has moved on from 502fcd8 to 263a37c (fetched, our copy not changed): custom levels, and saves refused when they were made with another loadout, because loading them crashed. Whether the PC version does that too is not known.

**Fourth audit (two fresh readers, every find checked in the code). Changed, compiled, not yet run:**

| Fault | Now |
|---|---|
| Syringe counts of players 2-4 were not in a save | kept per player (`SyringesKeep`, `SyringesBack`) |
| Contracts: a guard's shot that killed the target counted for whoever had hurt him before | nobody's (`CHit::other`) |
| Contracts: level left while "... wins!" was up: next race began with the winner at full points | points start again |
| Contracts: a target of the mission stayed marked after having been drawn in an earlier round | only while he is dead |
| Contracts, own targets: kill while another player's score is shown was lost; old deeds counted for accidents; target swapped beside a player | all three put right |
| Contracts: pausing ran down "Any method after"; "Own target" or "Elusive" switched during a hunt left marks behind; one single allowed method could still give "Any method" | clocks stand still, new targets, drawn among the allowed ones only |
| List of line sounds never emptied (32 places) | emptied with each level |
| Controllers without SDL not read when Windows has run for more than 25 days; button page deaf when that player's controller is off | put right |
| Installer: put back a `d3d9.dll` the player had deleted; lost track of its files when a copy broke off | remembers both (nine steps on a made-up folder, all right) |
| Report tool: Windows name stayed in when the user folder is called differently | both names taken out (tested) |
| Texts promised look speed, own buttons and inventory without pausing for one player | say "two or more" |

Left: View and Menu pressed a moment apart may open the pause menu first (needs a real controller); whether a guard who is dead still gets a turn (`hGuardUpdate`) was only a guess.

**Options in sub-pages:** Split screen > Names and colours, Team rules, Views, Controllers; Contracts > Allowed methods; Enhancements > Picture, Menus and display, Gameplay, Bug fixes, Controllers. Pages are lettered now (`SplitScreenMenuA`). The keys in `options.ini` are the same. Not seen in the game yet.

**Faults of the original game, checked in the PC program:**

| Fault | Place | State |
|---|---|---|
| Collision stays off after a broken off climb through a window: 47 falls through the floor | 0x526FA0 | fixed (`fixes.h`), not run |
| Best lock pick ignored by whoever owns the cheaper upgrade | 0x5B58D5 | fixed, not run |
| A replay with less notoriety but a worse rating replaces the record; expenses above income count as four billion | 0x6AF099, 0x6788A4 | see below |
| Bribes can be bought without the money | 0x6786F0 | see below |
| **Timing by frames instead of time:** disguises are seen through half as fast at 60 pictures a second as at 30 (0x5BD19C), locks open faster (0x60EEB4), guards calm down faster (0x63DF7C), aim follows a moving 47 closer (0x5EB80B), thrown things fly farther (0x60E510), falling things hurt less (0x5BAAC0) | | see below |
| Bars of M06: no music of their own while a piece of the mission plays, no alarm music in the rock bar | seen in run mus0; the piece itself is NOT lost on the PC, as the guide says it is | option "Bars keep their music" (`hPlace06`), run mus1; alarm music in the rock bar from the code only |
| Dead people moan | the moan comes only from the script's StunnedState; not seen in runs moan0 and moan1, where the guard never became unconscious | not proven, no option |
| Blood stays on changed clothes | the marker `m_bBloodyDress` is asked for but never set in the guide's code | not a fault that can be seen |

**Then built as options (owner: "add options to fix it"; written and compiled on 26 December, NOT run yet):**

| Option (key) | How | Look at when testing |
|---|---|---|
| Game timing (`fixtime`; `timing.h`) | nine places in the program get numbers of ours, worked out once a frame from its length (the tenth in the list belongs to the next but one row), lock and falling things have a function of their own; "Original" puts the game's bytes back. At exactly the chosen rate nothing differs. The console plays at 30 and shows menus and the map at 60 (guide: `ZHM3LevelControl::Init2`, `ZRenderPS2::Flip`). The first version of the throw was wrong (2.4 times too far at 144): what looks like a force is the way of the first frame | log line "timing: 10 of 10 places"; disguise, lock and throw at 30 and at 60 |
| Bribes need enough money (`fixbribe`; `fixes.h`) | before the page takes the money, a box that costs too much is unticked, a line says how much is missing, the page stays open | bribe page with an empty account: `fix: 'BribesPolice' costs ...` |
| Keep the best mission result (`fixbest`; `fixes.h`) | the run with the higher earnings is kept as a whole, with the lower notoriety of both. The bribe page writes the last run over the record once more (0x6788A4), so it had to be put right there too | replay a mission worse, look at the profile. **Back up the profile first** |
| Field of view (`fov`; `FovBy` in `camera.h`) | camera modes 1 (over the shoulder) and 2 (own eyes) only, together with the planes that decide what is drawn; also with one player (`SoloView`) | edges of the picture: missing walls; arms in first person |
| Bodies falling at once (`bodies`; `ragdolls.h`) | the PC version has 12, not 4 as on the console (0x7FD5C8). Up to 20 of ours are lent out once those are in use | big fight, log "bodies: 13 fall at once"; next level; save and load |
| Keep names apart (`apart`; `TagsApart` in `names.h`) | the lower name stays, whoever overlaps moves up a line. Tried outside the game with 200,000 random groups | four players close together |

A save made while more than 12 bodies are falling would crash the game WITHOUT the mod (it does not check whether it got one, 0x470DDE). Very rare: they only count until they lie still.

## 26 December, late evening: reports 78 to 83 (written, NOT run: Steam was closed)

- **Live map opens for nobody (`livemap.h`, `g_mapMute`; off: `livemute=0`).** `OnWindowOpen` 0x667C60 lets go of the trigger (0x62DE60), locks 47 (slot 0x650), tells the interface (0x670830, which also blocks the menus for 0.4 s afterwards) and wipes the subtitle (0x660190); `OnWindowClose` 0x6647E0 the other way round. All left out while it opens or closes for nobody. Observed from the code only: what exactly was cancelled for players 2 to 4 is not proven; check with somebody strangling, dragging and holding a throw.
- **Back at once after a menu:** waits 0 instead of 1.5 s, and no longer for what player 1 is doing. It still closes for pause and briefing: a save with the map window open was never tried.
- **Edges of the display (`FreshEdges`, `display.h`; off: `edges=0`).** `m_bFirstDraw` (+0x10): edges +0x8BC are worked out once (0x439D40 with the camera's own lens). Now again whenever the lens differs. Also matters for the option "Field of view". Log: "subtitle in the view of player".
- **Subtitle wiped by others (`hSubWipe`, `cut.h`).** Map 0x667CEE and end of a conversation 0x5DF435 wipe the one line there is; not any more if it is another player's.
- **Gloves and shoes (`suits.h`, option `gloves`).** Gloves: jacket picture, left half, above 0.44; shoes: trousers picture, right of 0.79, above 0.505, soles below. Seen in the pictures of run tie2. To check: closed jacket (`_TORSO`), hands in first person.

Test plan, each short: (1) three players, live map comes while each of them does something, briefing opened and closed; (2) a scene with subtitles (`subs=1`), three and four players, once with `edges=0` to prove the cause; (3) gloves and shoes with open and closed jacket and in first person; (4) death page with two, three and four players.

## 26 December, night: reports 78 to 84, run

- **Endings are films (observed).** M01, M02 (helicopter), M03, M11 play `Movies\M01_esca.bik` and so on; the game stops everything else meanwhile. The two causes derived first (player 1's camera coming on when a map closes; always player 1's body) are therefore **disproved for these endings**. The code stays, it is right for scenes inside a level: `FilmKeepsView`, `FilmViewBack`, `g_filmAs`, `Leaver`; `allscene=0`: as before.
- **"Mission failed" came up empty (observed, fixed; off: `failwait=0`).** ZHM3LevelControl::MissionFailed (PC 0x6ABF00) opens its menu without looking for an open map. With the map window open the frame appears, its title, words and buttons do not. `FailTick` closes the map, the page follows two frames later.
- **Long subtitles (observed, fixed).** FormatText (PC 0x554E40) breaks a line by the letters' own widths, the drawing adds the space between them (GetKerning), about a sixth more here. On a whole screen nobody sees it. `BreakAt` works out the width for each text. The width lies at +0xA4 of the text, the text at +0xA0, the font at +0x98.
- **The live map and menus.** My first version of 78 put the map back at once and so blocked every menu; it now waits 40 frames after somebody asks for a menu (`g_laterAt`).
- **Rating.** What a mine sets off in turn now belongs to its owner (bombs.h, hits.h). `nobody=1` (test): a policeman hurt by nobody.
- **Which scenes have subtitles of their own:** only M00, M02, M03 (part "ShowSubtitle" in the level file). Test: M03, `opt skip 0; p 2; film 1`, `subs=1`. Talks: M04, `goto -6232 -480 -2060; use TalkToCIAAgent`.
- **New test steps:** `hands` (what he holds), `press rt 3 0 on` (the next step comes at once), `kill` (the player dies; `die` is for other people), `press lb` is the map, `press back` the briefing. No `done` at the end of a script for `ends.sh` if the results page is wanted.

| Run | What | Result |
|---|---|---|
| rat1; end3old, end3new | M01 left directly, 4 players; 3 players with live map, released and new | the film plays whole, full screen |
| film1, film2 | released: player 3 leaves with a real A; player 2 presses A during the film | 14 s, not cut short |
| rat4, rat5, rat6 to rat8 | coin and mine; mine that hurts; hurt by nobody | 0; counts for its owner; 0 0 0 0, team 5, with the reason |
| wire0, wire1 | fibre wire held while the live map appears | let go; held |
| sub1, sub2 | briefing with the live map | did not open (my fault); opens, map back after 0.2 s |
| sub4, sub5, sub6 | M03 scene, 4 players new and released, 2 players released | subtitles only for whoever is in it |
| talk3, talk6 | M04 talk, long line, released and new | last word cut off; whole |
| fp2, fp3, fp3c, fp4 | player 2 dies: 2 players; 3 before; 3 after; 4, player 3 at the map | right; empty; right; right |

## 27 December: the options of 26 December, run

| Run | What | Result |
|---|---|---|
| opt1 | step `faults`: floor | fix off: after the next climb not solid, count -1 (the fault itself, shown for the first time here); fix on: solid, count 0. The game's functions were called directly, no real climb broken off |
| opt1 | step `faults`: lock pick, 200 locks each | none 141 tries, cheap one 106, best one 70, both: 106 without the fix, 70 with it |
| opt1 | field of view 100, 110, original, four views | wider, display stays in place, back to normal |
| opt2 | names of three players in a row, 110 degrees, first person | stacked, readable |
| opt1, bod1 | bodies 12; 32, 40 people within a second | never more than 12; 32 at once, no fault; back to 12 fine |
| bri2 | bribe page: new identity for 200,000 with 150,000 | "Not enough money: $50000 missing", box unticked, notoriety stays 80 |
| rat4 | best result: mission 3 before 470,000, now 150,000 | the old one is kept |
| t60o, t60t, t30o, t30s | three coins each, how far | original at 60 pictures a second 328, "Like 30 fps" 292; at about 27 a second original 331, "Like 60 fps" 344. The setting acts in the right direction; single throws differ by 30, so that it is exact is only known from the code. Clothes, alarm, aim, falling things: by the code only |
| men1 to men3 | all pages of our options from the main menu | right content, back lands on the right row |

- Bribes exist from the second difficulty on only. Prices written into memory before the end of the level are gone on the results pages. `tickbribe=1` (test) chooses the new identity when "Continue" is pressed.
- New test settings: `fps=30` holds the game at that rate at most; steps `faults`, `money N`, `prices N`.

## 27 December, night: whatever asks for "the" 47 (reports 88 to 90)

Owner's rule: anything that asks for one 47 has to work for whichever player it is about. Mission numbers and names (the game's own list): M00 Death of a Showman, M01 A Vintage Year, M02 You Better Watch Out, M03 Curtains Down, M04 Flatline, M05 A New Life, M06 The Murder of Crows, M08 Death on the Mississippi, M09 Till Death Do Us Part, M10 A House of Cards, M11 A Dance with the Devil, M12 Amendment XXV, M13 Requiem.

| Where | Fault | Now | Runs |
|---|---|---|---|
| M12 Oval Office (`src/scripts.h`, `PassedOn`) | the level script tells the assassin "begin" without a name; he takes the player he last dealt with | the order carries on with whoever opened the door (`passon=0`: old) | ov_old2 shows the fault; ov_new p1, ov_n2 p2, ov_n5 p4 |
| Lock of controls and menus (`src/locks.h`) | 47 number i is locked, but "menus off" goes to whoever's menus are loaded, and stays | the lock runs as that player (`lockown=0`); menus left off with free controls are freed after 3 s (`lockcheck=0`) | the same runs, step `scenecheck` |
| M12 metal detector (`src/scripts.h` `CheckOwn`, `src/guards.h` `ScanTurn`) | the checkpoint's marks "just came in" and "inside" exist once; the first player uses them up | marks per player (`gatemarks=0`), one search after the other (`scan=0`); an alarm that comes a frame before the mark waits for it | met_two fault; met_1b one player as measure; met_w2 the second one's turn; met_w3; met_past player 1 past it, 2 and 3 through it |
| Rain (`src/rain.h`) | four lists of drops per picture, used up by the first view | counted anew per view (`rainall=0`) | rain_o, rain_n |
| Places for bombs, M00 M03 M04 M06 M09 (`src/any47.h`) | the bomb is noted once per place: the other player's bomb, or none at all (would be a crash) | whoever places it is asked again first | plb_n in M03: players 4 and 3 each their own. The old fault was read, not run |
| M12 bomb in the west wing (`src/any47.h`) | throws player 1, wherever he is | the nearest player | bomb_t: player 3 |
| Person used as a shield (`src/any47.h`) | bent to the back of "the" 47 | of whoever holds him | see below |
| Guard waits where a climber comes out; people who break off when 47 comes near; people silent once "Hitman" is dead; a body is bagged while somebody drags it (all `src/any47.h`); M04 cup of coffee (`src/film.h`) | player 1 or whoever is loaded | the player it is about | read and built only, not proven by a run |

- `any47=0` switches everything in `src/any47.h` off.
- Test: `scenecheck TEXT` and `deal NAME` (steps), `msglog=1 msgto=ray` (messages and states of scripts whose name contains that). Teleporting straight into a zone makes the zones answer in another order than walking does: walk in (`turn`, `walk`).

## 27 December, night: autosave, timer, cheats, random loadout (reports 91 to 94)

- **Profile in memory:** link = `*0x81F83C + 0xA58`; the file (0x5E90 bytes) starts at link +8: name[64], then at +0x40 four headers of 0x16F0 (guide `sHeader`, offsets as there), slot in use +0x5C04. Money +0x34, notoriety +0x38, things available +0x30 (count) and +0xDE0 (0x20 each: type, bullets, upgrades u64, for sale u64, in the suitcase).
- **Autosave** (`src/autosave.h`): the first window of the scene `saveandcontinue` becomes the game's own saving window. SaveProfile = slot 0x7A18C0 (0x675600). The original never looks whether the file was written (as2) and crashes if it cannot be opened (as5): now checked first, read back, compared, up to 8 tries. `savefail=N` blocks the file N times.
- **Timer** (`src/clock.h`): 1/1000 s at `*0x81F820 + 0x48`.
- **Cheats** (`src/cheats.h`): marks lie in bytes of the profile the game leaves empty, so they also survive a save during a mission. hSaveProfile takes them off before writing and puts them back. ch1: 277,000 before + 550,000 earned = 827,000 in the file, 17 things as before, although 99,999,999 and 38 were shown. God mode = 47's own slot +0x580: chd3 no damage from 9 shots, chd0 (off) dead. IncNotoriety 0x6AFCF0, upgrades option asked at 0x67E6D8 and 0x67EAA5, IsCompleted for the mission list at 0x68AC3D.
- **Random loadout** (`src/kit.h`): InitializeLevelLinking 0x5FEA50 equips each 47 from the profile's list; only while it runs the weapons in the list are the drawn ones. Large weapons go into the crate where there is one (kit1: Sako, Dragunov and Browning have no case on the PC). A weapon carried out goes into the collection through 0x6B08F0 (three calls); drawn ones do not. `seed=` makes the draw repeatable. M03 has no knife with a model.

## 27 December, night: scenes of every level (report 95)

Films are set off by the step `film N` for player 2, 3 and 4 (`skip=0`: full length), talks by player 3 with player 1 beside them. `scenecheck` notes for everybody: controls locked, menus off, inventory off, during and 15 s after. "Free" = nobody but the one in the scene was locked, and nobody afterwards.

| Level | What | Fault | Now | Runs |
|---|---|---|---|---|
| M00 Death of a Showman | gate guard, Swing King | bomb place noted once for everybody | `any47.h` | read only; the training mission's talks were not run |
| M01 A Vintage Year | way out | - | - | read; ending seen in end3new, film1, film2 |
| M02 You Better Watch Out | 3 films; talks with bartender and photographer | - | - | free: films_M02, tkM02a, tkM02b. Film 1, set off out of its place, does not end, with one player neither |
| M03 Curtains Down | 2 films (21.0 s); cloakroom, receptionist | bomb places | `any47.h` | free: films_M03. The talk with the receptionist needs a disguise (tkM03: none begins) |
| M04 Flatline | 1 film (4.4 s); Agent Smith; coffee; wardrobe guard | bomb places; coffee went to player 1 | `any47.h`, `film.h` | free: films_M04, tkM04. Coffee read only |
| M05 A New Life | 1 film (4.4 s); dog handler | order to the dog handler without a name | `scripts.h` | free: films_M05. Dog handler read only |
| M06 The Murder of Crows | 2 films (4.4 s, 5.0 s); Angelina; dancer who calls the guard | order without a name; bomb places | `scripts.h`, `any47.h` | free: films_M06. Dancer read only |
| M08 Death on the Mississippi | 1 film (4.4 s) | - | - | free: films_M08 |
| M09 Till Death Do Us Part | 2 films; the widow | bomb place | `any47.h` | films_M09: the ceremony (22.6 s) holds only the player who is the priest, and lets go at its end. The widow's talk read only |
| M10 A House of Cards | 1 film (4.4 s); check-in, bar maid, sheik, guest | - | - | free: films_M10, tkM10a, tkM10b |
| M11 A Dance with the Devil | 3 films (3.0 s); two receptionists, Eve, arranger | - | - | free: films_M11. The talks need a disguise (tkM11a, tkM11b: none begins) |
| M12 Amendment XXV | Oval Office, metal detector, x-ray machine, bomb | see the table above | `scripts.h`, `guards.h`, `any47.h` | ov_new, ov_n2, ov_n5, met_w3, met_past, key_oval |
| M13 Requiem | the ending | - | - | set off by player 2; the ending is for everybody |

- Test runs skip films by themselves (`skip=1` is their default); a film of 0.2 s is that, not a fault.
- The step `use` did not say whose action it was, so talks turned to player 1 in M04 and M10. A fault of the step only; it goes the way of a real button now.

## 27 December, night: item store, bar music (reports 97, 98)

- **Store for items** (`src/pools.h`): 96 KB; M11 with random loadouts needs more (98,284 of 98,304 used, then a crash while loading). `PoolGrow` runs before the first level now, 295 KB.
- **Bar music** (`src/music.h`, `hPlace06`): the callback of the three bars in M06 is 0x6BFBF0.

## 27 December, night: colours and themes (report 96)

- `src/looks.h`: a look = eight parts (`LK_JACKET` to `LK_SKIN`). `THEMES`, `TEAMS`, `SUITS`. `LookOf(i)` puts together what counts, in this order: team theme, own theme or one colour, single parts. Saved in options.ini as `theme1=Sonic` and `parts1=0 0 ...` (0 as the theme says, 1 original, else colour + 1). New colours and themes only at the end of the lists, saved numbers point to them.
- `src/suits.h`: copies of the pictures per part and look, 128 at most, the oldest goes. Cloth is coloured by its own brightness, so folds and seams stay; borders are soft. Head: only a picture with the barcode counts as 47's.
- **Disguises:** no rule per uniform. Skin is found by tone (`SkinTone`), measured on the pictures of M06, M11, M12, as red over green / green over blue: beige shirt 0.15 / 0.10, arm 0.23 / 0.06, hand 0.36 / 0.11. Light cloth keeps to the shirt's colour only in uniforms that are dark on the whole (average below 85).
- Copies are drawn only for players. The people whose clothes they are keep theirs (seen beside each other in M10).
- Two names closer than 60 apart in colour: the second takes the next colour of its theme.
- Tests: `theme2=Shrek`, `teamtheme=4`, `skin=0`, `wear=0/1/2`, step `wear Cloth N` (N-th clothes of the level), `suitlog=1` saves the pictures.
- Memory and speed as before (about 700 MB of address space left, 55 to 60 pictures a second with four views).

## 27 December, morning: our own option pages (report 99)

- **`src/ownmenu.h`** draws the pages from the table of options (`g_opt`, `PAGE`, `UNDER`). The game opens an empty page for each of the three entries (`menu.h`, `SplitScreen_Open<A..>`), so background, fades and frame stay its own. When ours is done, the empty page is left with a "B" of our own (`g_ownClose`). While it is open `g_naming` is -5; names, colours, buttons and statistics open over it and come back to it (`OwnAgain`). (`ownmenu=0`, the pages built from the game's parts, was taken out on 29 December.)
- **Places**, in dots of the game's page from the middle of the screen (measured at 1280x720): main menu: words end at -138, title -247, first row -170, step 29, slider -110 (70 x 8), its word 80 further, last line 234. Pause menu: words begin at -295, title -236, first row -199, slider 35, last line 222, "Cancel" ends at 293.
- **Window system** (guide `ZWINDOWS`): table 0x77C484, fields 4 further than on the PS2: mouse +0x60, left button down +0x1DD. SetMousePos slot 0x298, GetMousePos 0x29C. Taken from the menu's root window in `hGroups`.
- **Menu sounds:** 0x4C3130 on `*0x81F83C + 0xA34`; 4 next row, 5 chosen, 13 back.
- **Sharp letters (`src/letters.h`):** the game's letters (three fonts, 128x128) are enlarged four times with a cubic curve and their edges drawn tight again, once per device, 1024x2048 with smaller copies. Used by `OvLine` from 1.05 times the size on. Off: `sharpletters=0`.
- Tests: `ownlog=1`, `owntour=2000` (one page after the other), `ownmousex= ownmousey=` (moves the pointer, clicks after 4 s), `ownbreak=1` (the page fails after 3 s: it closes, and closes at once until the next level), `dumpletters=1`.

## 27 December: tidying

- `contracts.h` is cut into `contracts.h`, `ranks.h`, `targets.h`, `deeds.h`, `rounds.h`, `contracttext.h` and `failing.h`, in this order (`tools/same.sh`: same program).
- **71 switches for faults long settled are gone** (the new way always holds; where older notes say "`x=0` = old", that needs a build from before this): `alarmloop`, `attach`, `bigblock`, `bloodrun`, `bodyrest`, `boxtext`, `bundles`, `camrecord`, `cleanlate`, `climbnet`, `closetview`, `cutdown`, `deadzone`, `distances`, `ears`, `edges`, `eventzero`, `everybody`, `failwait`, `fightlist`, `filternow`, `firewho`, `flag1000`, `fparms`, `gatefree`, `gateturn`, `guides`, `hasit`, `hearfight`, `hideicons`, `hidetie`, `inspects`, `keepholes`, `keeplight`, `keeppeople`, `kept`, `livemute`, `mapicons`, `mappad`, `maps`, `mapstack`, `missionitems`, `moved`, `musicall`, `near`, `netown`, `owncam`, `owners`, `ownrolls`, `partlayer`, `pip`, `previews`, `rangeas`, `rooms`, `scoperecord`, `scopetags`, `shoveflag`, `sleepers`, `soundkeep`, `subown`, `sway`, `tail`, `talk`, `thief`, `trailend`, `upgradesonce`, `viewplanes`, `zoneagain`, `zoneat`, `zones`, `zoomown`.
- How it was proven: first every switch made a constant 1, then the code around it simplified, both compiled with `WARN="/W3 /Ob0" tools/same.sh`. Without `/Ob0` the compiler puts small functions into others in another way and hundreds of functions look different. What was left (three functions) only differs in the order of registers and branches.
- `deeds.h`: `Score`, `LosesPoint` and `WinsNow` are the only places that give points or end a race (pts3: +1, -1, 0, +3 and the win).
- **Speed, four players, 1280x720** (spd6, spd7, spd3, `prof=1`). In M06 one zone's box gets about 900 script messages a frame, and `WhoseScript` asked Windows each time whether it belongs to a person: 83 % of all such questions, 10 % of the time. A "no" is now remembered for 16 ms like a "yes": 2 %. Within one run (ab64, `ab=64`) both ways reach the limit of 60 pictures a second on this PC, so nothing is seen of it here; it only helps where the processor is the limit. Runs one after the other say nothing while other programs build (36 to 60 with the same build).
- What is left of the time in M06 and M03 is waiting for the picture (`hScPresent`) and the drawing itself. The name of the innermost function in `prof.py` can be a leftover on the stack (0x5EB250 in M03 was).
- Human shield again (shield9, M01): player 3 was offered it three times, but the guest walked on each time before the bot had him. Player 1 in shield7 missed twice as well and then held one. No proof either way for the present build; shield2 and shield5 showed all four with an older one.

## 27 December, late morning: ending films, autosave, special rounds (reports 82, 102 to 108)

- **Frozen ending film (`src/movie.h`).** Film table 0x7847AC, slot 7 (0x599F80) shows the next picture and does nothing while byte 0x909F04 ("device lost") is set. Only the window's present function sets and clears it (0x48BC70, slot 0x50 of 0x7628EC): it is set as soon as Present says "lost" (0x88760868) or byte 0x909F05 asks for a reset, and cleared only after a reset (0x48BDA5). While a film plays only the film calls that function, and with the mark set it does not get there. A device that is fine again without a reset keeps the mark for good.
  - The fix asks the device (0x48F560, TestCooperativeLevel). "Fine": the mark goes. Anything else: the present function is called every 100 ms until the device is back.
  - Tests: `movielose=1` sets the mark after 30 pictures, `movielose=2` asks for a real reset as well, `moviefix=0` = before. `films=1 skip=1` skips films only until all players are there. With `shotMs=` every 45th picture of a film is saved as `shot_NN_film`; the usual pictures do not contain films.
  - What sets the mark in the players' game is not known. The live map was on in all these runs and did not do it.
- **Autosave:** goes to `hitmanbloodmoney` with the mark `bOpenLevelList` (0x7A3DFC) set; `savenext=1` = the hideout as before; after Requiem always as before.
- `S/film.sh`-style runs: about 48 s are needed for a mission with its ending film; a run's seconds count from the start of the program.

**Checks without the game** (`tools/dry.sh`, `src/test/dry.cpp`; 10 s with building, under 1 s without): the whole mod as an ordinary
program, with the game's own program laid into the memory at 0x400000 without being started (the program starts itself a second time,
suspended, to get that address). Our rules are called directly, and of the game what only calculates: the rating 0x6CFE80, which needs
nothing but the difficulty (`GameData()+0x6664`) and `ceil`. It checks the names of people (all who ever were a target in a run), every
option (key, help, page), 3000 rounds of special rounds in each setting, the loadouts, and that everything that costs points at any
difficulty has a reason to show, the dearer one first. Observed there: a body of the target counts only from Expert on, a weapon or the
suit left behind only on Professional. **It shows nothing about** films, scenes, guards, pictures, controllers or crashes in play.

**Quick wire and syringe** (`src/quick.h`): 47's "is he on stairs?" (0x5EC820) is asked at 0x60F4B6 (wire) and 0x60FAC4 (syringe); yes leads to the
short version, as does `CheckGeometryInFront` (a line of 100 before and behind him at heights 20, 50, 80). Test log: "attacks from behind,
kind N, M pictures long": wire 147 long, 25 short; syringe 205 long, 45 short; 25 pictures a second. A guard who turns round in time is disarmed from the front
instead (kind 0, 31 pictures): that is the game's rule and spoiled three of our runs.
**The button check** counted a player on a pipe as stuck, because it measured only along the ground; it measures height too now.
**Load of a test game** (two or three views, 1280x720): 1.4 of 16 processor cores, 10 % of the graphics card.

**Full screen briefing** (`src/brief.h`, pictures `art/brief`, drawn by `art/page.py`): the background is one picture in two window pieces,
512x480 at 256 -240 and 128x480 at 576 -240, in every level under other numbers (1BDA/1BDB in M01_premission, 5BB4/5BB5 in M01_main) but with
the same contents (sums 5A432391 and 623BC4A7; seen in M01, M04, M05, M12). A piece is 40 bytes: middle x y z, picture left right bottom top,
width, height, order; at size 1 one unit is one dot of the screen. The game sets the picture in stage 0 **and in stage 1** (for the
transparency): changed in stage 0 only, everything below 480/512 stayed black. Ours is made in exactly the size of the screen by D3DX, once per
opening, and let go 300 pictures after the page is gone. The loadout ("Weapons select") is another page without this background.
Runs: br5, bm1 to bm3 (four players, all pages), b43 (1280x1024: black above and below), b219 (1720x720), boff (off: as before). In the very first
picture after opening the page still has its old size. `brieflog=1` tells the sums of unknown pictures.

**The drawings compared with the originals** (27 December, wish of the owner "match them a bit closer"): drawn at 4:3, made as small as the
original and subtracted. Mean difference of 255 steps: weapons 3.71 -> 1.00, custom weapons 4.04 -> 1.63, upgrades 9.18 -> 3.34, briefing
10.36 -> 7.84 (most of what is left there are the letters). Measured and not judged by eye: pyramids 9.4 units apart with
the sides' brightness 1.6, 0.39, 1.18, 0.74 of their middle; dots 4.17 x 4.22; the light along the metal frame every 6 and 16 units; the
briefing's rays 1.7 degrees apart from above the middle, grid 9.2 x 9.58, dials 6.6 between two marks; the lower band is the upper one turned
round 519, not 518.

**Backgrounds of the pages for weapons** (`src/brief.h`, pictures `art/load`, drawn by `art/load.py`; runs lo1 to lo6): three more pictures of the
same kind, sums in `BACK`. Two pages can fade into each other and a picture is only set after all pieces were collected, so a piece is matched to its
picture after the frame, by what is left over (`BriefLearn`). The middle 640 units are drawn in exactly their size, only the sides take up what the
screen's shape differs from the picture's. The page of the upgrades lies IN FRONT of its icons and is open there, with a soft shadow in the
transparency; `LoadoutHoles` puts that into ours. Only the page where weapons are chosen gets wider itself (`LoadoutMenu`), at most 170 units a side.

The green bar above the list ("WSSeperator", three pieces of 256, 64 and 32) grows with its column (`LoadoutBar`).

**Letters drawn new** (`src/letters.h`, `art/letters.py`, pictures `art/letters`): the game writes everything with three fonts out of nine pictures of 128x128
(502 to 510 in M01_premission, sums in `LETTERS`; the same in every level looked at). At first they were enlarged and their edges drawn tight automatically: lumpy
letters and lines of the row above, because the rows stand without a gap (lo1); the owner: no redraw on the base of a sharpened texture, "that changes the initial look".
Now every letter is given as corners and a program moves the corners until the letter, made as small as the original, is as close to it as possible (mean fault 0.04
of 1, on the edges only). Drawn: 459 of 669 (all of A to Z, a to z, digits, accents, the usual signs); the rest and "&"-like letters that fit badly stay the game's own, only
enlarged smoothly, never sharpened. Used in the game's menus and display (`SheetFrame`, `SheetTex`) and on our own pages (`SharpMake`). The boxes come from a run
with `letterlog=1`. `sharpsheets=0`: the game's own.

**Small pictures of the pages for weapons drawn new** (`SignTex` in `src/brief.h`, `art/signs.py`, `art/signtable.py`): 79 of the game's pictures recognised by the sum of
their bytes (worked out from the level's file, 36 of 36 seen in a run agree), 55 of ours. A sign is cut into 64 + 32 there, so the card must not mix the edges of a piece
(`SignEdge`), neither when a piece is made smaller (filter with 0x70000: mirrored at the edges; without it a faint line stood in every sign, lo7; gone in lp1, checked enlarged and brightened). What the game calls to set pictures is NOT the device but a helper of its own (0x76319C) with other slots:
slot 8 SetTexture, slot 10 SetSamplerState, device at +4 (taking it for the device crashed at once, run lo6). `brieflog=1` lists every small picture and whether it is ours.
Checked in the game: lp1 1920x1080, lp2 1280x1024, lp3 2560x1080, lp4 1920x540, lp5 with `widebrief=0` (the original pages), lp6 1024x768 in M10 (the same pictures there),
lp7 briefing and display with four players, lp8 3840 dots wide, ownl1 all pages of our own with the new letters.

**Wider pages of the briefing** (`BriefMenu`, `src/brief.h`): the places are numbers in the menu's text (briefing.xml), changed when it is read (`hParse`), by `list`
(objectives, Diana's words) and `text` (three columns) to each side; both follow from the shape of the screen, 58 and 24 at 4:3, 135 and 130 at 16:9, at most 168
and 150. In the program: 0x684CCA (points to 220: "Not completed" from its objective), 0x687201 (points to 218: details from the text) and 0x685143 (155: middle of
the words before a mission). Letters are set a sixth wider than the text width says. If the screen is made narrower during a level, the pages get smaller (`need`).
Not widened: a bought hint (200 at 0x685D02). The pages for weapons (weaponselect.xml, 640x480 on black) are only enlarged, all by the same factor: the turning
weapon gets its place once, when its page opens. They exist only in the levels "Mxx_premission". Runs: bw1, bw2, up1 (all weapon pages), r43, r54, r219, r329,
r4k (3840 wide; the window was cut to 1612 lines, so not quite 4K).

## Results pages (`results.h`, 27 December; option `newresults`)

- `ResultsMenu` changes the text of three windows (LevelPerformance, LevelPerformance2, MissionBreakdown), for one player as well: panel, account and rows go. A few rows stay far outside the picture: `hRow` in `stats.h` knows the pages by them, and `hSetText` (slot 0x260 of their text object) reads the sums of money as the game writes them. `ResultsText` draws one of three tables. "Upload scores" goes as well.
- `ResultsLarge`: with a scaled menu size all pages after a mission are 0.9 of the screen's height.
- **Newspaper.** ZStatisticsTest::FrameUpdate (PC 0x65E190) goes on while "Continue" is held. The press of the page before still counted in its first frame: shown for 0 frames in every run since as1. `hNewsGo` (autosave.h) wants the button let go once, and a second.
- The team's figures are the game's (0x6AFE20). A player's are taken when the mission is completed (`ResultsKeep`, `left.h`), because guards and witnesses are gone on the page.
- **Favourite weapon.** The game's own count (WeaponUsed, 0x6ADC00) leaves kills out, a guard shot with his own rifle for example. So the weapon is noted at the hit (`HitWith`: `hHit`, `hUsed`) and counted with the kill, if that comes within five seconds.
- **Wounded.** The game takes somebody off the wounded when he dies (guide: levelcontrolbase.cpp, `--lEnemiesWounded`). Ours did not, so a player's own rank and part of the rating were worse than right. Now off the killer, or else off the player with the most.
- **Disguises.** Distinct clothes besides his own (47 +0xFD0 against +0xFD4); for the team every kind once, or the game's figure if that is higher.
- Witnesses of the players can add up to more than the team's: one person may have seen two of them.

| Run | What | Result |
|---|---|---|
| res2 | A New Life, four players, 1920x1080 | page there, disguises 1 and 2, camera player 3 |
| res3 | A Vintage Year, 1280x1024, on with Continue | 1 kill, 3 shots, 3 hits; newspaper, saved |
| res4 | the same, 2560x1080, everybody shoots | 23 kills = 5+9+6+3, 80 shots = 18+22+20+20, 38 hits, four weapons |
| res6 | two players, 1280x720, original menu size | wounded 1 = 0+1; all pages after it, mission list |
| res8, res9 | A New Life, all three pages, newspaper | tables 2 and 3 there from res9 on; newspaper shown for the first time, our letters read those of the page before (now forgotten with the level) |
| res10, res11, res12 | four players 1280x1024, one player, four players with a gunfight | same words everywhere, newspaper 7.5 s until the next press, profile saved, mission list, no fault |

## How the game chooses its music (read in the guide, 27 December 2026)
`ZMusicController` (musiccontroller.cpp), one per mission, fed by each mission's own callbacks (levelcontrolmNN.cpp). 63 pieces.
- **Four lists**: place (every room has a number, walking into another one asks the mission), alarm, event (a target dies, clothes
  change, a story moment), idle (only A New Life and Amendment XXV set a waiting time for it, 120 s).
- **Nothing is drawn by chance.** Room or event decides. A piece is not cut by the next room of the same mood before it is 75 %
  through or has less than 15 s left. After its end there is silence until the next room or event.
- **Alarm**: tension above 90 fades the piece out in 0.4 s and plays the alarm list, one or two pieces per mission (`Action1`, `2`, `3`, `5`).
  It ends a while after the tension is gone, longer by up to `m_fAdditionalActionTime`. Come back to, an alarm piece starts at the next of
  several marked places (`AddMusicStartOffSet`), other pieces where they stopped.
- **Conversations** bring it to half volume, back in 2 s. Priorities and flags (`CanPreempt`) decide what may cut what.
- **Missions rely on the piece that is running**: `StoppedCallback` starts the next step (Curtains Down: the opera's playback and
  the singer; A Vintage Year: the cello comes back), and many callbacks ask `GetCurrentMusic`. So the game's piece must never be
  removed or shortened, only made silent.
- Music from an object in the level (`PLF_AlienSource`, `Start3DMusic`, `Register3DMusicObject`): A Vintage Year, You Better Watch
  Out, The Murder of Crows, and more. These are part of the place.
- Main menu: sound objects `TitleMusic`, `CreditsMusic`, `MariaMusic` of the scene, no controller. The volume slider sets the sound
  group `Music_User`.
- PC: volume of a sound 0x4C46F0(sound, volume, 0), called by the fade at 0x6CD53D; `TitleMusic` looked up at 0x560812.
- Windows' own decoder (Media Foundation, 32-bit test program): 32 of 32 FLAC files open, first sound after 30 to 390 ms from the USB
  drive, 30 s decoded in 0.2 to 0.8 s, 3 MB memory, jumping works. The game's engine only knows the pieces packed into its levels.

### Music of the players' own (`src/player.h`, `src/mine.h`)

- `player.h` plays: Windows opens the files (Media Foundation, loaded only when wanted), one thread fetches and measures, one mixes four
  decks (calm, alarm, event, menu) and gives them to Windows. A faded deck stands still and goes on there later.
- `mine.h` decides: called after every step of the mission's music (`hMusic`) and once per frame. The game's piece always goes on, silent
  through the second volume factor of its sound (+0xEC), which the game never uses. `g.hush` keeps it silent while it fades out after its time.
- Loudness: six samples of each track, aimed at the mean of the game's own pieces (-18.5 dB calm and event, -16.5 alarm, -20 menu), at most
  8 dB up. Kept in `music\volumes.ini`.
  Then the volume of the piece it stands for (`MineLike`), because the game plays its music far below full: definition +0x27, sound +0x12C,
  0 to 100. M04: Exploration 8, AmbientLight 12, Action1 31, MainTheme 39. Measured with `loudlog=1` (mp2): 0x4C7160 (volume x +0xE8 x +0xEC
  x group +0x30) goes from 0.3 to 8.0 while the piece fades in, so the volume counts once. The PC plays it as plain amplitude (0x4D213D: x 0.01),
  not on the guide's 3000 x log curve; that one (0x4C5770) is never used.
- Who listens: sound engine +0x5050, set by every new 47. `ears.h` puts it back to player 1 every frame (`listenerone=0`: off). Before,
  only `ambient.h` did, and not in M03, where nothing asks for rooms (lm0/lm1).
- Test settings: `mymusicwav=1` (written to `mymusic.wav`, nothing heard), `mymusiclog=1`, `mymusicseed=N` (13: own, own, game's in M04).
- Runs: own1 (M04, Mine only, two players: alarm and back, calm goes on at the same second), own2 (menu), own3 (Mixed, chance took the
  game's both times), own4 (Mixed, own ones, four players, pause: stands at 15 s and goes on there).
- The player alone (no game): mp3, m4a, aac, wma, wav and flac at 22 to 96 kHz, through the real sound output at volume 0, each ends on time.
- own5 (M06, Mine only, four players, real sound output): in both bars the bar's own piece plays, outside the own track goes on at the same second.
- Not run: heard by somebody, the game's music slider moved while playing, a track from `event`, the option switched in a mission.

- Menus (`MenuPiece`, `MineMenu`): main menu scene value `TitleMusic`; briefing and loadout (`Mxx_premission`, M01: `M01_Premission`)
  `PremissionAmbient`; results (`Mxx_postmission`) `Music/47 Main Theme.wav` on the object `TEMP_MUSIC_OBJECT`, found by name. The
  newspaper (`Mxx_news`) has only a room's sound. Pages with weapons stop all sounds (engine's mark at sound system +0x509A) and let these
  go on (guide: `UnPauseSpecificAudio`), so in menus the piece's own mark (+0x84 bit 0x40) decides, not the engine's. Voice: scene value
  `MissionBriefing`, our track at an eighth meanwhile.

### Steam Deck (`install/Steam Deck.sh`)

- Owner, 29 December: "find a way to install this with a .bat file? Because I'd like to try on steam deck". A .bat does not run on Linux, and ours needs PowerShell,
  which Proton does not have; so it is one bash script for install, update and remove, with the same list of files as on Windows.
- Proton prefers its own dinput8.dll (dsound, winmm): hence the launch option. Our d3d9.dll is left out, Proton brings its own DXVK.
- Saves: `compatdata/6860/pfx/drive_c/users/steamuser/Documents` in the library the game lies in.
- Questions with y or n (`yes`, 30 December); without a terminal nothing is asked and the saves are copied.
- Tested in Ubuntu (WSL) with a made-up folder, 13 cases without and 5 with typed answers. **Reported by the owner, 30 December: "newest version works on steam deck"** (published last: 0036). Not known: own music (Media Foundation) there, four controllers.

### Unused music and "Listen to music" (`src/unheard.h`, `src/listen.h`, `src/soundfile.h`)

- **A piece begins** in `StartMusic` 0x6CBEB0, called only at 0x6CDBD3. The table of pieces: +0xA8C, 0x40 each (+0 its sound, +8 last played, +0xC where it
  stopped, +0x10 its number). For that one call the entry holds the other sound. When a sound ends the game looks its number up again (0x6C9EF0,
  `FindMusicType`) and removes the entry from the list only if it is the running piece; so 32 and 45 are given back as the running piece.
- When the slow sniper loop is faded out, the place's list (next entry +0x1C8, number of entries +0x1BC) goes back by one; it does not repeat by itself.
- Seen in the game: pieces taking turns (un2), scope in M00 (un6, place set by the test step `place 3`), all four in the main menu (lm5 to ln2),
  the page with controller and mouse (ln2, ln3) and from the pause menu (pm3). Not seen: the page with a real keyboard.
- **Long sounds** are read by a thread of their own (0x4D0310): place, stretch of 16 KB, `ReadFile` at 0x4D03A1. That is where the theme's first 36 s are mixed
  with the other openings (theirs begin 1200 and 2300 samples earlier; over from 34.5 to 36 s). The sound file is found by the open handle, any language.
- **The main menu's music** (guide: `CMainMenu::SetCurrentLevel`, PC 0x6742AC): Ave Maria for the first camera (no mission done yet), else the theme. It is decided when
  the menu opens, not when a profile is loaded, so after starting the game it is always Ave Maria and the theme comes after a mission.
- **The theme's own opening is left out half of the time** (`RandomStartOffset` 36.75 to 36.75 s, 50 %, in `HitmanBloodMoney.SND`; PC `Init` 0x5A9F50, slot 0x7855C0).
  We only hold that back when title intro 1 or 2 is due.
- The page plays through a fifth deck of `player.h`, which goes on while the game is paused. Pieces of the game are read straight from the sound file.
- Test: `streamlog=N` writes down N reads; `mute=2` nothing is heard but everything runs (`mute=1`: no sound at all, then nothing is read either);
  keys `<` and `>` are LB and RB; `DRYWAV=1 tools/dry.sh` writes the two openings as they sound in the menu.

### A loadout for each player (`src/loadout.h`, `src/packs.h`, `src/arms.h`, `src/kit.h`)

- The game's page `WeaponSelectMenu` stays under ours. `LoadPageMenu` changes its text: background of the custom weapons (the frame), all
  words and the list at X = -4000. The list has to stay, because setting it up empties the case. `hPageOpen` knows the page by its name (+4).
- Rules read in the guide (`ZWeaponUpgradeUtils`, `ZItemUpgrades`) and found in the program: list of a weapon's parts 0x6B1B10, 0x6B1840,
  0x6B1DC0 (type +0x14, needs +0x18, does not go with +0x1C, step +0x28), price of a step 0x6CF0D0, step reached 0x6CF090, money 0x6AFCA0,
  size of a weapon 0x648F00. Fitting is worked out on our side, on the player's own mask.
- Start: any "CheckForNonConcealableWeapons" of the level (0x7A5B3C), but the call goes to 0x6782E0, behind the question.
- `loadout.txt`: `profile|player|kind:parts -kind:parts 0:left`, "-" stays at home, 0 equipment left at home (bits IU_...). Player 1's
  weapons are written into the profile as well.
- Handing out: `hKitList` puts the player's own list in place while InitializeLevelLinking (0x5FEA50) runs for him. Equipment is asked for
  again while playing, through 0x6AF8F0 and 0x6AF9F0; `GearHide` answers for the player whose turn it is.
- Test: `keys=`, with b, c or d before a button for players 2 to 4 (`bA`), `cheatguns=1 cheatmoney=1 cheatupgrades=1`, step `arms`.

### Upgrades of our own in steps (`src/plus.h`)

- Rows of the loadout page from `LOAD_PLUS` on. Two bits a kind; what a player has fitted stands in `loadout.txt` after the parts
  (`2:4200+3f`), what is bought in `upgrades.txt` (`profile|kind:steps`), written by `PlusSave` just before the game writes the profile.
- `PlusApply` multiplies the record of the weapon after the game has put its own parts in (0x649D50 resets it first, so nothing adds up):
  recoil +0x16C/+0x170, precision +0xC8, impact +0xD8, range +0xCC/+0xD0, time between shots +0xDC; bullets: damage +0x7C/+0x80, magazine
  +0x74. Recoil can be negative with the game's own parts. That is only its direction: it is multiplied into the kick (guide:
  `ZHM3ItemWeapon::GetRecoil`), so nearer to 0 is always less.
- Quick hands: `ZHitmanActionReloadItem::Update` (table 0x7926D4, slot 4) goes by the time since it began; `hReload` moves that time on.
  Test: `reloadlog=1` notes how long a reload takes.

### Equipment of our own (`src/gear.h`, rows in `src/packs.h`)

What is bought is `0:<bits>` in `upgrades.txt`, what stays at home stands in `loadout.txt`. `GearHas(player, OG_...)` asks both. Test without
any menu: `gear1=16775168` (all thirteen, as a decimal number; written as FFF800 it reads as 0), `gear2=` and so on.

| Piece | Place in the PC program |
|---|---|
| Electric lock pick | CDoorBase::RequestPickLock 0x5B5860; 47 +0xFC4 "time multiplier" times 0.25 for this call |
| Quiet lock pick | 0x5F7580 turns the byte +0x1038 "picks a lock" into the visible mark 0x100000 of +0xB7C; taken away for 3 s |
| Vests | damage handed on at 0x60047F; explosions by `g_struckBang`; falls: movement +0x4E0 at 0x61F450 |
| Painkillers, adrenaline | GiveHealth 0x5FB880, called at 0x604F03 and 0x604F5D; "nothing hurts": TakeDamageBase 0x5FB950 |
| Fiber wire | box of the nearest person, call 0x6047F4 to 0x5287D0; 60 further, only somebody with his back turned |
| Soft soles | step sound 0x5FD7C0 (slot 0x7903C8), +0x231 "makes events" off while walking |
| Heavier coin | hearing distance of event 17 at 0x805154 and 0x817BEC, 6 to 12; ZHM3Actor::OnSound 0x635940 leaves other things beyond 6 out |
| Hidden holster | "detectable?" slot 0x364 as asked by searches (0x6A70FA, 0x6A73AC); metal detector 0x5D5330 at 0x5D573C and 0x5D5766 |

### Kinds of mine (`src/minekinds.h`)

`MineKey` (reload button, `input.h`) chooses, `hPlaceMine` (call at 0x62F91D) notes a mine placed with the trigger, `MineDropped` one
that leaves the hand in any other way. `MineFrame` runs in the bomb's own turn (`bombs.h`). It goes off by the wire's own order
(0x9B03EC); in a box or a pocket by the detonator's (0x9B03E0), which takes it out first. Trip wire: the original's code, only its switch
0x9AF898 was never on. Saves: `MinesKeep`, `MinesBack`, found again by the place where it lies. Test: `gear1=117440512` (all three),
step `mine KIND`. Runs: mine1 (clock 10 s: off after 10.0 s; eye: awake after 3 s, credited to player 2), wire: see below.

### Pictures made ready ahead (`src/ahead.h`), the start of the sound (`src/soundstart.h`)

- **Start of the game:** `ZSoundManager` in the PC program (0x4D3B60) makes hardware channels, then software channels (0x4D2C00, up to 64), until
  Windows says no, and throws them away. 0x960E3C = how many: +0xC4 of the sound device's record (0x960D78), from which 0x4D758C
  takes the number of voices, less 4. Profile boot1: 60 % of the first 35 s in there. `hCountChannel` makes one and counts 64; the original's own count
  is written elsewhere. (First try, never published: the count stayed 1, so "engine check failed at 44652a" and no sounds of the game.)
  `soundcount=1`: as before. Run start2: menu after 2.6 s, 4608 of the sound events in use as before.
- **Thread "ahead":** `Soon(work)` puts work in a line, `Ready`, `WaitFor` (moves it to the front, normal priority). Pictures are unpacked by Windows
  itself (WIC). The game's thread only makes the texture (`DotsTex`).
- Asked for: backgrounds and signs when a "premission" level begins to load (`PremissionAhead`), the briefing's when the pause menu opens; the letters
  of our own lines as soon as there is a font, the larger letters of the menus at the start and for the size of the loadout pages at "premission".
- Until letters are ready the game's own are shown. In the levels before a mission the backgrounds stay in memory, so opening a page again is free.
- `hitchlog=1` writes down every frame longer than 60 ms.

### Windows that hang on the screen's edge (`MenuHangs`, `src/actions.h`)

Everything in a menu is enlarged around the middle of the screen. Two windows are not laid out from the middle: `InventoryMenu` (AlignV Bottom, 30) and
`TrainingBriefing` (AlignV Top, 100). They are moved by (k-1) times half the height, so the edge stays. The inventory is
drawn in the little scene with the turning things, in units of its own (0.0013 for a point at 3840x1612): half the height is measured in the units
of the piece's matrix. Runs inv0 (original size), inv1 (4K), inv3 (1920x1080, largest). The ring of items in the inventory is a camera
of its own whose picture goes with the width of the screen and that looks up by (height - 448) / 30 - 5 (PC 0x680AD3): already right, left alone.

### Skipping scenes and conversations (report 252; `src/film.h`, `src/smith.h`, `src/talk.h`)

| What | The original | Ours | Off |
|---|---|---|---|
| scene, one player with a controller | A, Start, Esc | `hButton` only passed `DropCutSequence` on while a menu was up (`WindowsUp`), so never during a scene (sk2); now `FilmButton` answers for one player too (sk1) | `soloskip=0` |
| conversation | "Back" only (+0x29 of the GUI, 0x6457D0): Esc, Y | A, Start, Esc and the option "Skip cutscenes" call StopDialog 0x6450F0; remarks of one line (bit 2 of +0x54) stay | `skiptalks=0` |
| talk locked by its script (+0x54 bit 0x20 clear) | Swing King M00, Agent Smith M04, the albino M12 | the same; the Swing King's at least 6.5 s, 47 hands him the photo of the boy (`Item_Photo`; the guide calls it briefcaseItem) 5 s into it | `skiptalks=0`, `skipsmith=0` |
| scene locked by its level ("must finish": performers +0x82, camera +0xB0) | M00 the gate, M02 two and M11 one in which 47 is killed; all 13 missions looked through | time runs ten times as fast until it is over (0x4432F0), since the gate opens and 47 walks through it during the scene. Several players: only in M00 | `rush=1` |

- The gate (gt2 button, gt3 option): 47 stands at -1472 0 -25 both times, 1.0 s and 1.1 s after the skip, and walks on through the open gate.
- Curtains Down: the guard "WardropeGuard" has a scene (he takes the ticket) and three talks; they begin in area `TalkBoxHM` in 47's own suit.

### Agent Smith can be skipped (`src/smith.h`, off: `skipsmith=0`)

- The original: his script locks the talk (`Dialog__Setdialogskipable(0)`, PC flag +0x54 bit 0x20 of the conversation), and the injection, the
  call and waking him up are moves of 47 that ask for no button. Measured (smith_off): talk about 27 s, injection 11.2 s, call about 32 s.
- **Without the mod:** each line of the call waits until the voice of the last has ended (`ZHitmanPhoning::Update` 0x613750, `StartDialog`
  0x60C410). With `DisableAudio` in HitmanBloodMoney.ini there is no sound object (+0xB0C), all five lines pass at once and 2 s remain (read;
  the run smith_mute fits it). The talk then takes 5 s a line, 25 s in all (measured), the injection stays as it is.
- The mission needs it: the exit opens when the target is dead and Smith was woken in the morgue; he is taken there once nobody is in the
  medical wing (`ZHM3LevelControlM04::FrameUpdate`).
- Ours: the fifth entry of the moves' tables (0x79188C, 0x791A84, 0x7920E4) says "over" and stops 47's animations, as the call does at its
  end. The photo he hands over 13 s into the talk (level +0x6F0) is given 8 s after a skip if it has no owner yet.
- Runs: smith1 (option on, one player), smith3 (button, player 3 of 3), smithrev (button; he reaches the morgue and wakes up).

Music of the other games, for a private collection (never in the repository or the package):

| Game | Where | Format |
|---|---|---|
| Codename 47 | `Music\<country>\*.sgt` | DirectMusic segments with their own instruments; played by Windows and recorded |
| Silent Assassin, Contracts | `streams.wav`, listed in the levels' `.WHD` | 0x80001000 Ogg Vorbis, 0x80000001 PCM, 0x80000011 ADPCM |

The album of the first two games, compared by sound: every track of Silent Assassin is one piece of the game (0.93 to 1.00), whose name
says place and mood (JapanSlow, JapanAction). The suites of Codename 47 are its pieces in a row, with pauses between them.

## Videos left out, vests under disguises (27 December 2026)

- Film table 0x7847AC, slot 4 = 0x599DE0 opens the file. A missing file sets +0x1B2 (over) and leaves +0x1B0 (opened) at 0; the player
  (0x59B9C0, guide: `ZVideoPlayer::FrameUpdate`) then ends it by its ordinary way, messages and next scene included. `hMovieOpen`
  (`src/movie.h`) does the same without looking. The wait of about a second before each film stays: it is the engine's own.
- A hit on a 47: 0x600310. 0x600443 compares the clothes worn (+0xFD0) with his own (+0xFD4); in others only the flexible vest counts.
  `VestRule` (`src/felt.h`) makes the jump at 0x60044B unconditional. Test step: `blast 30 2`.
- Equipment left at home: a hit only asks whether the profile holds a vest at all (0x6AF8F0), and without marks it counts as the plain one.
  So the answer has to be "no" when nothing of the kind came along (`GearHide`); seen in run load9.

## Upgrades that change what a weapon does (27 December 2026)

- Bullets: `ZProjectile::FrameUpdate` = 0x540170 asks each time whether it goes on ("CanPenetrate"); `hPierce` at 0x540329. Magnum goes
  through one, armour-piercing through two.
- Damage by body part: 0x633F4C -> 0x51CB40. Damage type 1 (tranquillising) is asked at 0x63D0B5; the script sets the damage to 1 and starts
  a countdown to dizziness, which a fighting guard does not listen to. So 0x92D (unconscious) is sent after 2 s.
- Size of a weapon: slot 0x284 of its record (+0x50), asked by everybody. For guards it stays as it was (`OthersTurn`, `src/scripts.h`).
- Weapons found in missions (0x798F54) share one record with guards. `ArmPlain` (`src/arms.h`) keeps the original's values as set 0, which
  lies there during every guard's script and for every hit that is no player's; a player's set only in that player's turn. 0x5FEEB9 is where the
  original looks at every weapon it hands out.
- Silencer: `ESilencerType`, record +0x19C (47's own +0x1AC), asked in FireRound 0x64DCEB: 0 loud (event 1), 1 slow bullets, 2 and 3 silenced
  (7 and 3 m), 4 no event. The sound comes from the weapon's list (0x64B885), number 9 or 10; without one, another weapon's is played.
- Scope: record +0x178 (own +0x1B0) says whether there is one. Its picture 0x5DEDF0, chosen in 0x5DF790; the camera class (+0x9C) has the
  angles at +0x24 to +0x30 and the last level at +0x68. `hZoom` works out levels 3 and 4 from the first.
- Recoil: +0x170 sideways, +0x174 up. +0x16C is its kind, a whole number; until 27 December that one was multiplied and the upward kick was not.
- Whether a player looks through a scope: the camera class (+0xB50), number +0xD0 = 3 (`Looking`, `src/maps.h`).
- People far away have a reduced skeleton: no head, hands or feet (x-ray scope).

## Wacky upgrades (27 December 2026)

- Names and order `src/wackylist.h` (same order as the boxes in `options.h`), rules `wacky.h`, rounds and coins `wackyhits.h`, people who
  shoot `rampage.h`, bones through a scope `xray.h`, mines `minekinds.h`. The head of each file says how it works.
- A person who shoots: SetAimTarget 0x464, SetWeapon 0x668, ActivateItem 0x6B8, FireWeapon 0x678 of the vtable at 0x795334. The person's
  script gets no turn meanwhile, or it would make them run or put the gun away.
- Test settings: `wacky1` to `wacky4` and `wackyb1` to `wackyb4` (one bit each, per player), `luck`, `ammo1` to `ammo4`, `plusall=1`
  (everything bought, nothing written). Tests of what people hear need the sound on: no `DisableAudio=1`.
- **Test runs, 27 December.** Seen working: explosive, cannon, party, swap, sleepy, ricochet, golden gun and rampage rounds; coin rain,
  swap coin, exploding coin, giant coin; black hole, bouncy, freeze and party mine, rubber duck; second life, rubber vest, ghost suit; x-ray scope.
  Saving and loading keeps the values of an upgraded weapon from the mission (run sv1).
  Folding stock (run f1): the rifle hangs at the body, without it it falls to the floor.
- The thrown thing is the owner of the event (+0x24), not +0x34 (until then no coin trick worked). Whether a weapon has a scope is asked in
  slot 0x2B0 of its record (+0x178 other weapons, +0x1B0 or the red dot 47's own). Ordinary ammunition has the record 0x79796C.
- **Test runs, 28 December.** Also seen working: magnet, zombie and vampire rounds (health rises), shared pain, lucky bullets, endless magazine,
  hair trigger, gun roulette, slow head shots, tiny 47s, everybody armed (runs x1 to x4, y1); moon boots (same fall: 100 left, the player
  without them dead), energy drink (switched on, distance not measured; y3); hide anything (metal detector in Amendment XXV; z1).
  Found by them: whether somebody died of a shot is known a moment after it only (`HitsEnd`: roulette, and slow motion by the game's own
  count of head shots); a zombie was made a zombie again by every
  round and could not be shot down (`IsZombie`).
- **Test runs, night of 28 December.** Also seen working: big push (v1), big heads on everybody (v4), low gravity (switched on, v4), chain mines,
  decoy and drill rounds (v2), quick change and bottomless pockets (v5); hidden holster at the metal detector of Amendment XXV: nothing is
  found on player 1, player 3 without it sets it off (u3). Found by them and corrected:
  - Big heads: wrong bone numbers (the list is eBoneID, head 7), and the call at 0x475983 is made for bodies of the class of 47 only. All others
    pass 0x475988 (`hBodyDone`). A camera pressed close behind a player leaves his own head as it is, or he would see nothing else.
  - Truth and zombie syringe never did anything: the needle does no harm of its own kind, the attack from behind says "dead" or "unconscious"
    straight to the victim (SendDamageCommand 0x6265E0, ForceTargetRagdoll 0x6267B0, called at 0x629ACD and 0x629A9E). Hooked there.
  - Hollow points never did anything: the game's values are body 4, head 10, face 15, arms and legs 2, hands 1, everything else 1 (0x7FB98C to
    0x7FB9B0), and they were compared with 0.6 to 1. Now 60, 80 and 100 % of the value for the body.
  Seen after the corrections: one injection makes a zombie and opens the locks (v3); arms, legs and hands count 4 instead of 2 and 1 with the
  third step (u5). Quiet lock pick: guards see the mark of player 2 at once, that of player 1 after 3 s (u6; step `picks`). Mines: 60 s mine taken
  back does not go off (u4); it is there after saving and loading, its clock goes on (sv2); the detonator sets off a proximity mine.
  The trip wire goes off as soon as somebody steps across it (u7: player 3; both close by dead, player 2 at 56).
  The skeleton key opened doors that are locked, but no card reader asked for it; now readers and the lift buttons of M10 do (`cards.h`). M08, player 1
  without a card: before, the reader went on offering "Use keycard"; now it takes the key and offers nothing more (u8). The door itself was not in
  the picture, the lift was not tried.
  It also counts as the card or pass a person wants to see (`KeyShown`, `cards.h`). Guide, all uses of the two questions about 47's pockets: the
  checkpoint guards of M10 want a keycard, two waiters in M08 a VIP pass from somebody in his own suit; the others ask for a briefcase or food. The
  sheikh's bodyguards want the case with the samples in his left hand, no card. M10, 7th floor: player 2 with the key may pass at all three spots by
  the lifts, player 1 without it at none (k9). M08: with the key 13 s beside the waiter without a word, without it a warning after 2 s (k6). The
  waiter asked the second time about the player he had dealt with last, so player 2 was warned in spite of the key (k4), as he would have been with
  a real pass; now about the one who came in. With a real pass not run. Test: `cardlog=1` lists who asks and where.
  A thing on the ground is picked up with B, not A.
- **Mission ends with four players, 28 December** (runs `x411_*`, settings of the owner, a fight before it): results, newspaper, profile
  saved, back at the missions, no crash, `BodyCheck` silent: M00 to M06 and M08 to M12. In tests the way out of M02 answers only when both targets are
  dead and tape and key are taken (guide: `ZHM3LevelControlM02::Command`), M10 has none before the diamonds, M13 ends with its film: told
  "CutEnd" (`tell level CutEnd`) it goes on to the credits, what follows them was not waited for. Step
  `win` calls the level's own MissionCompleted (table +0xF8, called like that at 0x6C3DC0). Only through the menu: in a level that is started directly
  the game does not know which one it is in and falls over at 0x6AF67E and 0x6AF784 (run fe; guide: MissionCompleted2, GetCurrentLevelNum); with films on, started through the menu, M01 ends as it should (x411f). M00 begins with about ten pages of text.
- **Loadout page, 28 December:** starts the mission with one, two and three players and in contracts (l1, l2, l3, lc). The test key `plusall=1` leaves
  equipment out. "Butt Stock" stands twice in the list of the SMG Tactical: the parts "Buttstock" and "DefaultButtStock" have the same
  name in the game's texts, the original lists both (`ZWeaponUpgrade::Setup` leaves out Dummy and DefaultBarrel only).
  With everything bought it fits at 1280x720 (l5), 1920x1080 (l6) and 2560x1417 (l7). Pistol and submachine gun are carried, the large weapon lies
  in the crate, for each player with his own upgrades (l9).
- **Films and a controller:** A or Start ends one, 0.3 s after the press (x401_M01). The guide says "hold", ours is a tap: the film player looks for the
  start of a press only (`ZVideoPlayer::FrameUpdate`), so both do.
- `WackySays` writes a line the first six times each of them does something.
- A guard's shot within 0.2 s of a player's own counts as his in the log ("by the time"): silencers are tested from a calm start.
- The PC's load decides the picture rate in tests: 4 a second in run s1 while other programs used 90 % of it, 50 without.

## New display and menus in the mission (28 December 2026)
- Pictures: `art/hud.py` draws them, resources 401 to 413; `src/brief.h` swaps them for the game's (known by their sum), sized for the screen.
- Buttons (`src/hud.h`, `src/display.h`): the game says where and how bright, the sign comes from the player's controller and `g_btn`. If ours
  are not drawn for 60 pictures the game's return. The text's string: +0x90, its letters 12 bytes further.
- Inventory (`src/inv.h`): lists for two and more players are ours anyway. For one player the game's window works on unseen: its pieces are drawn
  with a size of nothing (`hSprites`), the turning models are not made (0x680230), and our list reads the menu's own entries.
- Pause (`src/pause.h`): the window "IngameMenu" works on unseen. An entry is chosen through ZXMLGUISystem::OnCommand (0x568570) with the number
  of the game's own entry. The numbers follow the order of `ingame.xml` and are checked by the windows the entries open; if they do not
  fit, or our page fails, the game's own is seen.
- Cost: switched on and off eight times within one run (M01, four players, 1920x1080): 23.5 ms a picture with, 25.1 without, so nothing to be
  measured. Whole runs one after the other differ far more than that by themselves.
- Not shown by a run: reassigned buttons in the corner, player 1 changing between keyboard and controller, a list
  too long for the corner, "Assign controllers" finished from the pause page (it opens), "Yes" on "Restart" and "Quit".
- Test step `give 300` (a coin) falls over in the game itself (459720), with the original display too.

- Scopes (`src/scopes.h`, table `src/scopes.inc` by `tools/scopes.py`): a scope is a group of ordinary shapes of the level. The game keeps them
  in two ways: 40 bytes a corner with the light in a second list, or 52 with everything in one, then already turned to their place in the
  level. So a shape is known by the distances between its corners. Two shapes are the same in two scopes: the part drawn before decides.
  Parts of one material are drawn in one go (lens edge and black surround: 48 + 32 triangles), so such drawings are searched for ours, only
  while somebody looks through a scope. Lists of numbers are 32 bits wide there.
- Parts drawn without mixing do not mind the alpha of their corners: the soft edge is drawn in steps with a fixed blend factor. It must not write
  into the depth buffer, or crosshair and tint, drawn later, end before the rim.
- Seen in the game: all nine scopes (runs n0 before, n11 after), two players with different scopes (n4). A finer shape takes about 2 ms, once.
- Noise of a security camera (`src/grain.h`): the game lays the picture out by width and height noted for it (sprite +0x88, +0x8C, read at
  0x65FF31 and 0x65FF3F only), so ours of 1024 dots needs nothing but these two numbers.
- Mouse pointer: picture 550 of `HitmanBloodMoney.ZIP` (128x64, sum B066A5B7, the arrow is in its corner), with dark edge and shadow.
- Loading screen (`src/loading.h`): own thread (0x4AE490) draws every 10 ms, object with table 0x764DBC (Start 0x4AE5F0, Finish 0x4AD8A0), the main
  thread only loads meanwhile. Order of the pictures: white bar, red bar, background (always the third, see-through where the bar is),
  title, dark figures, figures, names. 0x4ADE70 lays out one part of a picture (1024x768 dots pulled over the whole window), 0x4675E0 opacity,
  0x4676C0 brightness, 0x467EE0/0x467500 position. The position is not scaled: from the code, the red bar begins half full at 1920 dots.
  The word "LOADING" lies in the packages but no picture uses it. All languages have the same pictures (the other titles for You Better Watch
  Out lie unused in M03). `tools/loading.py` writes the dial (`art/hud/dial.png`) and the ground colours (`src/loading.inc`); `art/title.py`
  fits letters to the 37 lines and writes `art/hud/title.png` and `src/loadtext.inc`. A line is known by the place and number of its dots.
- "Mission failed" is a second kind of the pause page (`PageKind`): entries "RestartDialog", "LoadGameCheckMenu", "QuitGameDialog".
  Seen: Restart with No (back to the page, twice) and Yes, Quit with Yes (runs f4, f5), Load game with one player and a save (f7). The page has to be
  known for one player and for every reason of failing too (`g_failOpens`), or the game's window shines through ours (f6). "Restart" asks
  with No chosen; left, not up, goes to Yes. "Load game" stays at "Searching for save games" when a test starts without a profile, on the
  game's own page as well (f3). With one player the page comes 7 s after the death in the game's time, which is slowed down then: about 20 s
  (guide: `m_fHitmanDiedAt`).
- `camview=1` (test): the whole picture is a security camera's, to see the grain (runs c0, c1).

## 28 December: the mouse on our own pages (report 144)

- `ZWINDOWS` on the PC: position +0x60/+0x64, way of the hand +0x70/+0x74, last place of the arrow +0x78/+0x7C, speed +0x80, arrow's object +0x5C,
  what lies under it +0x1BC, left button +0x1DD, "look again" +0x1E1. UpdateMouse is slot 0x2A4 (0x552090), called at 0x552F1A; it calls
  SetMousePos (0x551C80) with 0x55210A as the way back, which tells a moved hand from a place set by the game.
- `src/mouse.h`: while options, loadout, pause or "Mission failed" of ours is open, SetMousePos only moves the point and answers "nothing under it",
  so the game's window neither lights up nor gets a click. Opening and closing turn the place from one plane into the other: the arrow does not jump.
  Before, the position on our pages was the game's plane (middle 1/k of the screen, k = `UiScale`), but the arrow was seen k times further out.
- Tests: `mousetest=1`, steps `mouse X Y`, `click`, `click 0`: go through UpdateMouse with its speed, as a real mouse does.
  A window larger than the desktop is cut by Windows (3840x2160 asked, 3840x1612 given): reckon with the size in the log line "target".

## What a run has not shown

Built and read, but not seen working (28 December 2026). The tables above have more of them in the column "Seen".

- **Loadout page:** keyboard (the invisible desktop takes none), player 1 without a controller, a real 3840x2160 screen.
- **Mines:** pocket mine, x-ray machine, the box the game sends things in.
- **Upgrades:** how much further the energy drink carries somebody; whether people hit by trick rounds count as wounded.
- **Contracts** with the new equipment.
- **Scenes:** ending Smith's talk with Esc, talks that need a disguise (M03, M11), the end films with "Skip cutscenes" on.
- **Players 2 to 4:** human shields, climbing out at an exit.
- **Languages** other than English.

## 28 December 2026: crash at the end of a level, cameras during scenes, out of the level (reports 131 to 135)

- **Close combat between players destroyed the other 47** (observed, runs k3 and k4). `ZHM3Actor::OnZHM3Damage` 0x63E630 is called straight,
  not through the table of the one who is hit, from two places in close combat (0x60F153 CallBack, 0x60F2C0 ExecuteKillDamage). It writes place,
  direction and force of the hit to +0x980 and following and a mark to +0xA3F. In a 47 a list of 61 texts lies there (+0x854 to +0xB30): his
  destructor (0x600510) then frees a number that is no address, at 0x44D310. So nothing happens at the hit, and the game ends when the
  level does. `hMelee` calls ZHitman3::OnZHM3Damage 0x6004C0 for a 47, like bullets do; friendly fire off: nothing. `meleefix=0`: as before.
- **Camera number 0** (derived from the guide and the PC program, confirmed by the distances in a log): window slot 0x98, asked at 0x5F7DAC
  (`ZHitman3::SetGroupPos` moves the camera along), 0x527F4F (walking), 0x6313CF, 0x631470 (aiming) and 0x65B38B. During a scene the answer is
  the scene's camera, which has no 47: nobody's camera is moved. `hCamNo` gives everybody but the one who watches the players' camera.
- **Out of the level:** a coin can land where no 47 can stand (behind the gate of M00). `CoinsLand` asks for a floor of the kind that carries a
  47 (mask 0x40) before it swaps; `FallBack` puts whoever has had nothing below him three looks in a row back to his last firm place.
- Coins act at the first touch of the ground (wish of the owner), no longer when they lie still.
- M00 stops at its first text box; tests get past it with `early=1` and `bot=15` (the bot confirms it). `give 60` (kitchen knife) works in no mission tried. M01 has hammers: `take Hammer hand`.
- **The gate of M00** (observed, runs g0 and g1): the guard goes on once "Hitman" is within 400 of him (M00_M00_Gateguard). That was the player he
  dealt with, who was through the gate already. `Nearer` in `src/any47.h` (Zgeom__Getdistancetoobject 0x7F247C, Scene__Getdistancebetweenobjects
  0x7F2788): somebody else less than half as far away takes over. The talk's last message starts the scene and names nobody, `FilmWho` takes the one who talked.
- **Sound without an owner** (observed by chance, run g1 at 17 s): 0x547DBE asked for the owner of a sound that was gone. `hSoundOf` answers "none"; the game went on.
- `BodyCheck` (`src/leaving.h`) looks at the 61 entries in every 47 once a second and at the level end and empties what is no text any more. `bodycheck=0`: off.

## Fifth audit, by kind of fault (28 December 2026)

Read in the guide, checked in the PC program where it matters.

### Kind 1: a 47 treated as an ordinary person

| Place | With several players | Result |
|---|---|---|
| close-up hit (`GetListOfActorsWithinBox`, fight moves) | takes any body, players too | **fixed**, `hMelee`, run |
| the same blow, the game's own checks before it (0x6153BB, 0x60F14A) | "must be an ordinary person" fails for a player; after it he is only read, the special attack is for the nearest enemy, never a player | no fault, read; the two checks are taken out (`NoCheck`), as is "a sound has an owner" (0x547DBA) |
| nearest enemy, fibre wire, syringe, shield, push, thrown knives, autoaim, lifts, doors, light switches, furniture, bombs, talk between guards, kill moves, `OnObjectVisible` | ask for the kind first | no fault, read |
| actions and ways of moving of people (`hm3actoractions`, `hm3actormovesets`) | only ever run for people | no fault, read |
| level code (M00, M04, M05, M06, M09, M11, M13) | named people of the level | no fault, read |
| M08, whoever comes into the wheel dies (`ZActorHeroCheckInside`) | meant for a 47 as well | no fault, read |
| containers, clothes tracker, frisk box, points of interest, wheelchair | only people are put in; whose doing it is: `everybody.h` | no fault, read |
| `IsWearingClothes` on a body (cameras, 3 places in `hm3actor`) | reads one mark of a dead player | reads only, cannot crash; what a guard says may be off |

### Kind 2: "the first" of something

| Place | Result |
|---|---|
| camera 0 at 0x5F7DAC, 0x527F4F, 0x6313CF, 0x631470, 0x65B38B | **fixed**, `hCamNo` |
| 0x460588 (makes a camera if there is none), 0x4C4E53, 0x4C6F86 (sound listener if there is none) | no fault, start only |
| 0x543CBA (end of a scene gives the hearing back to camera 0) | no fault, that is player 1's |
| zones that follow the camera (`CCheckInside::GetTrackObj`) | handled, `hInside` asks for each player |

### Kind 3: scripts that wait for one player

| Place | Result |
|---|---|
| how far is "Hitman" (84 + 24 places, people) | **fixed**, `Nearer`. The one they deal with stays while he is within 400, or has been or was talking in the last 30 seconds: the two assassins of M11 lead a player away and must not take a bystander instead |
| birds of seven missions fly off and are heard near player 1 only (Alllevels_Bird, M00_Entrancebird, M10_M10_Ledgerpigeon) | **fixed**, `ThingAsks`: whoever is nearest; `things47=0` off |
| thunder in M12 is heard only while player 1 is outside (M12_M12_Thundercontroller) | **fixed**, same: while anybody is |
| clothes on entering (M03 stage, M06, M08, M09, M11, M12) | handled, `ZoneTold` |
| clothes changed (M09, M10) | handled, `level.h` |
| direction a startled bird of M00 takes | away from player 1; left, only looks |

### Kind 4: messages that name nobody

Of the nine places in the missions that wait for the end of a talk or sound, only the gate of M00 starts a scene with it (**fixed**, `FilmWho`). The
others tell the script itself that a line is over. All other scenes are started with somebody's name.

### Kind 6: one memory for all

| Value | Result |
|---|---|
| shoving, "contact or end" (`ZHitmanActionPushActor::CallBack`) | handled since 24 December, `shove.h` |
| last place, inside the path finder's area (`zhitman3.cpp` 2261, 7492) | handled, kept per player in `SwitchTo` |
| middle of a bomb (`hm3items.cpp` 57) | set and used in the same blast, no fault |
| which knife kill comes next (4550), number of an inventory (272) | only looks and numbers, no fault |
| paddle wheels of M08, end of M11 and M13, "clothes changed" marks (music, once a level) | belong to the level, not to a player, no fault |

### Kind 5: callbacks to something cleared away

The mod never deletes anything of the game, it only adds (copies of 47, items) and moves; what it adds goes with the level. What the game itself clears
away while something still points at it: the owner of a sound (**fixed**, `hSoundOf`, seen in runs g1, twice). Nothing else found.

### Kind 7: our own new code since the fourth audit

| Place | Result |
|---|---|
| what the mod remembers of people and things, all files gone through by a script against `ForgetAll` | nothing left over at a restart; the few not named there live for one frame or are checked before use |
| bone numbers of big heads and the x-ray scope (`wacky.h`, `xray.h`) | taken from the wrong list of the guide (`Animation::EBoneID`, head 5). The PC program asks with `eBoneID`: head 7, pelvis 2, hands 20 and 25, toes 12 and 16 (0x50B560 to 0x50B5C0). **Fixed**, one of two reasons why big heads never grew (run v4) |
| player 1's hearing while somebody else is in a scene | went into that scene (run g1: listener -833 164 136, his camera -2316 241 -1315). **Fixed**, `sceneear`: the scene is one more place to hear from |
| after the gate scene of M00 everybody was fetched, also those far inside; those outside were in the scene and stayed out | **fixed**, `GateLate`: only who is outside, once he is free. The game itself puts "Hitman" behind the gate: now whoever the scene belongs to (`hGate00`), before always player 1 |
| scenes that come with no data at all counted as everybody's | **fixed**, `FilmWho` |

## The other pages (28 December 2026; what was seen in runs: "The big test" below)

The game's own pages stay; only words, places and signs change. Read in the PC program and the guide.

| What | How | To look at in the test |
|---|---|---|
| words of options, saving, loading, questions, profiles, main menu | the game's own font, size and places again (owner, 28 December): the special case for larger letters (`WinOpens`, `hListRow`, `winbig`) is out | same as with the option off |
| "Back", "Cancel", "No" | `WindowsMenu`, text of ingame.xml and frontend.xml: moved only where a sign needs room. From the game (guide `IWindowInterface::SetupGUIElements`, `IGUIElement`): font "Menu" unless one is named, lists always "Menu", next line = height of the letters + LineSpace, 5 dots between words side by side; middle of a word = Y - 5.25 | log line "windows:" |
| signs in front of them, the button in front of the chosen "Yes" or "No" | `WinText`. In the large questions the height is counted from "Back" (`WinHigh`, element +0x68: **assumed**, no sign is drawn if it does not fit) | sign beside the right word, "No" chosen first |
| "Paused by" in the bar of the window | `WinPausedBy` | not over the count of saves |
| letters for the name of a profile | `WindowsFrame`, `NameSend` (0x687780), `NameMake` (0x6878A0); the page gets only "back" from controllers meanwhile (`g_gridPads`) | typing on the keyboard still works; no letter written by the button that opened the page |
| letters for the players' names | `GridText`, `GridMouse` in `src/names.h` | the same, three ways |
| bribes | `BribesWindow`, `BribesText`, `BribesFrame` in `src/results.h`. The boxes stay on the page, outside the picture; the notoriety afterwards is reckoned like `CalcNoterietyIndicator` | can the boxes still be reached with stick and keys; does "Continue" pay the same |
| our option pages, pause, "Mission failed", colours, controllers, buttons, statistics | the game's grey (`OvFrame`, `Pop` in `src/overlay.h`) | long rows, signs clickable, slider dragged, wheel |
| mouse wheel | `WheelRead` in `src/input.h`: the game has it as two buttons, ZW_MWHEELUP and ZW_MWHEELDOWN | direction, one row per notch |

The inventory and the pick-up list stay black: the original's are ("StandardDialog").

## Rank, timer, contracts, messages in the new look (28 December 2026; seen in q1 to q5)

- `OvFade`, `OvStrip`, `OvWord`, `OvMessage` (overlay.h) draw the strip; `FADE_LINE`/`FADE_BACK` are the values of art/hud.py.
  `OvNotice` passes on to `OvMessage` when `HudNew()`.
- `RankCorner`, `RankRow`, `ContractHead` (contracttext.h), `ClockOwn`, `ClockWords` (clock.h).
- **Place of the health display (measured in 40 pictures of 1280x720, 1920x1080, 3840x1612; one, two, four views):** left edge 48,
  upper line 100 above the lower edge of the view, both in the display's own dots (`HudDots()`: 1.0, 1.41, 0.80, 1.68 there).
  Not measured: views on top of each other (two players), three players, sizes "large" and "largest".
- Tick and "!" of the game's messages traced anew (art/hud.py `ringed`, `drop`), pictures written.
- To look at in the test: rank row exactly on the health display's upper line in all layouts; two views on top of each other; long
  target names (two lines) against the compass and the action list; four long names in the points row; message of someone who is down.

## Profile picture, results, pause, loadout (28 December 2026; seen in end1, pause1, pause2, load1 to load3, lm2, lm3)

| What | How | To look at in the test |
|---|---|---|
| 47 behind the profiles | `FacePiece`, `FaceTex` in `src/brief.h`, resource 250. Read in HitmanBloodMoney.PRM: a list of four pieces, 256/768 across, -256/-640 down; sums reckoned from the pictures 542 to 545 of the level's .TEX (the same in saveandcontinue). **Assumed:** each piece comes by itself, as with the briefing; the middle of the screen is worked out from the window's place | log "profiles: piece 1..4 ... known" and "ours in the middle of 512.0 -384.0"; every screen shape; letters for a name; saveandcontinue; no flash of the game's picture |
| results, performance, money, bribes | `Pane` in `src/results.h`: `at`, `strip`, `field`, `rule`, `signs`; "Back"/"Restart"/"Continue" moved by the page's text | one and four players; four in a 4:3 picture; long mission with every row; signs beside the words, also in other languages |
| pause, "Mission failed" | `PauseWhere`, `PausePanel` in `src/pause.h`, a `Pop` of 640 x 480 | places of the mouse, long names, "why" in one line |
| loadout | `src/loadout.h` from `LC_WORD` on, counted in dots of 1280 x 720 (`Pane` with `mx`, `my`) | one to four players, 4:3 and very wide, the dotted field, mouse over the rows, names of what is fitted |

## Map, corner map, event bar, scopes, newspaper, messages (28 December 2026)

Settings for tests: `ownmap=0` the game's map, option `cornermap`. Extras (`break <name>`): "map", "corner map", "event bar", "newspaper".

| What | How | To look at in the test |
|---|---|---|
| own map | `MapWant` (what is pressed), `MapTake` (what is shown), `MapPage` (drawing) in `src/ownmap.h`; the game's map object still draws the plan | every mission against the original; 1 to 4 players, both layouts, live map with 3; floors, legend, marks; closing with Esc, M, B, and that Esc does not open the pause menu; wheel, dragging; blackout round; end of a level with a map open |
| corner map | one picture a floor, `CornerWatch` to `CornerTake` in `src/cornermap.h` | is the one still frame seen; wrong floor; scopes; beside the weapon box and the event picture; change of resolution |
| event bar | `EventBar` in `src/eventbar.h`, place from `hPipPlace` | covers the original's bar on both sides |
| scopes and binoculars in half a view | `MaskFit` in `src/camera.h`, numbers in `src/scopefit.inc` (written by `tools/scopes.py`) | seen: r1, r2, r4 (two players, both layouts), r5 (3840x1612) |
| "Dist.", "Zoom", digits | 425 and 426, by the sum of the game's pictures | in the middle of their places, in scopes and binoculars |
| second sheet of the map | 428, sum FCC00CB6, the same in M00, M08, M10, M13 | stairs on those maps |
| newspaper | PC: input 0x65C720 (called at 0x65E08C), limits 0x65CB40, now +0x160, going to +0x154, time +0x16C, mouse down +0x150, dragged +0x151, group with the words +0x184. That level has no letters of the menus: `NewsOverlay` in `src/menu.h` draws without them | words in place and only once; click on them goes on and does not zoom; wheel; sticks: **up and left the right way round (from the code only)**; pointer; `newhud=0` as before |
| short messages | `WIN_ANSWER`, `WindowsAsk`, `WinAnswer` in `src/windows.h`. "Cancel" beside "Retry" or "Delete" moved to 100, the others to 26 | sign beside the right word; words not over each other |
| credits, words of Death of a Showman | `WinText` | sign beside "Back"; the window hangs 100 dots below the upper edge |

**Found while writing:** nothing asked for our drawing when only one of the game's own windows was open, so the signs of `WinText` would not
have been seen with one player or in the main menu. `WinsShown` asks for it now.

**Masks (scope, binoculars, wardrobe, keyhole), measured in the running game and in the level files (28 December):** angle 1.1764 across
(camera +0x40), so 960 dots of 1280 for each unit of size / distance. The eye is at -495 on the way one looks, with a scope at -470. The
game sizes them by the **width**: at 4:3 more is seen above and below, nothing at the sides. The opening of a scope is the inner edge of its
"Frame_Lens_Edge" ring: Sako 201.7 at 147.1, so 313.6 dots, 312 in the picture; Dragunov 168.3 at -3.8, 346.6 and 346. Half a view and
screens wider than 16:9 cut them off; `MaskFit` moves the eye back until as much is seen as on 16:9, and `MaskSides` (`src/scopes.h`) fills
what lies outside their own black. Scopes with a second camera (W2000, elephant rifle, pistols) are left alone. One view of up to 16:9: as in the
original. Test: `scopelog=1`; step `peep 4` keyhole, `peep 5` wardrobe.

**Seen in runs of 28 December, evening:** map and corner map with 1 to 4 players in both layouts, one grid; menus, options, profiles, credits,
"Exit game", loading and saving, briefing, both loadout pages, pause, "Mission failed", results, newspaper, save after the mission; mouse on
pause page, question and map; event picture with its bar (1024x768 and two players); contracts with the target strip, timer, corner map (2 and
3 players, views on top of each other). The mouse on the map: the game puts its pointer to rest while a controller is used (+0x7B), so
`MapPointer` sets g_windows +0x1DE while a map is open.

## The big test (28 December 2026)

Everything drawn new was gone through in the running game, one run after the other, the pictures looked at.

| What | Runs | Seen |
|---|---|---|
| own map in all 13 missions | map1 to map7, pM00, pM13 and one each for the others | plans, heights, floors, signs. In Requiem people shoot at once, and a hit closes the map (as in the original) |
| map with the mouse | mm1 | wheel (what is under the pointer stays), right button sets the mark, dragging, legend, Esc closes it without the pause menu |
| corner map | q1, q2, q3, w1 (1024x768, top and bottom) | beside scope and weapon box, hidden while the map is open |
| rank, timer, contracts, event picture with its bar | q2 to q5 | two and three players, side by side and top and bottom, 1024x768 |
| scopes and binoculars | r1, r2, r4, r5, t4, t29, t30, t31, t266 | whole in half a view and at 3840x1612; keyhole and wardrobe are the game's own (r3, r6) |
| pause, "Mission failed", saving, loading, questions | pause1, pause2, fail1, save1, mouse1 to mouse5 | keyboard, controller, mouse |
| option pages with the mouse | mo1 to mo4 | hovering, opening, slider dragged, value clicked, "Cancel" |
| loadout with the mouse | lm1 to lm3 | arrow, list opened, "Buy" asks once more, "Back" |
| results, performance, money, newspaper, list of missions with the mouse | end1, rm1, rm2 | "Continue", "Back" clicked; the newspaper goes on by a click on its line |
| main menu, credits, exit, difficulty | menu1 to menu3 | signs beside "Back" |
| start without videos | bt0 (off), bt1 (on) | logo and intro left out |
| option off | w3 | the game's own map and menus |

**Found by it:** the main menu that opens after our own saving is called "hitmanbloodmoney", everywhere else "HitmanBloodMoney". `InMainMenu`
compared with capitals, so after each level end what belongs to our main menu was off (no sign beside "Back", the options page stood where it
does during a mission). `SceneIs` (`src/views.h`) compares without; all places that ask for the level's name go through it now.

**Not a fault:** the text window at the start of Death of a Showman stayed open in two runs because nobody pressed anything (the setting
`early=1` or a play step does it). B closes it (tr1).

`tools/dry.sh` tried the scope shapes with an old sample file after `src/scopes.inc` had been written anew. `tools/scopes.py <file>.bin <ZIPs>`
writes both together now.

Test steps new: `wheel`, `mapkey` (`src/test/play.h`); keys `@03800196` and `#` move and click the mouse in menus (`src/test/bots.h`).

**Not shown by a run:** a real mouse, reassigned buttons in the corner, player 1 changing between keyboard and controller in the middle of it,
a list too long for the corner, finishing "Assign controllers" from the pause page, red crosshair on bright ground.

## Tests without a picture (29 December 2026)

`blind=1` in the settings of a run, or `BLIND=1` before a tool (`src/test/blind.h`, `tools/run_test.py`, `tools/key.sh`). The game works out
every view, guard and script as always. The orders to draw, clear and copy (IDirect3DDevice9 34, 35, 43, 81 to 84) return at once, `Present`
too; what held the game at 60 pictures a second before is `BlindPace` (`blindfps=`). For tests only: none of the
game's option pages has it.

| M04, four players fighting, 1280x720 | with a picture (bl0) | without (bl1) |
|---|---|---|
| processor (1 = one core) | 0.96 to 1.43 | 0.53 to 0.80 |
| graphics card as a whole (5 % without the game) | 26 to 30 % | 6 % |
| pictures a second worked out | 60 | 60 |
| memory | 440 to 463 MB | 405 MB |

Windows' figure for one program (`GPU Engine`) also counts orders with nothing in them and showed 7 to 22 % without a picture: look at the
whole card (`nvidia-smi`) instead. `tools/load.ps1 <seconds>` measures the running test game.

**For what:** everything of which only the log is read. Not for looks, menus, speed on the card, or crashes in drawing. The full check before a
package keeps its picture: with `BLIND=1`, `tools/key.sh` calls its runs `blind_*` and does not write `key_ok.txt`.

**Passed without a picture (29 December):** save, restart, contracts, cards, extras, buttons, hit, scene, gate, oval. Cross-check in M03 that
such a run still tells right from wrong: "keeps his own camera" 12 times (4scene), 0 times with `scenecam=0` (blind_off).

## Arrows beside the sliders (29 December 2026)

Option pages (`src/ownmenu.h`, `OwnArrow`): the chosen row has an arrow on each side of its slider, to click; faint where it goes no further.
Seen: ar2 (pause menu, 1280x720: click right 2 to 3 players, click left back to 2), ar4 (main menu, 1024x768, picture only).

## Leaning out: what is left of it (29 December 2026)

- **Movements (observed, M04, ln2):** `anim:Hero/Hero#Lean_Out_Left` and `_Right` (numbers 60 and 61 there, 70 + 87 in their first fields, 25 a
  second) are whole and 47 plays them with the game's own order for a movement (0x5EDEC0): bent far to the side, the pose is held. The names
  stand in the animation file of all 13 missions. `/Cover/Out_Lean_*` belong to guards (back to a wall); they play on 47 as well.
- **Finding a movement:** `GetAnim("...")` (table entry 0x1E0) finds nothing (guide: returns 0). Names with "/" go through 0x519040, all others
  through the list itself: `Header::RefToPtr` = 0x588FA0, name at +0x3C. Test step: `anim Hero#Lean_Out_Left`.
- **Controls:** LeanOutLeft/Right on Z and C are read each frame (guide: `zhitman3inputcontrol.cpp`), nobody asks for them.
  47's own `ZHM3MovementPrimaryMove::CalcNewSpeed` replaces the engine's old one that knew leaning, so there is no switch to turn on.
- **Guards (guide, read only):** a guard's sight is one line to one point, `GetVisionPos`: the head bone while 47 is drawn, else a fixed height
  above his feet (`checkvisible.cpp`, `ZHitman3::GetVisionPos`). Leaning would therefore move what they see, by the game's own rule. To watch:
  a player who is in nobody's draw list falls back to the fixed point.
- **Controller:** LB is only a tap (map), so LB held is free in a mission.

### Built (`src/lean.h`, option "Lean around corners", off at first)

- **How:** the place where the game chooses the pose of a standing 47 (`ZHM3MovementPrimaryMove::GetActiveAnim`, 0x62A530, slot 0x7932CC) gets the
  original movement, up to frame 36 of it, where he is bent furthest, and back again, at its own 25 frames a second: 1.4 s until furthest.
  Before that he turns to the way the camera looks (`Move`, 0x62A790, slot 0x7932BC): with a controller his body stays turned as he last walked.
- **Camera:** the point both cameras follow (`GetFocalPoint`, 0x50BBD0) goes along with his head, in first person also down. Measured on the head
  bone (le1): 33 to the side, 26 down.
- **Room:** a wall beside him stops it 25 before the wall; with less than a quarter of the way free he stays upright.
- **Not while** walking, sneaking, dragging, held by something, down, in a scene, with map, inventory or pause page.
- **Buttons:** LB held and the left stick to a side, or Z / C. If he stands still when LB goes down it counts at once, else after 250 ms (a tap is
  the map). Pointing moved from LB held to the right stick held; with several players the camera therefore changes when that stick is let go.
  Both sticks (rescue) give neither.

| Run | What | Seen |
|---|---|---|
| le3 | M04, one player | left and right, third and first person, stays in the picture |
| lc7 | M05, behind a pillar, 60 before it | what a guard's sight goes to (`GetVisionPos`): upright 160 high, bent 37 to 41 over and 130 high. The way to somebody 300 beyond the corner: upright blocked, bent to the closed side blocked, bent to the open side free |
| lc8 | M05, four players | all four lean at once, seen in every view; player 2 points with the right stick held, a click changes the camera, both sticks do neither; no leaning while sneaking or with the map open |
| lc9 | M04, sniper rifle in hand | leans with it, both cameras; also while he is shot at |

- **Not shown by a run:** Z and C (no keyboard on the invisible desktop), a guard who walks by and notices a leaning player (only his line of
  sight was measured), a wall close beside him.
- Test steps: `corner`, `past 300`, `lean`; the release check `lean` in `tools/key.sh` goes through the corner and the pointing.

## The original's inventory for one player (29 December 2026)

- Our panel no longer covers the game's window (`InventoryMenu`); it is only drawn in the views of several players.
- **Camera of the ring** (guide: `ZHM3InventoryMenu::UpdateItemView`, PC 0x680AD0): stands at 0 50 140, looks at height (lines - 448) / 30 - 5, 50
  degrees from left to right. At 16:9 the far side is cut off at the top, and with more lines everything sinks towards the window. `hRingView`
  (`src/inv.h`) uses the lines divided by the menu size, and the angle from top to bottom of 4:3. Off with "New display and menus".
- si3 (before), si4 (1280x720), si5 (1920x1080), si6 (2560x1080, largest menus): the whole ring is seen, the chosen thing above the window.
- **Pitfall:** started directly in a level (`play.sh`) mine, detonator, two syringes and given rifles have no model at all, on the ring and in the
  hand, because nothing was packed for the mission (si1, si2). Look at things only after a start through the menu (`ends.sh`, `KEYS=`).
- `ringlog=1` writes where each thing of the ring stands.
- **Its window drawn anew** (`InvWindow`, `src/inv.h`): places, colours and edges measured on the original at 1280x720; the words are read from the
  game's own text objects (first child of the group +0x40, object +0x60, text +0x90, letters from +0xC). si8 to si10: descriptions, a weapon with
  all seven numbers, at 1280x720 and 1920x1080, compared with si1, si2 and si4.
- **Pause and "Mission failed" with one player:** without the column on the right (si7). "Mission failed" alone was not run.

## A model from Hitman 2 (trial, 29 December 2026; `src/port.h`, off unless `port=1`)

- **Hitman 2, PRM:** header { ?, table, table, entries }. A part: +4 number of the texture (low half), +8 the next part, +0x16 points, +0x1C where they
  are, +0x44 corners (strips: how many strips, then for each its length and numbers), +0x48 how many. 36 bytes a point: place, normal, colour,
  place in the picture. An object in the GMS (inflated from byte 9): name in the BUF, +0xC its model.
- **Blood Money, PRM:** numbered pieces, 16 bytes each in the table; described at the top of `src/port.h`. Same scale and same handedness.
- The katana (C0-1, `CloseCombatSword`): 3 parts, 117 points, 135 faces; its three textures are put into one of 256x256. It is turned so that the
  guard sits where the cane's grip ends and the edge points where the cleaver's does.
- **Seen:** kat0 (cane), kat1 and kat2 (katana; M11, one and two players): in the hand, right way round, with its own texture, no crash.
  Since then a weapon of its own, see "The katana as a weapon of its own". The relief is still the borrowed tool's.
- The cane only exists in M09, M11 and M13. The item list (0x8021E0) still has 57 `CloseCombatSword` and 60 `CloseCombatKitchenKnife`, the names of
  Hitman 2; whether the game can still make them is not checked.
- The converter is a draft (`local/port`, on the owner's PC only), not in the repository yet.
- **BMEdit** (read, not run): shows a level and its models, changes properties of objects, writes only a PRP file; no writing of models, and saving
  into the ZIP is switched off in its source.

## Search for cut content with a tool of our own (29 December 2026; `tools/cut`)

- `scan.py`, `scan2.py`: follow object -> model -> material -> texture in every level; `items.py` draws models with their textures.
- **No model without an object and hardly a texture without a user in any level:** the developers' export left unused ones out. Two pictures of a
  briefing film of mission 7 are still in use elsewhere (`Cutscenes/M07/M07_MissionBriefing/...` in M02, M03, M11).
- **The hideout's file has the item list of the whole game. 36 things of it are in no mission** (names compared with all main levels; the special ones
  also searched in all film scenes: nowhere). With a finished model and texts: helicopter key ("Key to helicopter that you can escape in"),
  lounge pass, elevator keycard "To Heaven or Hell" ("FLeck please add details"), sheik's phone number, money (50000 dollars), gift box, diamonds.
  Model, text says "NOT IN USE": mansion key, office key (M11), VIP heart, party mask (no texture). Model only or name only: pilot's helmet,
  brothel pass, photo of a quarterback, DNA, cigar, fan of cards, chips, hats. Item numbers: table 0x8021E0 (helmet 143, helicopter key 156).
- **"Remote bomb disarmed" is a fault of the original, not a cut scene.** The text's key is `AlbinoDisarmBomb`. In the last fight of M12 the
  albino's script (guide: `M12_M12_Albinoassassin.c`, AttackHitmanState, on_perception) lets him run to a bomb he sees and pick it up. It asks
  `IsWeaponRemoteBomb`, PC 0x6C7D70, and that compares the kind with 8 (knife, 0x6C7D95). Run kind1 (step `kinds`): bomb and detonator are kind 10,
  answer 0. So he never does it, and would go for a knife instead. `DisplayBombHint` (PC 0x6C7D30) has no caller.
  **Built** (`src/disarm.h`, option "The albino disarms bombs", off at first), see the next section.

## Unused sounds written out, and which gun is used where (29 December 2026)

- **`tools/cut/extract.py`** writes them as ordinary files (only on the owner's PC, in the build folder `out/unused sounds`): the 228 of no mission
  and 117 lines that lie in a mission and that nothing found starts, with a text file of the words. 345 files, 23 minutes, no broken block, none silent.
- **Corrected in the evening of 29 December: fewer of the 117 lines are cut than it looked, about 85.** Two ways of being used were missed:
  - *By number.* The text file (.LOC) gives every line the number of its recording (flag 0x29, after the text), and an object can carry that number
    without the name. So the television and radio news of every mission are placed in the level (.PRP), not cut.
  - *By voice.* The sound list (.SND) has a record 0x30 before each name, and a voice (`...#def`) lists the records it may use. "I know that
    face" lines M04 01 and 02, M06 01 and 02, M10 04, M12 01 belong to voices, and civilians say them through `Playactorspeech(NOTORIETYRECOGNITION)`.
  - What is left has no name in a script or object, no number in an object and no voice. Open: M10 `KAFTC_01` has two hits by number in .BUF, perhaps chance;
    the bodyguards' script knows the car but has no speech for it. M12's First Lady has no reaction to a death. No speaker left: M06 music shop clerk.
  - A script says a line with `Zhm3Actor__Playlocaleresourceasspeech(who, "/M10/Oneliners/...")`: any actor, and the recording is already in the level.
- **Music never played (29 December).** The program starts a piece by its number (`EType`, 63 of them) through `AddToPlayList` 0x6CC400; 137 places call it,
  115 with a constant that can be read, and nobody there or in the guide asks for 20, 30, 32, 33, 40, 45, 50, 59, 61 (37 to 39, 42 and 43 are radio versions
  and separate tracks of songs that are heard). None is placed as an object either, but for 20, the main theme, which the pages after a mission play. Compared by sound:
  - **Never heard in any form: `Ethnic_Mix2` (45, 3:08) and `SniperLoop_Fast` (32, 0:50).** Both are in the sound list of all 13 missions, so the game can
    play them itself. Only the slow sniper loop is used (M00). `Synth` (5.7 s, in no mission) was too short to compare.
  - Other cuts: `Harp+End` is `Secret_invasion`, `SecretInvasion_Suspense+End` nearly so, `SuspenseSlow` is put together from `SuspenseFast` and
    `Dark_Ambient`, `47menuBounce` is `Elevator_EQ` without the lift's sound, `Choir3` is close to `Choir5`, `Title_IntroV1` and `V2` are two other openings of
    the main theme (36 s, in no mission).
- **47 himself:** 83 spoken recordings. Never heard: `M09_WBHM_01`, `03` (the wedding line by line) and two without a subtitle, `M09_WBHM_05HM` and
  `M11_BAC_03HM`, with the bartender's answer `M11_BAC_04BarAss`. Text only, never recorded: M00 `HitmanHidesBodies`, M13 `HMWakeup`. 38 sounds of his body are in no
  mission (climbing, running, breathing, fainting, strangled, nail file). Not cut: "Maybe I better save this for the undercover guy" (M04, `HMSayNoToSyringe`).
- **`pc_eng.str`:** table of 72 bytes a sound (place, size, head, name, mouth flag, length of a stretch in KB). Head: 3 = IMA ADPCM in blocks of 1024
  bytes, 4 = Ogg, 2 and 17 = plain. With mouth movements every stretch of sound has 4 KB of them (`LIP `) in front, not only the first.
- **`tools/cut/guns.py`** counts how often a mission's objects point to a gun (`.PRP`: a list of names, then a stream of kind + value).
  **Every finished gun is carried by somebody or lies about at least once.** Rare: SG552 and Sako only M06, Browning rifle only M09, FN2000 M08 and M11,
  tranquilizer rifle M05, Mauser and the opera's rifle M03. The other counts of 1 to 3 are lists of all guns, not guns.
- **Guns that are only a name:** `Gun_Browning_01` (text "BULLSEYE.22", revolver, 18.6 cm, 625 g; no object or model), `Rifle_AirRifle_01` ("PEAMAN AIR
  RIFLE"; the tranquilizer rifle uses its movement, number 21 is called "unused"). Butterfly knife, scythe, marine's sword, night vision: a
  number only, nowhere in the missions. Grenade, molotov, rocket launcher: kinds in the program from the older games, no object, text or movement.

### The weapon upgrades only the program knows, one by one (read in the guide and the missions' files, not run)

- **Only `ClipX4` is really left over:** 47's equipment code gives 3 more magazines for it (X2: 1, X3: 2), the text "3 EXTRA CLIPS" is there for all five
  weapons, only the upgrade object is missing. The missions have X3 for all five and X2 for the sniper rifle only. On the PC the three **add up**
  (0x5FEF76; the guide has else-if). **Ours since 29 December: "Spare magazines"** (`PackSpare`, packs.h): the mark 46 is only in the list while the
  original goes through it. Rounds in reserve, without / with ours / with the game's extra ammo too: pistol 36 / 63 / 81, submachine gun 25 / 100 / 150,
  sniper rifle 6 / 24 / 36, pair 126 with ours; each player his own (sp2, sp3, sp5, one player sp6). Not looked at: sniper rifle with bolt action.
- **`DualActionAuto`: replaced.** "Dual action" and "Full auto fire" do not shut each other out, and with both the recoil `UB_1P_Recoil_DualHardB_Auto`
  is taken. The mark `m_bDualActionAutoEnabled` is read by nobody.
- **`ScopeType3`: the sniper rifle's own first scope** (`eLargeScope`, its value from the start), so nothing to restore.
- **`BiPod`: its effect is in the game, under other names.** The mark `m_bBiPod` makes the scope sway 40 % less (and sets the speed 0.75, which it has already)
  (guide: `ZHM3CameraScope::InitializeWeaponParameters`), but it is set by pistol grip, short barrel, carbon barrel and light frame; the kind
  `UT_BiPod` itself does nothing. No part, no text. **Ours since 29 December: "Bipod"** (`hSteady`, ammo.h, call at 0x5E5C08): the steadiness +0x64 of
  the scope's camera times 0.6; the sway is sine times steadiness times +0x58 (`AddPerturbation`). MP5 0.39 instead of 0.65 (bp2), own submachine
  gun 0.6 instead of 1.0 (sp5, sp6); a player without it keeps the full value.
- **`NightVision`: a mark nobody reads.** Ours (`Night-vision scope`, plus.h) does it.
- **`AmmoACP`, `Ammo127mm`:** names in the program, texts of the ammunition only ("Custom 45ACP Ammo"; the 12.7 mm text is a copy of the
  low velocity one). No effect, no object. Our "Stronger rounds" and "Heavy rounds" cover it.
- No weapon part is left unused: every `W_Bone_*` of the five weapons is shown by some upgrade or from the start.

## The albino disarms bombs (29 December 2026; `src/disarm.h`)

- `IsWeaponRemoteBomb` answers by the item: number 8, not going off yet. Once the albino holds the bomb it leaves its owner's list and the message comes.
- **Where:** not in the Oval Office. After the talk he runs through the West Wing and up the stairs to the terrace (about 60 s); there, round
  -5700, 0, 1000, he goes from cover to cover, always on the side of the stone blocks where the player is not. Only there and while he aims does his script
  look for bombs, and he has to see it: a bomb behind a block is left alone (dis10, dis11).
- **dis12 (one player), dis14 (player 2 of two):** bomb laid where he hides next; he sees it, runs there and has it 0.9 s later, then goes on
  fighting; nobody's list has it any more; the display shows the exclamation mark for everybody, the text was "Remote bomb disarmed".
  dis9: seen, but he was sent on by one of the level's two zones before he had it; then he leaves it.
- That only the mark is shown and the words are on the briefing's info page is the original's way in every mission but the first
  (guide: `ZInfoDisplay::Add`).
- Not tried: the other kinds of our mines (the same item number), a bomb laid by a wire.

## What else is left in the packed files (night of 29 December 2026; `tools/cut/left.py`, `tools/cut/sounds.py`)

All of this is read from the files of the PC version. "Nobody" means: no object of a level, no script of a level and not the program name it.

- **Film nobody starts:** `Movies/Trailer.bik` (2:04 minutes, 720x480), the trailer "Money Talks". All 33 others are started by a level.
- **Help topics of the first mission nobody asks for (16 of 58).** Of things that are gone: `39_HideUnderBed` ("Press X close to a Bed to hide
  under it - and X again to get out", marked NOT IN USE; no movement or code for it found), `26_NightVision` ("Select NightVision Goggles in
  Inventory to turn them ON"), `41_SpecialAction` ("such as "showing photos""), `35_SnipeGuard`. Of things the game can do but never explains:
  sticking bombs on walls, dropping and throwing bombs, disarming, head butt, ledges, reloading with a human shield, binoculars, lock picks.
- **Night vision:** goggles and binoculars (`Equip_Goggles_NV_01`, `Equip_Binoculars_NV_01`) only exist as numbers, without object, model or
  text. It was also a weapon upgrade (`UT_NightVision`, kind 22; guide: hm3weaponupgrade.cpp sets a mark nobody reads), and 47 has a mark
  `m_bNightVisionEnabled` that is only saved and loaded. No picture effect for it was found.
- **Weapon upgrades the program knows but the hideout does not have:** ACP and 12.7 mm ammunition, dual automatic, bipod, a third scope, night
  vision, a fourth extra clip ("3 EXTRA CLIPS", with text).
- **Things without any level, not even the hideout:** butterfly knife, pens, scythe, marine's sword, laxative syringe (with text; the damage type
  is called LAXATIVE_THISISNOTUSED), Browning (text "BULLSEYE.22"), Mauser, fire flasks (text), poison, cello bow, Santa's sack (text), a second
  universal keycard, VIP pass, elephant, laundry cart.
- **Recordings: 228 of the 3,414 in `pc_eng.str` belong to no level.** Among them 47 fainting, 47's death by the nail file, the party girl assassin
  singing (15), the boss of the studio in panic, the sweetheart whimpering, `CutScenes/M04/Dead_CIA_Removed`, a sleeper of mission 7, football
  commentary, slot machines (15), fireworks, music `Title_IntroV1++`, `Title_IntroV2` and `Synth`.
- **Conversations nobody calls** (by group name and code; lines placed as sound objects are not told apart, so look at each first):
  - **M09, `WeddingByHMBride` / `WeddingByHMGroom`: only other takes.** The ceremony held by 47 is in the finished game as a film scene
    (`Hitman_as_Priest_Groom_BlackWidow`, sound `CutScenes/M09/Hitman_As_Priest`, started by the message `PlayHitmanAsPriestAnim`; run lv9b).
    The single lines are from a version in which it was spoken line by line, like the priest's.
  - **M10, `HMCallsSheik` / `SheikhPhoneBadReception`: only other takes.** The call is in the finished game: the phone's action "Redial" sends
    `M10_FakeCall`, the sheik gets up, answers with `ScientistCallsSheik` and walks to a marker while he talks. In the unused line he says he will go
    up to the terrace for a better reception. The item with his number (nowhere in the mission) was probably the earlier way to ring him.
  - M02: `SweetheartAssassinAlertGuards`; M00: `CarolAnneToHitman`; M04: `WardenReportsDeath`, `TherapistFindOrderlyNap`; M06:
    `BadCopsBeatManInAlley`; M08: `KitchenWaiterAdvice`, `VIPWaiterGripes`; M11: `PartyGirlAssassinKillHitman`; M12: `FirstLadyReactDeath`,
    `JanitorIdles`; M13: `HMWakeup`, `DriveAway`, two lines for people put into the oven.
- **M02, the helicopter key** (the owner's guess was right): the mission has the text "Helicopter key required to operate escape vehicle", the zone
  `ExitBox_HelipadKeyCheck`, the message `M02_HeliKeyCheck` (registered by the level, sent by the zone, handled nowhere) and a pilot who sleeps next
  to the pad. The level asks for the key when leaving by helicopter (`m_bHeliKeyRetrieved`, +0x637, PC 0x6B7DB1) but sets it to "has it" at the
  start (0x6B6AD1). So only the key itself is missing: it is in the hideout's file, not in the mission's.
- **M02, guards who look at helmets:** two guards at the roof belong to a group `HelmetCheckGuards`; the pilot's helmet is an unused item.
- **Animations: no result.** 945 of 2,418 names stand nowhere else, but among them are many that are seen in the game (the marines' walk), so they
  must be reached another way. The comparison by name says nothing here.
- Menu files: the pages of the consoles (memory cards, Xbox Live) and the online scoreboards are still in every level.
- **A sword without a blow:** the PC program still has the item number 57 `CloseCombatSword` and an action of its own for it and for a golf club
  (guide: `StartActionCloseCombatSword`), left over from Hitman 2. It only empties the left hand; no swing.

### What the developers left for themselves in the PC program (29 December 2026)

- **Their cheat menu is complete** (`ZWINDOW_CheatMenu`; list 0x65BB40, message 0x65B940, keys 0x65B660, place on the display OSD +0x1AC,
  "is to be drawn" OSD +0x18). The display still draws it and its key ("CheatsMenu", C) is still asked every frame (0x65C259); only nobody
  passes the key on, and nothing ever sets +0x18. The guide's file for it is empty. Opened by a test step (`devmenu`, runs dev1 and dev2, M01, one player):

  | Entry | What it does | Seen |
  |---|---|---|
  | GiveAll | `MSG_GIVEALLITEMS` to 47 | **crashes** the game (reads a wrong address in a copy, from 0x464F08) |
  | Give some | asks for wa2000, cue, mp9, spas | not tried |
  | InfAmmo, InfClip | switches | go on; effect not looked at |
  | Complete level | function 0x65ACB0 | not tried |
  | God mode | switch 0x99B344, read when he is hurt (0x527501) | goes on |
  | Invisible mode | switch 0x99B840, read by what people see (0x52DA69). M03 uses the same one while he hides in a container | goes on |
  | Show enemy vision | switch 0x99B848 | goes on, but nothing in the program reads it |
  | Show OSD | the whole display on or off (0x8031D0) | not switched |
  | Timemultiplier | speed of the game, steps of 0.2 | 1.4 and back, seen |
  | Teleport | the next place of the level's own list (`rTeleportList`) | yes, he stands elsewhere |
  | Beam here | he goes where the camera looks (0x65B370) | he moved a little |
  | Test Cloth | 0x6ABB10, to the level control | nothing seen in M01 |

  Its keys are the numbers 123 down, 124 up, 125 less, 126 more, 13 or 127 do it, 134 close.
- **Their free camera works** (0x5923D0, called every frame by the camera). Its key K is only a text (`DebugKeys={ToggleFreeCam=tap(kb,k);}`). Run
  free1: with the key faked the camera stays behind while 47 walks off, the second press brings it back. Steering it was not tried.
- "Gates" (key Y) is read as well: the camera then draws without the doorways between rooms (camera bit 0x10000). Not tried.
- `CompleteLevel` (Shift+C) is read, but only with `EnableCheats` in the ini, and its key is only a text too. Not tried.
- **Names only, nobody asks for them any more:** `FailLevel`, `InstantKill`, `ShootAtEverything`, `ToggleTexture`, `DisplayGates`, `DisplayLights`,
  `DisplayCameras`, `DisplaySounds`, `DisplayGrid`, `ExplodeR`; the classes `StatisticsTest`, `WeaponTest`, `TestLevelControl`, `ZHM3TestLevel_Amor`.
- **Objects by name:** every level has an overlay `TEST_SCOPE` beside the keyhole and the wardrobe, and a "Placeholder"; M03 `Temp_Jacket` and
  `Temp_Weapon`; M04 seven `Sun_Top_test`; M08 `Item_Cake_01_hack`; M09 a waypoint `01_piss_NOTUSED`; M10 `path_work_old`; M11 the hell club's
  columns, stairs and skull walls are all still called `Placeholder`.

### Hidden settings, the makers' recorder, pictures and models (29 December 2026; `tools/cut/settings.py`, `pictures.py`, `models.py`)

- **Settings.** The PC program still asks `HitmanBloodMoney.ini` for about 130. Among them, read in the program or the guide but not tried:
  `UnlockAllUpgrades`, `NoBriefing`, `FreeCamMode`, `DisableAutoCrouch`, `AlwaysUseDieAnims`, `StereoView`, `EnableDieselPower`,
  `Cheat_Noise` and `Cheat_Violence` (values for the results page), `SaveStats`, `ListenerMode`, the `SimOnline_...` ones (pretend that something
  went wrong online) and `Pack...` for PS2, Xbox, Xbox 360 ("Xenon") and GameCube.
  Tried, nothing to be seen (M01, one player, sv0 to sv3): `ShowFrameRate`, `StereoView`, `EnableDieselPower 1`, `DisableTextures`.
- **`BuildTag Demo`:** the main menu's file has a second start for a demo: straight into the main menu, without the profiles. The level list treats
  the first mission differently as well (guide: levellinking.cpp). Not tried.
- **The makers' recorder: complete and working, but not usable as it was shipped.** `RecordFile name` writes down, `PlayFile name` plays back, both read at 0x453AE9.
  Slot 0x130 of the system object (0x453E20; writes 0x4522F0, reads 0x452620) gets every clock reading, picture time, random start number and random
  number together with the source file and line. In playback the numbers are compared; a random number that differs stops the program (0x4520A4).
  What stood in its way: it sets 500,000,000 bytes aside at once (0x45231D; no room beside our mod), one caller has no file name (kind 17,
  from 0x45A1E4: crash at 0x4523C3), the clock is asked from a second thread too, and `SaveRecordRuntime` leaves out the length of each
  entry, so its file cannot be read.
  With these four put right by the test build (`recblock=60`, `reckeep=1`, `gameini=RecordFile+x.rec`; src/test/heap.h) it runs. **Seen** (M01, one
  player, blind): guard and worker stand on the same spot to the unit in the recording and in two playbacks (rm2a to rm2c); in two ordinary runs both stand
  elsewhere (rm2d, rm2e). 1.3 MB for 11 seconds.
  **Not in it as far as seen:** keys, mouse and our controllers. No entry of that kind came up, and none was found in sysinputwintel.cpp.
- **Pictures:** 2,312 different names in all level files; 95 stand in no material and are named by no other file, 49 of them letters, the rest nearly all
  parts of animated effects. Names tell of the PS2 version (`Door_14_PS2`, `Car_ShelPS2_01`, ...), of a "GFXTechDemo" and of test
  folders with the first names of the makers.
- **Models: no result, and that is one.** Of about 22,000 none is without an object, except parts of the crowds in M06 (28) and M11 (8).
- **Mission 7 again:** its level control is still in the program (guide: levelcontrolm07.cpp), with five targets and nothing else.

## The katana as a weapon of its own (29 December 2026; `src/port.h`, off unless `port=1`)

How it gets into a mission that knows no sword:

- **Models are thrown out while loading.** 0x45C9C0 notes the models of all things that neither lie in the mission nor are 47's ("WeaponHashes",
  "NoHitmanBigWeaponsPurge"; list 0x8C2A08, how many 0x8EAE14), 0x4699A0 cuts them out of the file. Flatline loses 3,154 of 23,086 pieces (142
  models: blood-stained tools, knives, syringes, bombs, parts of the custom weapons). The two models we need are taken off that list.
- **The carrier** is a blood-stained tool (extinguisher 314, hammer 316, pickaxe 318) whose clean one is not in the mission; the game itself only
  puts one into 47's hand after a blow with the clean one. Its part of blood becomes the katana, its pattern (ZItemTemplate) the sword's or a
  knife's: +0x4C hands, +0x50 size, +0xA4 sound, +0xD4 force, +0x160 number.
- **Movements are per mission.** Tighten, swing and stab of the sword are all there only in M00, M02 and M11 (list of the ANM files). Elsewhere the
  game stops at 0x6067F4 and crashes at 0x58B79B, because the movement is missing (ka5, M04). There the katana counts as a knife: number 60,
  `CloseCombatKitchenKnife`, a name of Hitman 2 that no thing of this game has, but which all five places that ask for knives know.
  A string in a mission's file says nothing: `Swing_Sword` stands in the BUF of all of them.
- **M10** has no carrier, **M09** neither sword nor knife movements: no katana there.
- **Names** are asked for in two parts for "Pick up ..." ("AllLevels/Items/<name>", "Shortname"), in one for the inventory.
- **A thing made by us lies in the world** only after SetItemOwner (slot 0x27C) with nobody as owner; then guards see it, fetch it and carry it off.
  47 was not offered it all the same (ka10 to ka13; reason not found; one he has dropped himself is offered). So everybody gets the katana into his inventory at the start instead.

| Mission | Counts as | Seen |
|---|---|---|
| M00 | sword | killed a guard from behind (kr0b) |
| M01, M03, M05, M08 | knife | in the hand, guard attacked, no crash (kz*) |
| M02 | sword | player 2 killed a guest (ka7); dropped and picked up again (ka14) |
| M04 | knife | stab (ka6); restart after everybody died (kres); way out, results, newspaper, next mission (kend4) |
| M06, M11, M12 | knife, sword, knife | in the hand, no crash; a kill not looked at |
| M13 | knife | there; no blow seen, he is under fire from the first second with his pistols drawn (kr13, kr13b) |

- **Not seen:** saving and loading, searches and metal detectors, the thing thrown, contracts. A blood-stained tool of the same kind would look like a
  katana where the carrier can also come about by itself.
- **Force:** as a sword the cane's (20), as a knife a kitchen knife's (4). The value of Hitman 2 was not found (its program is packed; two
  searches gave none).

## The weapon pages with one player (29 December 2026)
Guide: `weaponupgradeselector.h/.cpp`, `weaponselector.cpp`, `upgradeinfo.cpp`, `hm3navigators.cpp`. In the PC program:

- **IUpgradeInterface**, fifteen functions: weapons 0x7A2ABC, equipment 0x7A2A7C. `src/solo.h` answers for the places behind the original's. State 0 to
  buy, 1 a better one is fitted, 2 fitted, 3 not fitted, 4 not yet. The page asks up to one round too far on both sides.
- **ZUpgradeSelector:** list +0x68, chosen place +0x2C8. Backup 0x67E450 (only when the page opens anew), Cancel 0x67E540, keys 0x67FAD0: "Details" by
  button (0x80) is not read in the PC's branch (byte +0x7B of the engine data).
- **ZOpenUpgradeScreen** 0x7A57DC, a row of "Custom weapons": item +0xB8, button +0x68, its picture +0x60, linked +0x8D; slot 3 Click, 8 Setup,
  14 SetText. An `UpgradeType` the game does not know gives item 0. `Clear` 0x6B1B10 ignores weapons that are not 47's own, so we write the chosen one
  to +0x18 of the upgrade utils (game data +0x69C8).
- **Seen in runs** (so5 to so13, ld4 to ld8): one player at 1920x1080, 1280x720 and 1024x768; two players at 2560x1080, four at 1280x720 and 1024x768;
  buying, "Discard" (what was bought is gone again), "Details" with a Desert Eagle, start of the mission with it (recoil 2.00 to 1.60), our equipment in
  the row; `newhud=0` with `moreupgrades=0` is the original's page.
- **Not seen:** a real mouse on these pages, two or three weapons from missions at once, our own equipment bought alone, a change from one to two
  players between two missions.

## Sixth audit (29 December 2026): everything new since the fifth
Read against the guide and the PC program by three readers (weapon pages; display, map and menus; scopes, leaning, scenes, katana), each finding
looked at again before anything was changed. "Run" names the run that shows the repaired state; "read" means from the code only.

| Place | What went wrong | Now | Seen |
|---|---|---|---|
| `solo.h` Price | an original upgrade that needs another part showed only its own price, the game takes both (0x67E5F0 writes "total (own)") | the game's text, in our way of writing: "$350,000 ($200,000)" | p2 |
| `solo.h` Select | after step 2 the choice stood on step 3, a second press bought that as well | stays on what was bought | p4 |
| `solo.h` State | a step taken off again, with a lower one fitted, counted as fitted | compared with the step itself | p4 |
| `solo.h` SoloTake | two Silverballers (type 3) are not the pistol (type 2) for our list: player 1 had none in splitscreen afterwards | the pair counts as the pistol, as in ZStartMission::Click | read |
| `solo.h` rows | with `newhud=0` collected weapons were counted, but had no rows | rows whenever they can be upgraded | p5 |
| `solo.h` SoloMiddle | the word below the chosen one was centred with `newhud=0` too | only with the new look | p5 |
| `plus.h`, `packs.h`, `autosave.h` | loading a profile gave the money back, but our upgrades stayed; a new profile inherited those of a deleted one with its name | LoadProfile (0x7A18BC) reads the file again, CreateNewProfile (0x7A18B8) starts empty | read |
| `camera.h`, `xray.h`, `menu.h` | one player: `g_cam` is 0, so x-ray and night-vision scope showed nothing, marks used the wrong angle | `SoloCam`, `LensOf`, `ScopeCam` | s4, s5 |
| `ammo.h` NightText | the green lay on the tube of the scope as well | `GlassOf`: only the glass | s5 |
| `test/*.h`, `actions.h` | the bot set `g_cam` itself, which hid the fault above in every run with one player | `BotCam` reads it, nothing is set | s1 to s5 |
| `menu.h` Overlay | two lists of what is drawn; for one player seven things were missing in the first, the name of the mine in hand in both | one list (`OvAsk`) | read |
| `display.h` | 300 frames without one of our button signs brought the game's own back, also where none was wanted | only frames count in which one was left out | h3: 11 s in the pause options, the signs stay |
| `lean.h` | after a shot with a long weapon the game mirrors the pose (ANIMCON_Mirror), so 47 leaned the wrong way; LB held stopped him while sneaking or carrying | bit cleared; not in those states | le1 (direction) |
| `port.h` | a second katana after loading | none if he has one | read |
| `film.h` | the reference camera of a scene was read from +0x1AC, which is only the mark that there is one | +0xD4 | read |
| `livemap.h` | the live or corner map closed the map a player had just opened | `LiveHandOver` | read |
| `maps.h`, `ownmap.h` | "Map updated": with several players the map did not open at the new place | `MapHint` | read |
| `device.h` | pictures of the corner map belonged to the old device after a change of it | dropped | read |

**Tidied, nothing plays differently:** the game's small functions have one name each (`GeomOf`, `RefOf`, `EntityAt`, `Entities`, `InZone`, `ItemName`,
`GetXf` in `engine.h`; they were written out up to 27 times); the bot's part of `ReadPad` is in `test/bots.h` (`BotPad`, `BotAlso`); `hDrawFrame` is
split (`FrameLine`, `AbFrame`, `FlagsKeep`, `FlagsBack`, `PutViews`).

Seen on the way:
- The option pages in the game's own drawing (`ownmenu=0`, only in the ini) were too many for the game: its table of menu
  resources holds 1024 (0x563D5F, checks at 0x563A4A and 0x563DA8; h2 against h1, h3). Taken out with the tidying after it: if our
  own page fails, the empty page is left at once until the next level.
- Pause > "Load game" in a mission started directly by a test stops at "Searching for save games" with the check 0x6880D0
  (`ZLoadGameCheck`: no profile is loaded). Also with the game's own look; with a profile `key_save` covers saving and loading.

**Models for our upgrades** (`solo.h`, `hPart`): ZUpgradeInfo::SetupTextGraphic asks GetName twice, for the texts and for the model: FindGeom (slot 0x1EC)
in the group `Get3dGroup` names, PC 0x67D99D. The groups are called like the weapons, that of the equipment `Item_Upgrades`; their parts like the
upgrades (`aUpgradeNames`). The part is hung to the preview camera and afterwards into the group of the page, so a borrowed one is put back first
(AttachGeom 0x218, SetMat 0x8C). `partlog=1` lists what is shown. Seen: m1 (Silverballer, equipment), m2 (shotgun, sniper), n1 (M4, equipment), n2 (SMG). The original's previews were
compared with those of the unmodified page (`newhud=0 moreupgrades=0`; v1, v2 against o1, o2): the same models; the rest by name in n1, n2.

**Marks of our own scopes** (`reticle.h`, `reticle=0` turns them off): the game's lines are the shapes marked `aim` in `scopes.inc`, and the red dots (`own` 3); `ShapeDraw` leaves them
out for a player whose weapon has "Scope" or "Night-vision scope", and only while ours were drawn in one of the last three pictures. Ours are drawn round
the glass (`GlassOf`), after night vision's green. The distance is measured as by the better binoculars: UpdateDigits (PC 0x5E2A80) and
ZCAMERA::GetScreenSelect (0x4E3DF0): a line from near + 25 along the view, mask 0x12, 47 himself left out (SetControl 0x434030), here for each player.
The size comes from the glass of the second camera, or from the opening in the level files (`MaskOpen`). The red dot of a scope is a drawing of its own
after the cross (`ShapeDot`); the dot of a red dot sight stays. The eyepiece of night vision is drawn just before the game's display (`ShapeRing`), so it
lies under it. M4 or W2000 scope with the game's own distance: ours is left out (compared there: 006,7 and 7 M). Night vision's green is cut at the
player's own view; one above the other it ran into the neighbour's. Seen: r6 (one player, all kinds), r8 (the game's nine scopes, `glass=1`), rd (four players, pause), ra, rb (two,
both layouts), rc (`newhud=0`: the game's own). In red dot sights ours do not show, and night vision tints a little of the arched sight's inner rim.
Bullets do not drop: `ZProjectile::FrameUpdate` moves them straight along their axis, `m_fMetersPerSecond` fast; only `ZProjectileBallistic` has gravity.

## Seventh audit and tidying (29 December 2026, afternoon)
The whole code (164 files) was read by four readers who only read (players and drawing; guards, scripts and saves; upgrades and contracts; menus, map and
music); every finding was looked at again in the code before anything was changed. "Read" means from the code only, otherwise the run is named.

| Place | What went wrong | Now | Seen |
|---|---|---|---|
| `xray.h` ThroughScope | all 47s share one camera object, and its mode was asked for everybody: players 2 to 4 had x-ray and night vision only while player 1 looked through a scope too | `CamMode(i)` (`camera.h`): the one place that knows each player's mode | a1: player 2 alone with night vision, then player 3 alone with x-ray |
| `camera.h` FovBy | the mode of players 2 to 4 was read 0x28 beside its place: with "Field of view" names and marks stood too far from the middle in their views | `CamMode` | read |
| `camera.h` hCamUpdate | one player with a controller: the scope did not sway (`g_cam` is 0 then) | `SoloCam` counts too | a4: up to 10 at full stick, settles |
| `keep.h`, `camera.h` RedView | the picture of the live or corner map got a dying player's last picture and redness | the map is left out | read |
| `enter_view.h` Viewer | paused while player 1 is dead and watches somebody in first person: that one's arms hung in the ordinary pose | `g_oneView` | read |
| `device.h` | another device: night vision's small picture and the kept pictures stayed the old one's | `DeviceDrop`, the same as before a reset | read |
| `saves.h` hSave | a save made alone and loaded by several: what several had once saved in that slot came back; in M10 the casino stayed asleep | `KeptAlone` | read |
| `asleep.h` | M11: the crowd's state was not kept with a save | `g_crowdKept` | read |
| `rounds.h`, `deeds.h` WinsNow | a race won in "Open season" ended at once, "X wins!" was never read | the 15 s count from the win | e4: won at 30.1 s, the map starts again at 45.1 s |
| `rounds.h` | own targets for each and nobody left: nothing happened any more | "No targets left", the map starts again | read |
| `kit.h` KitWanted | "Random loadout: Contracts only" worked for one player too, who has no contracts | only with several | read |
| `hits.h`, `bombs.h`, `guards.h`, `scripts.h` | alone, decoy rounds, chain mines and "Everybody armed" did nothing | the marks they need are set for one player as well | chain mines e1, decoy rounds d3 (needs the sound engine on: `DisableAudio=0 mute=1`); "Everybody armed" read |
| `gear.h` | "Heavier coin" knew whose coin it is only from our own inventory list | `CoinsLook`, every ten seconds where that list is not used | read |
| `records.h` | "Player statistics" counted nothing for somebody who plays alone | the game's own figures | a8: one player, "a mission for 1 players" |
| `buttons.h`, `swap.h` | "Press the new button" and "Assign controllers" could not be left with the mouse | the words in the lower strip can be clicked (`FootWords`) | read |
| `swap.h` | "Assign controllers" opened unseen on the newspaper and after a fault of our pages | not opened there | read |
| `loadout.h` | after one fault of our pages the loadout page stayed away until the game was started again | until the next level, like the others (`ExtraOff`) | read |
| `mine.h` | "Mixed" to "Mine only" in the main menu left the game's title music on | chosen anew when the option changes | read |
| `player.h` | the list of music counted as ready with its first file: own menu music could be missing for a whole visit | counts when all folders are read | read |
| `menu.h` | after a fault on the page for a profile's name controllers could only go back | the letters give the controllers back | read |
| `bombs.h` | a mine at the same place in memory as the one that went off last counted as already dealt with | by the time as well | read |

**No fault after all:** the mission clock divides the game's time by 1000 although it runs at 1024 a second: the original's results page reads it that way
too (0x6AEEE2). A text too long for its place does not end the game (`TextTooLong` in `crash.h`).

**Tidied, nothing plays differently:** the game's main objects have a name each (`Sys`, `Engine`, `Drawer`, `RootGroup`, `ScreenW`, `ScreenH`, `GameMs`;
0x81F820 was written out about 90 times); `scopes.h` is three files (`scopeshapes.h`, `binoculars.h`, `scopes.h`); `ContractFrame` and `ContractText` are
split into their steps (compared mechanically: only the frames of the functions changed); the option pages made of the game's own parts are gone
(`ownmenu=0`); 110 comments torn by the formatter were mended.

### Function by function against the guide (29 December 2026, while waiting for the PC)
A list was made of every function of the guide that asks for "Hitman", the first player or the first camera and that neither our code nor these notes name:
359 in 71 files. The ones that can run outside a player's own turn were read, then looked up in the PC program.

| Place in the original | What goes wrong with 2 to 4 players | Result |
|---|---|---|
| `ZProjectile::PlayerBulletMissController` 0x53FDA0 | goes through four player slots, only the first is filled: the others never hear a bullet pass | fixed, `four.h`, `fourslots` |
| `CRequestElevatorManager::PlaceHitmanRequest`, written at 0x5C4082 | one floor remembered: a second player's button wiped out the first one's | fixed, `four.h`, `liftqueue`; c1: three players, the third floor waits and is served |
| `ZHM3Actor::PlayFootStep` 0x63D580 | steps match the ground, with dust, only near the current 47 | fixed, `four.h`, `stepsound`; d4 |
| `ZHM3ClipParticleControl::SpawnClipAtMatPosSpeed` 0x64C7B0 | a guard's dropped magazine only within 2000 of the current 47 | fixed, `four.h`, `clipsnear` |
| `ZMovementBase::CheckCollision` 0x525AE0 | pushes players apart who stand in each other, again for four slots: does nothing with one filled | an option, "Players bump into each other" (key `bump`, off at first; owner, 29 December), `four.h`: b4 without it: player 2 walks straight through player 1; f1 with it: he stops 92 before him |
| (ours) `saves.h` SaveBack, `arms.h` | one player: our data about his weapons was not brought back with a save (a6: listed before, nothing after), so scope, night vision and special ammunition did nothing after loading; a save made alone and loaded by several switched them off for everybody | fixed: kept and brought back for one player too, `ArmsBackAlone` for the mixed case; f2: the rifle's set is there after loading |
| `CDoorBase::BlockingObject` | only the last 47 in the way of a door is measured | left, two players in one doorway |
| `CDoorBase::RequestOpen` 0x5B8B00 | "stop picking" goes to the first slot | no fault: nobody handles the message, 47 looks at the door himself |
| camera and body, fight list, search boxes, metal detector, clothes list, losing sight, pushing, last position, net of paths, knife and shove counters | | handled already |
| missions: M00 ammunition, M02 exits, M03 rifle, M04 pick-ups and syringe, M05 dart gun and garage, M08 pick-ups, M09 alligators, M11 crate, M12 suitcase | run in the turn of the player who does it, or concern nobody | no fault, read |

### Own money, and when upgrades are for sale (29 December 2026)
- `purse.h`: a bank per player and difficulty. Player 1's is the account in the profile, the others' stand in `upgrades.txt` as kinds below zero
  (-50 - 10 * difficulty - player; the shares of the version of 16:02 were -10..., they are not read any more). What the game takes out of the account
  (`IncMoney`: hints, bribes) is seen at the next look, and the others give player 1 their part (`PurseLevel`, tested without the game in `dry.sh`).
- `bought.h`: who has bought what, on top of the profile and `upgrades.txt`, which go on holding everything anybody has bought. A file of its own,
  `bought.txt`: `profile|player|kind:bits` (1 to 36 our steps, 0 our equipment, 100 + 10 * difficulty the original's parts, + 9 its equipment). What is
  bought but on nobody's list goes to all (`BoughtShare`). Asked through `PartsOf`, `StepsOf`, `GearNot`, which let everything through with the option off
- Seen in runs (29 December): v3 player 2 buys a silencer, his pistol has it in M04 (parts 200, recoil 1.50 to -0.75), player 1 has nothing of it; v5 with
  four players, it is still his alone before the next mission, player 1 still sees the price; r2 "Restart" on the results: 150000 taken back from everybody.
  `packall` in a test puts bare weapons into the case and wipes bought parts: leave it out when parts are looked at
- "Restart" on the first results page is chosen with left and A, Y does nothing there (r1, r2; also with the game's own page): the sign is gone
- The bribes page needs `BribesShown()` in `OvAsk` (menu.h), the one place that decides whether there is anything to draw; without it the page stays empty
- `AllForSale` (`cheats.h`): missions done are counted in `lCompletedLevelsFlags` (header +8), without bit 0, the training mission. The game's pages ask
  through `UnlockAllUpgrades`, ours through `LoadOpen`.
  p5: "From the start", "Extra ammo" could be bought although it said "Later" before (p2). The choices by number of missions: read only.
- Mission pay (`PurseMission`, `PursePaid`, `PurseOwn`): each player's own table of the results (`g_result`, left.h) goes through the game's own functions:
  bonus 0x6CFE50 (violence +8, noise +4, special +0xC), special rating 0x6D0130, costs 0x6CF300 (none on Rookie). The table of the mission is at 0x9B2538,
  its sum at +0xA0. The money comes into the account after the rating is asked, so the banks follow when the level is let go. When a mission is played
  again, the game pays the bonus and of the rest only what is better than last time; so do the banks, without costs of their own. "Restart" on the pages
  after a mission takes the pay back (`PurseUndone`, by the mission's bit in `lCompletedLevelsFlags`).

## Randomiser (29 December 2026; `src/randomiser.h`)

| Thing | Where in the PC program | Guide | How known |
|---|---|---|---|
| List of missions | `ZLevelList` Setup 0x68AC20, GetText 0x68AC70, Click 0x68AD10 | `levellist.cpp` | runs ra1 to ra7 |
| The game's own string has three pointers: begin, end, end of the room | 0x5A42D0, 0x5A43D0 | - | ra1 crashed with one |
| Figure of a body | base +0x68; slot 0x28C takes a number, then slot 0x2C4(1), then the drawing list 0x4682D0 +0x68 | `CopyGeometryFrom` | rf1, lk1 |
| Variant of the figure; the next one is the same without clothes | person +0x4C | `OnChangeNude` | bo1 |
| How many variants the figure has | person +0xB4C | `m_iNumVariants` | measured in bo1: 15 for the guards, 13 for the nurses, 23 for the patients |
| Clothes 47 gets from somebody | person +0x904 | `m_rHitmanAs` | bo1 |
| Weapon and its pattern | person +0x908, +0x90C; slots 0x668 to 0x674 | `m_rWeapon`, `m_rWeaponTemplate` | read, ar2 |
| "His weapon is made" | person +0xA3D, value 4 | `m_bWeaponCreated` | read at 0x638A8A; with 1 instead 20 of 20 came out without (ar2) |
| Make and hide his weapon | 0x639520 | `CreateAndHideWeapon` | ar3 |
| Kind of a weapon | pattern, slot 0x2B4: 0 pistol, 1 revolver, 2 submachine gun, 3 machine gun, 4 rifle, 5 pump gun, 6 shotgun | `GetWeaponType` | names and numbers fit in ar1 |
| Models thrown out while loading | list 0x8C2A08, count 0x8EAE14, cut by 0x4699A0 (`hPurge`, `port.h`) | `PurgePrimBuffer` | ab1, ab4 |
| Place an item, destroy it | item slots 0x260, 0x298 | `Place`, `Delete` | ar3 |

- All weapons of people are made before the players are there, so each one is destroyed and made again. A new one is hidden; whoever holds his must have it shown first (ar5).
- While a mission loads, the game throws out the model of each weapon that neither lies there nor is in 47's loadout: M04 kept 2 guns, M01 4. The pattern stays, so
  people had guns nobody could see (ar5 to ar11). Now nothing is thrown out, in a run or not (`allmodels=0`: as before; gun roulette, report 151):
  all 22 have their model (ab1: 139 models stay, ab4: 157), and the free addresses do not get fewer (M01: 625 MB with and without). `RaSeen` hands out only
  patterns with a part "Ground01".
- A pattern may only be asked for its kind when the item is a weapon (0x99A958): the first thing lying around was a box, and that crashed (ar3).
- The weapons of the players are drawn when the mission loads, before anybody is there. A new number after a restart has to come before that (`RandAgain`, called from `kit.h`).
- Each save slot keeps its run, because a restart may have drawn another one since.
- The guns that are replaced stay in the mission, hidden and nobody's. Scripts note a gun at the start and ask for it later: a guest of M09 shoots into the air, and with his
  gun destroyed the game fell over at 0x6A6008 (nm09; `Zhm3Actor__Playfireweaponsound`). That sound is now the one of the new gun (`hAirShot`).
- Swapping where people stand was left out: their scripts walk them back, and with shuffled looks another person stands in every place anyway.
- M00 with `early=1` (no00): 27 people armed, 39 with another look, 2 targets.
- **Not run:** a run number typed in, targets "Of the mission", "Your weapons" off (choosing in the briefing), "Everything on or off", its page with the mouse,
  hats and body containers with shuffled looks. Real controllers for the signs in the menus: only people can.

## Wacky upgrades and the mission list, reports 158 to 162 (30 December 2026)
- **Player 1's number when he plays alone.** `P[1].ref` was only filled in when player 2 appeared (`spawn.h`), so with one player `ByRef` and `OwnedBy` knew nobody:
  the magazine was not refilled, armed civilians aimed at nobody. Now `frame.h` sets it together with `P[1].geom`.
- **Automatic fire** counts on its own (guide: `ZItemWeapon::FireStart`; PC +0x9C, down at 0x514100, way of firing +0xA8 = 4). `CheatBurst` keeps that count at
  the size of the magazine while the trigger is held. Runs en0 (`burstendless=0`: 25 shots, then nothing with a full magazine) and en1 (6 s, still firing).
- **Being hit only leaves a note in a person's script**; the health goes in its next turn (guide: `Alllevels_Basefunc_on_actordamage` calls `ApplyDamage`, `DeadState`).
  Whoever shoots because of us had no turns (`RageStops`), so he could not be hurt. `RageTold` gives them back for 1.5 s after a hit (0x921, 0x92F) and ends it when
  something takes hold of him (0x924 shield, 0x92B pushed, 0x92C falling, 0x92D unconscious, 0x92E dead, 0x932 disarmed, 0x933 strangled). 0x923 is an alarm message
  and comes all the time. `ragehurt=0`: as before.
- **`ZActionPutItem` uses the hand's item before asking whether there is one** (begin 0x51FEF0, end 0x520080, each frame 0x520010; table 0x7748A0): crash at 0x520094 when
  the gun was gone already (am3, am40 in M09). `RageHook`, `emptyhand=0`: as before.
- **The mission list asks its data which row to begin with** (guide: `ZGUIList::SetFocus`, `ZListDataInterface::GetFocus`; table slot 0x7A4894) and got 0, the hideout.
  The game opens that list by itself after a mission that was chosen in it, so one press led there (runs un1 and key_hit had shown it, unnoticed). Even the press on "Yes" of "Quit" was enough: it is still held
  when the list opens (qt0). `ListTooSoon`: nothing counts in its first second. `listrow=0`: as before.
- **Guns by lot** (`RageGun`, `armedlot=0`: always the first small one, which was the Silverballer): the Randomiser's list (`RaGuns`) without the Mausers, made once per level.
  Run rg1 (M09, five at once): 21 kinds, seen in hands: a scoped rifle and revolvers, in the log M14 and USP too; some guests have a revolver of their own.
- `key.sh`, check `hit`: ends in the briefing of Curtains Down now; the last presses had led to the hideout before.
- Test steps: `turn @armed`, settings `armedtest`, `armedmany`, `ragehurt`, `emptyhand`, `burstendless`, `listrow`.

## The evening of 30 December: reports 163 to 183

### Melee weapons in the Randomiser
- The patterns are all there in every mission, but the movements are not: 47 needs four to six of his own for each kind (`BLOWS` in `kit.h`; names "/CloseCombat/..."),
  and with one missing the game falls over at the first blow (0x6067F4, 0x58B79B; ka5). `GetAnimHeaderFromHandleName` (0x519040) answers 0 for one that is missing: `CanStrike`.
- The hammer's part on the ground is called "Ground_Hammer_01_00", not "Ground01". Runs meM01, meM03, meM05, meM11.

### Who is a target (164, 175), who is on the map (163, 174)
- On harder difficulties the map refuses signs for people (`AddIcon` 0x663390, slot 0x79F9B8), so with one player nobody but the mission's own targets could be drawn:
  pr0 without the repair 0 people, pr1 with it 20. Runs tg1 (Normal), tg2 (Expert), tg3 (Professional): the drawn ones have role 3 and the target's sign, the
  originals are ordinary people, and killing them changes nothing.
- The original draws every sign only on the floor that is looked at (guide: `CIngameMap::IsIconVisible`). Run tg1, step `mapcount`: nobody missing or too many on four floors.
- Which floor somebody is on: `FindMapGroup` (PC 0x6651A0) goes by the room, and only where a room belongs to several floors by boxes. Test step `stairs TEXT N` puts player 1 on places
  of everything with that name. Flatline (sta1, sta2): `M04_MainBld_Staircase_101` is "1st floor" from height -520 to 0, the stairs to the 2nd floor change at about half height, no place
  is on no floor. Ours is at most ten pictures behind.
- **`SMapText` on the PC:** the words begin at +8 (0x665BD7), not at +5 as in the guide. `MapText` had it wrong, so our map left out every word a level writes itself (M04: `M04/Map/Medical1stFloor`).

### From the menu into a run and out again (165, 166, 171, 176)
- Before a mission stands `Mxx_Premission` (briefing and weapons), after it `Mxx_postmission` (results), then the newspaper, then `saveandcontinue`, and only that
  last one writes the profile. There is no `Mxx_briefing` on the PC, and the game went back to the menu instead (rl5: now briefing, mission, death, Restart, try 2).
- Results (rs1): the profile's 0x5E90 bytes are kept before the page comes and put back when anything else is loaded. Account 277,000 before, 422,000 on the page, 277,000 after.
- The picture is black from the draw until places, clothes and targets are done, 0.4 s instead of 1.7 s (cv1).

### Ways of moving (177; `RaMoves`)
- The mark for kinds of people (+0x80, guide `m_iAnimVariationFlags`) is 0 for everybody in M01, M05 and M10: not used by the levels.
- Everybody has a collection instead ("anmcol:animationdatabase#M03_TouristFemale", figure +0x70): table +0x74, list of places +0x78 (guide: `ZAnimVariationBuffer`;
  read by 0x430E70, nothing else). M01 and M03 have 9 to 11 each with 555 to 620 of about 650 movements; one lacks at most 22 of another's. Women walk by
  "Female_Reg" or "Female_Fat", men by "Male_Reg".
- Each person gets a list of our own that leads to another table, and to his own for what is missing there. Places in it are distances from the start of his own table, so
  they may lead anywhere. How fast he walks is measured when a set of movements begins (0x505460), so it begins anew.
- mvM03: 63 of 66 people move by another collection, 42 walk in another way. Test steps `moves`. **Not run:** loading a save during such a run.

### Drawn loadout (180; `kit.h`)
- Pistol, submachine gun, two-handed weapon, something for close range. What fits the holster is the game's own size (+0x50 of the pattern): all six submachine guns are small.
- The game puts large weapons into the crate (`InitializeLevelLinking`; without a crate into the hand) and its own sniper rifle into a case. `KitSmall` answers "small" for
  the drawn one while its owner is asked, so it stays in the inventory; 0x5FEE2F and 0x5FEE3B give no case. Runs ktM04, k4 (four players: each has all four, player 4 took his shotgun out).

### Suit and weapons left behind in the rank (178; `BehindNow` in `left.h`)
- The game writes both into its table only at the end of the level. Worked out the same way meanwhile: weapons at the start (level control +0x1B4) less what is carried
  and what lies in the crates (+0x2C4, +0x2C8; 0x656A60). Each costs 5 %, on Professional only. Run su1 (`rankdiff=3`): Silent Assassin to Professional, "Suit left behind".
  On the other difficulties it is said, but the rank stays.

### Dying (182; `GiveUp` in `dying.h`)
- The death scene ends by "EndDeathSequence", Esc on the PC, Start on the consoles (guide: `pcpadbindings.cpp`); no button of ours had it. The last stand before
  it cannot be cut short in the original. Alone both together took 32 s. Now Start or Esc ends the last stand when nobody is left to help, and Start or A the scene (de1: 5 s).

### Upgrades in several steps with one player (183; `solo.h`)
- Only the next step was listed. Now all steps are, like the original's two silencers. The price is written as its own (`CreateCostString`): "total (own)".

### Not brought about
- **Leaning alone with a controller (179):** le3, lo1, lo2 (`players=1`), lo3 (after the map and after the inventory): works. The controller is played by the test there.
- **Keyhole slow (181):** M05, first floor, `keyhole D02A_Door_01_02$`: 59 frames a second before and while looking, at 1280x720 and at 3840x2160; four players 57.
- **Randomised although not picked (173):** rg2. **47 outside the building (172):** 36 draws in M10 and M11, all in proper places.

### Test steps and settings new here
`moves`, `keyhole NAME`, `mapcount`, `marks`, `places N`, `@melee2`; `rankdiff`, `rankleft`, `deck`, `randauto`, `randcover`, `randresults`, `placelist`.

### 184 and 172: what is different on a Steam Deck (30 December)

- The Deck runs DXVK too, but Proton keeps it in the Windows folder, so the mod took it for Windows' own Direct3D and let the game
  lock whole buffers. Now it is measured under Proton (`PiecesPay`, `vbuf.h`): pieces are used only if they are really cheaper.
  Test: `proton=1`.
- The standstill of 184: frames in the report `ShapeSearch` -> `d3d9.dll` -> `memcpy`. `ShapeSearch` opened the vertex buffer for
  every possible place of every shape. DXVK copies at `Unlock` what was locked (its source, `D3D9DeviceEx::FlushBuffer`), or all of
  it with `d3d9.ignoreDefaultBufferLockRange = True`. **With that line in `W\game\dxvk.conf` this PC behaves like the Deck**: version
  before stands still at the same picture (de2), now not (ded).
- Now: one read for a search; from the third look at a buffer in one picture a copy of the whole of it is used until the game writes
  into its buffers again (`ShapeWhole`); a red dot is looked for every 30 pictures. **Never copy a dynamic buffer** (the 128 KB list of
  corner numbers): the game changes it behind our back, and DXVK never copies those.
- A run that stands still now fails (`tools/check.py`, `freezeafter=15`). Before, it said "ok".
- 172, the black level: the engine asks for the lights of a thing once (0x47FF10, about 1,000 times in the first seconds, then never),
  see `LitAgain` in `lights.h`. Every log now has a line with models, triangles, rooms and lights every 5 s. Refuted: a restart alone
  (rm1, rmM11), the game's debug switch 0x90C850 (nothing in the program sets it), the camera's room (`ROOT` is usual outdoors).

### 169 and 170: upgrades, music and gun sounds by lot (30 December)
- `KitPlus` (`packs.h`) draws the steps after the guns, from the same seed. `PlusFits` (`bought.h`) lets them count without having been bought; only what fits a gun in a mission asks it.
  The pages before a mission go on asking `PlusMay`: the last mission's draw still stands there, and everything would have looked bought (found while reading, never published).
- Test switch `kitplus=1`: a mission started directly becomes a run only after the loadout is dealt. `randomkit=2 randomkitall=1 seed=7` gives the same guns every time.
- `RandTune` (`unheard.h`): 16 calm and 8 alarm pieces, those the mission has a sound for, in one closed ring each, so nobody keeps his place. M01 has 15 and all 8. Places to begin at
  (+0x1AAC, `m_fLastPauseTime` in an alarm) belong to the piece asked for and are set to 0 for the call.
- `RandShot` (`ammo.h`): the list of sounds of another gun (template +0x74), kind 1 loud, 9 and 10 silenced. M01 has 24 guns with a loud one.
- With one player the game stands still while the inventory is held open. A test that holds it for seconds fails the check "characters wait for their turn"; no fault.
- `die` without a name strikes down everybody near who has none. A player dies by `hurt 5000`.

### Two faults of the Randomiser nobody had reported (30 December)
- **"Save game" hung at "Checking Memory Card"** in every run (runs sv1, sv4), also in 0036. The save page looks the profile up in a list (`GetProfileInfo`, PC 0x6737D0, slot 34 of the
  table 0x7A188C); in a mission started by lot that list was empty (0 bytes), and the page for "not found" exists only on consoles. `hProfileInfo` (`autosave.h`) has the list read again
  (slot 15, `EnumerateProfiles` 0x675750). **Slot 17 is `SaveGame` itself**: called by mistake once, in the test copy. Check `lot` in `key.sh`.
- **$5,000 for a suit left behind** although the run began in other clothes (run rs3). With several players `hRate` had it right, with one the game's own bill stood. Now the same for one,
  and a save keeps the mark (`RaKept::dressed`).

## 30 December, midday: maps of all missions, parts of the display, letters

- **Maps compared (observed):** every floor of all 13 missions, original (`newhud=0`) beside ours (`newhud=1`). Plans, floors, people and signs agree. Corrected: "Salsa / Bar" (M06) has
  two lines; a 47 outside the picture (M09) is not drawn at its edge any more when somebody plays alone or has opened the map. In Requiem a hit closes the map, as in the original; it was
  caught with pictures every 0.13 s. The red sign in M06 stands in another house from run to run in both maps (observed; not looked up).
- **Places on the display (`g_spots`, overlay.h; `SpotsOf`, menu.h).** Each part notes its rectangle once a frame; `NoteDown` moves a notice below whatever is there. The game's message sign:
  25 to 52 dots from the top, place at ZOSD+0xA8 on the PC (guide `m_pInfoPos` 0xA4), found by its value (`SignPlace`). Test: step `crowd`, setting `uiclash=1`.
- **Letters (art/letters.py `stand`).** `fit` moved the edges of each letter by itself: feet of the capitals between 0.88 and 1.25 dots, tops between -13.88 and -13.5. All get the middle
  value of their font now (accents, Q, descenders excepted). `letterlog=1` also writes where a letter's picture begins, which the script needs. Sharp letters from 1.005 times on (was 1.05: the
  Deck's 1.04 fell through), our own text at every size, its lines begin on a whole dot of the screen.

## 30 December, afternoon: Requiem together, the pages of options, compass, people far away

- **All lie down in Requiem (`waking.h`, report 186; `wakeup=0` switches it off).** The others are made when player 1 *begins* to get up instead of when he is up, and get his movement
  (PC table 0x7943FC) with +0x4D8 to +0x4E0 copied; `StartGetUp` is 0x6268E0. The movement carries everybody 46 and 119 units the way player 1 gets off the table, so they lie on that side
  (`WakePlace`: floor where he lies and where he ends, nothing between). Its places are those of the hips, 100 above the feet: held at the height of the feet all three went through the floor
  (runs wk1 to wk4). The priest as a shield stays player 1's alone.
- **Our pages react faster (report 188).** The 200 ms of fading in are gone (`ownfade`). `OpenedBy` (options.h): after a page has opened only the key that did it is ignored until it is let go
  of, every other key counts at once; before, all had to be let go of (`keyfast=0`). Holding a direction: the game's own menus repeat after 0.2 s + 0.15 s, then every 0.15 s
  (guide: ZWinInput::Update); ours after 0.4 s, then every 0.11 s: left as it is.
- **New order of the pages (report 190).** `TOPS` in options.h: the entries in the game's options, in their order; a page may hold only pages ("Game modes"). Keys in options.ini unchanged.
- **Compass of the map (report 189, `art/mapcompass.py`).** Measured on the original's map at 1280x720. The emblem's place and size were fitted by calculation against four maps.
- **People far away (report 191, `PeopleFine` in lod.h).** `DisableCharacterLOD` does nothing on the PC: 0x46843C asks for it, the next call uses fixed numbers. So the table of the levels for
  people (render object +0x110) is set to 0, the finest, as in the game's own row for "never simpler". M06 lobby, one view: 110,157 triangles without, 128,401 with it, both 60 fps.
- **An alarm that came once.** Check `lot`, M06, 12 s after loading: engine check at 0x433F47 and 0x4BC605, a place that is no number, on the way from 0x59DAA0 (a script lets somebody put down what
  he holds). In no run before; the same run number did not do it again, with or without loading. Cause not known. `hPutDown` (fixes.h) puts such a thing where the person stands, and the recorder
  now names the things involved (`CheckWho`). Whether the bad number came from there is derived, not seen.

## 30 December, evening: the picture effects one by one (report 192, `effects.h`)
- **Where they are.** Guide: `ZPostFilter`, `ZPostFilterEvent::MixPalettes`. PC: the filter works through its effects in 0x4AB8F0 (table 0x764C34, third place), once for every view: 0x4AAB10 glow,
  0x4AAD40 blur far away and the colours near/far, 0x4A9B40 shimmer (+0x78), 0x4AB720 glare, 0x4AB500 last picture (`keep.h`), 0x4A8140 colour fringes, 0x4A8710 grain, 0x4A5500 end. Each leaves itself out at
  strength 0. Strengths in the filter as in the guide: +0x10, +0x18, +0x30, +0x3C to +0x50, +0x5C, +0x60, +0x70.
- **Colours.** Mixer 0x536400 (only caller 0x538A01), event +0x30 filter, +0x34 base data, +0x38 number of sources, from +0x3C on the sources (+0 strength, +0x24 importance, +0x28 data; data +0x64
  the numbers of the tables). Result: 12 textures from filter +0x110 on, 256x1 or 1x256, A8R8G8B8. A plain table is i<<16, i<<8, i (seen in stages 2 and 3 of M06).
- **The trap.** The fade at the start and end of a mission (`ZHM3LevelControl::PostFilterFade`), waking up in Requiem and the red picture go through the same tables, as more important sources.
  So only the share of importance 0 (level and areas) is replaced. While something more important is there, the mixer runs once more with the level alone, to know its part.
- **Observed.** fx2 (M06): average red 87, 78, 67 for original, half, off, and 87 again after switching back. fy4/fy5: the fade takes the same time with and without. fy3 (M05, four players): the red
  picture comes in the view of the one who is dying only, with colours off. fy1 (M02): glare off takes the dazzling white from the snow.
- `effectlog=1`: strengths, tables, and once for each level the strongest value of every effect in all its areas (`AreasSay`).
- All 13 missions looked through: 456 areas in twelve of them (Requiem has none), every one of importance 0. Every effect is used somewhere: glow in all twelve, grain in eleven, glare in ten, colour
  fringes in ten, last picture in six, blur far away in four (M01, M04, M05, M06).

## 30 December, night: the Randomiser's reports 194 to 205
- **Drawn upgrades (202, 205).** `PlusApply` cut the steps down to the bought ones (`PlusMay`), although `PlusFits` had already decided. Names were shown, values stayed. `StepOf` and `hSize` asked again
  too. Now decided once, when a gun is fitted. Sign in a log: "own weapon ..., steps X" with the same number before and in brackets.
- **Death ends the run (203).** `RaEscape` skipped dying players, so no exit was "known" and `RaFinish(now, 0)` ran ("done by player 0"). Now only with somebody alive.
- **Crash at 0x459780 (204).** `Fires` called slot 0x2C0 of every pattern. Only weapon patterns have it (0x50E9E0); an ordinary item has SendCommand (0x4E7640) there, called with an empty message.
  Found by the return address into our dll and the list of `RandShot` on the stack.
- **Objectives.** `objectives.h`: the game's own list is answered with ours while a run has drawn targets; the original ticks are kept apart (`g_objStory`).
- **Own decoder.** `decode.h`, `dr_libs`: under Proton ours first, elsewhere Windows first; each stands in for the other. Same length, loudness within 0.01 dB. `decoder=1|2` forces one.
- **Melee weapons that can be given,** by the movements a mission has: M01 5 to 6 kinds, M02 2, M03 2 to 3, M04 4, M05 3, M06 4, M08 3, M09 1 (shovel), M10 none, M11 3.
- **Not seen:** a found gun's steps after saving and loading; own music on a real Deck.

## 30 December, night: voices (report 201)
- A person's voice is the number at +0x20C, a list of up to 72 recordings by situation (guide: `eAudioType`). Looked up at 0x63B233 (PlaySpeech) and 0x636BD3 (PlaySpeechWithFilter), both patched to
  `hSays`. Conversations name their recording and use PlaySpeechResource. Remarks have no subtitles in the original.
- **Observed** (`voicelog=1`, `voicetest=1`): M05 10 voices for 31 people, M03 12 for 66, M04 12 for 44. Guards have about 68 situations, others 47 to 49. 224 remarks made in M03 and M04, none
  without a sound. Some lists differ but use the same recordings; from a quarter on they count as the same speaker.
- **Not heard by us:** the runs are silent, so only that a sound was made is known.

## 30 December, late: reports 206 to 217
- **Scope hitch (213).** While somebody looks through a scope, every new drawing of up to 1200 triangles was searched for parts of scopes (`ShapeMerged`). In the picture in which a scope goes up
  that is about 180 drawings at once. Measured here with DXVK as on the Deck: first second 215 ms of ours; the game's own scopes (`scopes=0`) have no such picture. Now a piece is only looked for
  where two triangles share no corner, the pair of 48 + 32 triangles is searched at once, and all other drawings get one millisecond of a picture together.
  Tried and dropped: opening the buffers "only to read" makes DXVK wait for the graphics card (18 ms became 224). A line "scope: N pictures in ..." is written when more than 60 ms of 60 pictures were
  ours. No merged drawing was met in M04 with all nine scopes (gl1).
- **Quick hands (211).** Worked, but was hardly seen: 2.36 s without, 2.06 s at step 1, 1.58 s at step 3 (HK USP, M04). Values raised from 15/30/50 to 50/100/200 % faster.
- **Explosive rounds (212).** Every bullet passes the question about piercing (0x540280) with what it has met (+0x54, place +0xC). Things and walls explode from there (`BlastAt`, in the next
  picture), people as before. Seen: 4 of 4 shots at a wall (bl1).
- **Night vision alone (207)** gave no scope: only the step "Scope" switched it on. Seen working (nv2).
- **Other sounds (209, 214).** Every sound begins in `ZDllSound::AddSound` (0x4C51C0) with its place in the mission's sound data. Records there: type +0, name +8, sound: endless +0x28 bit 0; set:
  list +0x14, number +0x18. Counts and lists by type: first word of the data, +12 and +112. The folder in the name says what it is. 47's pain is `hitman/pain` and `hitman/die`, not a voice.
- **Rank tracker and camera (215).** The reason was only said when the rank's name changed; one time on camera often does not change it. Now said each time, also when the tape has been taken.
- **Rampage and "Everybody armed" (217).** The hit one got the shooter's own gun, so often a Silverballer: now by lot. The movements for drawing (`UB_Pull_Gun_Right`) and holding a pistol
  (`UB_1P_Hold_Taurus`) are 47's own for everybody in the original, guards too (`ragemoves=1`, M05). What differs from a guard is that ours stand still and turn: their script has no turn, and a
  civilian's has no fighting in it. Open.
- **Upgrades on items (210).** `RandGearDraw` in packs.h: by run number and player; `GearHas` and `WackyHas` answer from it. The original's own hang on the profile and are left out.
- **The dark level on the Deck (172), brought about and repaired.** Sign in the log: "graphics memory free" 4052 instead of 4035 MB, in both logs with the fault, in none of 47 readings without.
  Those 17 MB are the pictures of `ZPostFilter` (3 of the size of the screen at +0xE0, +0xE4, +0x154, 3 of half at +0xFC, one of a quarter at +0x14C). Table 0x764C34: slot 6 new size (0x4A93E0),
  7 give back (0x4A6890), 8 make (0x4A5BF0), 2 work (0x4AB8F0). Slot 8 returns without a word if the view's +0x16AC is set, its +0x15FC (`PixelShaderVersion` of the card, read once at the
  start) is 0, or +0x84 of 0x8ABA30 (`PostFilterLOD`) is 0 and slot 0x44 of 0x81F83C says no. Left out on purpose (`fxskip=2`): black world, display and lamps stay (fxa). `FxFrame` in effects.h
  sees a filter working without pictures and calls slot 8 again, normal picture (fxb). `fxspoil=1..3` brings about one condition each. Which one it is on the Deck: lines "effects:" of the next log.
  Refuted on the way: lights not looked up; the set of pictures of 0x4883E0 (stays the same over a restart).
- Always look at which build a run came from: the first fxa was the build before (the new one had not compiled) and "showed" that the missing filter does no harm.
- All three conditions brought about and repaired (fxt11, fxt21, fxt31). After the third (`PostFilterLOD` 0) the colours are a little cooler: the mission was loaded without the colour tables. Sound tests need `DisableAudio=0 mute=2`, `saveload.sh` switches the sound off.

## 30 December, night: reports 221 to 227

- **Moving people:** a person's body is put back to his marker for walking in every frame (guide: `ZActor::UpdatePosition`, `m_pkBoid->m_Tracker`).
  `RootTo` alone does nothing for somebody who stands (ho4: 493 away for 4 s). 0x5A0D50, the scripts' function, moves both (`PersonTo`).
- **Moving a 47:** `MovePlayer` with a small step is undone too, a large one stays. Whoever pulls has to go on from his own last place (`g_holeOwn`).
- **Speed of a 47:** `ZHM3MovementPrimaryMove::CalcNewSpeed`, PC 0x61D710, slot 27 of 0x793274, player at +0x38, speed in the third argument.
  Walls, stairs and legs fit by themselves. `GetSpeedModifier` is never asked. st1/st2: 1011 without, 1319 stimulant, 2334 energy drink.
- The list `g_guard` is complete with one player as well (32 people, ho7). A first theory said otherwise and was wrong.
- **Lesson:** "seen working" on 27 December for the black hole and the energy drink was not measured. A test of an effect has to log the effect.
- Tests: `holelog=1`, `levelodd=1..6`, `pills` (play.h).

### 172 again: why the filter has no pictures (30 December, evening)
- Log of the owner's Deck: seven repairs by the net in one evening, all in missions; twice the main menu had no "pictures made" (the net asked for a running mission), and the crash in M06 stands in our FxSay with a filter that was already gone (its memory held something else).
- **Cause, read in the program:** 0x4AE990 makes a filter for every level (0x4A5190, noted in 0x90C668) and calls its slot 6 (0x4A93E0) with the view's rectangle. That compares it with +0x1B0 to +0x1BC and makes the pictures (slot 8) only if one differs. 0x4A5190 clears most fields, not these four. New filter in the old one's memory = same size = no pictures. A fault of the original.
- The destructor calls the freeing function directly (0x4A947B), so a hook in the table does not see it; 0x90C668 is the only safe word on which filter exists.
- hFxNew clears the four fields. Tests: fxstale=1 leaves the last size in new filters, fxnew=0 as in the original, fxagain=0 without the net.
- fs3 and fs4 (main menu, then Death of a Showman, fxstale=1 fxagain=0): without hFxNew the world is black as on the photo, with it the pictures are made and all is right.

### 192: picture controls (30 December)
- picture.h, once for every view right after the game's filter, before the display. The program for the graphics card is picture.hlsl; after a change run tools/shader.py (compiler of Windows).
- Runs pc1 and pc2 (M01, without and with), pc3 (M11, four players, 0 % colour: all four views, names and display keep their colours, 60 pictures a second).

### Reports 224 to 244: what was learned (30 December)
- Stripes with the scopes (239): under DXVK a state block of all states gives the stream back without its offset after DrawPrimitiveUP. StreamKeep (device.h) and OvEnd put it back by hand.
- Edge of the scopes: corner numbers above 65535 are usual in large levels; what counts is the span between the smallest and the largest.
- Targets (230): a person made a target keeps what he was in g_wasRole; the mission's own become civilians when they are not drawn.
- Falling (237): CRagdoll2::Hit 0x570550; people fall only when their script gets its turn, never in the same call.
- Where a bullet lands: the place given to the sound (0x53F599) belongs to the room; the one in the world is at 0x53F4BC (edi +0x18).
- Rows of the upgrades page are cut at a fixed window while they slide (224), also with everything of ours off. Cause and cure (1 January 2027): `LoadoutHoles` in `src/brief.h`, one long opening for numbers and stages; `slidecut=1` the original's five. Runs us3 before, us4 after, M01, one player, 1280x720. With our pictures off the original's page still cuts.

### 197: a civilian becomes a guard (trial, 30 December)
- 0x54CCE0 (loading of ZScriptC) calls 0x548ED0 with the script the level names (SCRIPTCREATOR: name, size of the data, size of the state, state, parent). The scripts of a level are in Scriptcs/_gamerelease/Mxx.dll, exported table "Scripts" (from entry 1 on). Every level has Alllevels_Civilian (0x290 bytes) and Alllevels_Guard (0x2DC, the same beginning).
- kinds.h makes the guard there for a chosen person (kindtest=<part of the name>); the level's data for a civilian are read into it as before.
- kd2 (M01, HangarWorker_01, as he is): runs away from the drawn gun. kd3 (guard, only gun and aim given): stands still with empty hands, because a guard without quarters (+0x2B8) has nothing to do. kd4 (options, radio, quarters, gun, aim of one of the level's own guards): works as before, warns, draws the shotgun, raises the alarm, shoots.
- M01: 6 plain civilians, 21 plain guards; the others have a part of their own and stay as they are.

## 197: who people are (30 December, evening; `src/kinds.h`, option `randkinds`)

- Who takes part: people with the plain script of the game, and crowds that share one script of the mission (`CROWD`, `WATCH`; counted in runs of all missions). Whoever searches people, opens a gate or
  watches a detector stays (`KindStays`). Every fifth civilian, eight at most; every fourth guard. Run number and person decide, so a restart gives the same people.
- A new guard needs gun, radio, options and quarters of a real one before his first turn; in the first frame it is too late (kd5), without quarters he stands idle (kd3).
- **Observed.** M01: a worker warns, draws and shoots (kd6). M09, M06, M11, M04, M05 with the box on: 8, 8, 2, 2, 0 new guards, all armed; 3, 2, 2, 0, 3 guards became civilians; no fault (ki2 to ki6).
  After saving and loading the worker is still a guard and shoots (kl1): the save holds the script itself (guide: `ZScriptC::PostSave`), so `hScriptMake` is not asked again.
  A guard made a civilian has empty hands and lets a drawn gun beside him pass (kl4).
- M03, M08, M10, M12 with many more changed at once than the option does (`kindtest=_0`: 2, 28, 27, 29 people): no fault, every new guard armed (kqM03 to kqM12). M02 only counted.
- Tests: `kindtest=<part of a name>` changes exactly those, `kindlog=1` lists everybody's script.

## 228, 231, 235: every sound can be any other (30 December, night; `src/anysound.h`, option `randsounds`)

- **Where.** `ZDllSound::AddSound` (0x4C51C0), as for "Other sounds". Records: sound type 1 (wave record +0x14, endless +0x28 bit 0, loops +0x2A), wave type 4 (length in seconds +0x18), set type 2
  (list +0x14, number +0x18), sequence type 3 (keys of 12 bytes: kind, time in ms, sound; loops +0x1D).
- **What waits for a sound.** Conversations (`ZHM3DialogControl::Command`), scenes (`ZCutSequencePlayer`), doors and the radio of M06 only want to know that THIS OBJECT has ended, never which
  recording it was. It ends when its time is up: +0xD8 of the object (guide: `m_fTimeLeft`; set at 0x4C7929). So whatever stands in for a sound of 2 s and more gets the time of the right one.
- **Observed** (`anylog=1`): sounds of 4.6 s last 4.4 to 4.9 s although a click plays (as1). The gate of M00: conversation, scene, scene over, all four free. Shots become remarks, bullets flying past
  a door, a hit a syringe (as3). Doors, speech and the sounds of the pause page change in a run of M04 (as2).
- More than half of all recordings are the rustling of clothes, so the kind is drawn first (speech three times as likely), then the sound.
- **30 December, later (report 266).** At most 56 swapped ones at a time instead of 11 (the program holds 512 sources). Drawing one costs 0.03 ms; 60 pictures a second with and without (as6, as7, as8). A
  stand-in for 2 s and more lasts from half as long (8 s are always enough) to twice as long. Scenes: either one recording (`cutscenes/`, M00 M02 M03 M06 M09 M11 M13), swapped as a whole, or
  single lines (`dialog/mXX/startscene`); both are speech. Music only becomes music: all of `music/` plus `tv_music*`, `*_yard_music` and `*vip_club*` elsewhere (all missions looked through).
- Stays: the score (`music/m..`, box "Music"), unknown lengths (about 60 of 3500 in M04), the main menu and the briefing (no run is going on there yet).
- **Not heard by us:** the runs are silent.
- Tests: `anytest=1` in any mission without a run, `anylog=1` how long they last.
- `tools/key.sh` compiles the source for its first check: do not edit `src` in its first minute (it failed that way on 30 December, all checks in the game were right).

## 242, 261, 262, 263, 265: rounds, a message, objectives (30 December, late evening)

- **COLI again.** +0 the start, +0xC the direction, +0x18 the place of the hit. Explosive rounds had used +0xC (`BlastOnThing`, `src/ammo.h`). Counting explosions is no proof; their place has to be logged.
- **Whose bullet lands.** `ZProjectileBase::ShotImpact`: `hLands` (0x53F4BC) notes the owner of the bullet's gun (+0x38) in `g_landsBy`, `hImpact` (0x53F599) uses it. The time of the last shot (`g_loudAt`) is
  wrong here: at a short distance the impact comes first in the same picture.
- **Where people go.** `Alllevels_Civilian_InvestigateDistractionSound` walks to the place in the message, which is the sound's. Guards only do it on some levels of difficulty.
- **Drill rounds** go through (rv2): `CheckHit` leaves out what was hit last, up to 14 hits a bullet.
- Tests: `shotlog=1` every hit, what is heard and where those who heard a distraction walk; `unseen=1` nobody sees a player; `at !NAME`, `turn !NAME`: the person of that name, not a way point.

## 199: the menus are drawn alike (30 December, night)

Observed: width of the edges of letters in dots of the screen (step / steepest place, median; smaller is sharper), 1280x800, before and after:

| Page | Drawn by | Before | After |
|---|---|---|---|
| Options (pause) | game | 1.20 | 1.20 |
| Enhancements (pause) | mod | 1.56 | 1.23 |
| Enhancements, Picture (main menu) | mod | 1.47, 1.50 | 1.12, 1.18 |
| Music page, four rows | mod | 1.60 to 1.82 | 1.05 to 1.30 |
| Inventory, map list | mod | 1.54, 1.57 | 1.21, 1.36 |
| Briefing | game | 1.53 | 1.33 |

- **Cause 1:** `OvTex` mixed two sizes of our picture of letters (4 times and smaller copies). Now the one copy that is just larger than needed (point between the copies, bias -0.5), as the game's pages have it. `evenletters=0`: old.
- **Cause 2:** a word aligned to the right began between two dots, each row differently. Now every word begins on a whole dot (`OvLine`; the width stays). `wholewords=0`: old.
- **Cause 3:** the game's sheets were enlarged ceil(scale) times, and not at all at scale 1 (newspaper). Now floor(2 x scale), 2 to 6 (`SheetUp`), prepared ahead for the briefing too.
- **White:** the game's entries are 253, its headings 236 in a mission and 253 in the main menu; ours were 236 throughout (`C_ENTRY`).
- Overlay draws on a page only if `OvAsk` says so: the briefing's "Back" needed `BriefBackShown` there. Its page is called "MissionBriefing".
- The pointer in the corner of test pictures is not a fault: it rests for a controller, but not in tests. `mouserests=2` for pictures.
- Alone, "Mission failed" comes about 21 s after the death (slow motion), with four after 4 s.
- Tests start in the profile manager: `4DA1A3A2` leads to the main menu, other keys may end at "Delete".
- Runs: mi1 to mi7, mw1 to mw3, mr1, mr2, op1 to op5, om2 to om7, en1, en4, mj4, fd1.

## 255: the small map in line with the weapon box (30 December, night)

- Weapon box: 132 x 70 dots, 48 from the right, 30 from below. The map is 132 x 88 now, same right edge, 8 above the box, on its lower line with empty hands (`src/cornermap.h`; was 150 x 100, 20 from the edges).
- Text about upgrades (`KitText`, `GearText`) begins above the map, or to its left where the view is too low (`CornerClear` in `src/ammo.h`).
- Runs: mm2, mm4 (text, 2 and 4 players), mm5, mm6 (weapon, 1 and 4 players). Observed: in line; for a moment both lie on each other while the map moves up. Not seen in a run: the text about a weapon's upgrades together with the map.
- Published without the release check at the owner's request ("Just skip the checks and publish it").

## 216: one-handed grip (30 December, night)

- The original asks a weapon's pattern "how many hands" (guide `ZItemTemplate::GetItemHands`, slot 0x27C, PC 0x6D0900, number at +0x4C: 1 or 2) and "which kind" (`GetWeaponType`, slot 0x2B4, PC 0x50EA90, +0xA4). Both answered in the three tables 0x798F54, 0x79930C, 0x79993C (`src/ammo.h`: `OneHand`, `hHands`, `hGunType`). Observed: owner 1, a player beside him with the same rifle 2.
- "Pistol" is said only where the hold is chosen (`GetCurrentUBAnim`, 0x5FC91E) and where the reload with a full left hand is chosen (0x62EC43). 47's own submachine gun and rifle with a short barrel or pistol grip choose a hold of their own before that (0x5FC8AD).
- Stays "two": through a scope; in the left hand only; when it is put away (0x60540C, 0x605450: with "one" the rifle was dropped, run oh1); for how far off people see it (0x632050 to 0x6322D0 and `Armed` in `src/judge.h`: with "one" people noticed him later, runs oha and ohb).
- Runs: oh1 to oh9, oha to ohh, ohn (47's own four), ohv (fitted the real way), ohs/oht (page: the M4's part "PistolGrip" is shown). The same steps with and without the grip gave the same course for putting away, taking back and reloading (oh4/oh5, oh7/oh8, ohe/ohf).
- Real numbers of all guns found in six missions: every rifle, shotgun and sniper rifle 2; Custom_SubMachineGun, FAMAE and MP5 2; MP7, Ruger MP9, TMP and all pistols 1.
- **Not seen:** a case in the left hand beside the rifle (the briefcases of M10 go into the right hand; the sniper case could not be given), ladders, doors, dragging. Derived from the guide only.
- Test: `ammo1=1048576` gives it to player 1; bot steps `hands` and `guns` say the numbers.

## 217: armed people fight with their own script (31 December)

- Every person's script has the fighting states of `Alllevels_Human`. A civilian only lacks the "armed" mark (+0xEC bit 0x80) and runs away. The three functions needed stand in the table each script carries (`state->functions`): 110 `LoadWeaponSettings` (frame 0x20), 111 `HolsterWeapon` (0x18), 117 `MakeActorVisible` (0x1C: sets any person as target and goes over to attacking), 3 `EnterIdle`. Checked in all 14 dlls of the PC version: 385 kinds of people, all the same. States: 8 attack, 15 run away.
- Called the way a script calls them from a message: the state's table is swapped for one whose message function is ours, then the engine gets message 0x86C (nobody answers it), the frame is put on top and run until its function is 0 (`RageTell`, `RageOrder`, `ScriptCall` in `src/rampage.h`).
- **The value that decides:** the first one for `LoadWeaponSettings` sets flag 0x400. Without it `AttackTargetState` goes to `AimAndShootState`: stands still, one magazine, runs (run gf2). With it: cover, `EngageTarget`, `HuntTarget`, `SearchForTarget`, reloading (gf4: down the stairs from the balcony after player 2, magazine 0 to 25).
- A fright (each shot, a body) leads out of the fight through `objectInteraction` (+0x20) and `respondToThreat` (+0x34). Both point to the attack state while it lasts, as the original's armed people have states of the fight there; put back afterwards. The range (+0x19C) is divided by the weapon's value each time it is loaded, so it is put back too.
- A script that waits for a long movement has no turn for many seconds (gf6, the dancer): message 0x86C reaches it at once.
- **Against others than 47** they take cover and aim but never fire (gr3, 30 s): the shot comes from us, when he holds the gun, sees his man and faces him (`RageShot`; gr4, gr5).
- The trial gun of `give=1` in M06 is silenced: nobody beside a shot into the wall notices it (gfj). For the real trigger somebody has to be hit (gfl, gfm).
- Switches: `armedown` (1 everybody armed, 2 rampage, default 3; 0 as before), `armedruns=0`, `armedlooks` seconds. Tests: `armedtest`, `ragelog`, `rageafter`, `armedlog`, `ragequiet`.
- **Not seen:** saving and loading in the middle of such a fight; every mission (seen in M05, M06, M11).
- 218: `leftwait=0` as before; `lefttest=5000` recreates the late weapon.

### Bugs of 31 December (273, 257, 248)

- **Own inventory while somebody else reads the map (273, `inv.h`; `invmap=1`: old).** ZGui +0x50 is kept for each player (`UiSwap`). `InvFrame` runs in player 1's turn and saw his map (bit 8). Now only pause and briefing (0x24) count for all, the map only for its reader (`HasMap`).
- **Big heads (257, `wacky.h`).** Three ways a body is finished: a movement (0x475988), the physics (falls or lies: matrices copied at 0x475B1C, `hBodyFell` at 0x475B3B), a pose worked out before (`hBodyKept` at 0x475AED). Only the first was covered (`headfall=0`: old). 47's own head shrinks between 80 and 40 from the camera (`headnear=130`: old jump). Far bodies have 30 bones, head still number 6: it grows as well (seen, hd4). Tests: `headlog`, `headdump`.
- **What opened the pause menu (248):** line "pause or briefing opens" (Esc, buttons of each controller, whether the game is in front, seconds of the mission).

## 274, 276: exact colours by a map of the outfits, and other bodies (31 December, night)

**State: seen in the game.** Suits in M05 (cs1), disguises in M03, M04 and M12 (cwM03, cwM04, cwM12), the page (cs8, cs9), other bodies in M05 and M06 with 1 and 4 players (rq5 to rq10), saved and loaded in M03 (slb). The other missions: the map was only checked on pictures from the level files.

- **Outfits (`outfits.h`, generated).** 301 materials of all missions, 76 layouts. A layout is a list of boxes on the picture with a letter for the part (J jacket, L legs, S shirt, T tie, B belt, G gloves, F shoes, N skin, H hat, O glasses, M metal; small letter: a second cloth of the same part). `OutfitOf(name)` finds it by the name of the material. Not in the map: the main cloth is the most frequent tone (`WearMain`).
- **Dyeing (`ClothDye`, `suits.h`).** The middle tone of a cloth gets exactly the chosen colour; weave and seams are what differs from the smoothed picture. Switches: `suitcloth=0` old way, `suitdetail`, `suittones`, `suitvivid`, `suitplain` (takes the tint out of the lamps).
- **Shader numbers of the "all round" light:** c6 light around, c7 colour of the cloth. The artists colour grey cloth by c7, so for dyed cloth it becomes white with the same brightness.
- **The first picture of a part in stage 0 is that of the part before; the last one counts.**
- **Page (`suitpick.h`).** Mixed colours are kept as `LOOK_SET | rgb`; old lines with 8 numbers are still read. Own looks: `own1=` to `own8=` in options.ini. Test step `colours N` opens it.
- **Other bodies (`likeness.h`).** For all clothes that can be taken a mission has a ZHM3HmAs (+0x904 of the person) with a child "Ground": the finished 47 in them. His own tie is an object of its own in M01, M04, M05, M06 and M09, hidden through `HandleTieState` (0x5F3270) while he has another body.
- A figure is a file with many people in it, the variant (+0x4C) says which: odd numbers dressed, the next even one without clothes; 47 in the same clothes comes two after the wearer. So always compare both.
- **Bleached yellow in M04** is the picture filter of the mission (with `fxcolour=2` the colour is right, cs7). Disguises therefore get less extra light (`weargain` 110, suit `suitgain` 130). The white shine of the lamps is not the reason (`suitshine`, cs5).
- Two materials with the same picture (OperaWorker_01_TORSO and _TORSO_color): the game sets it only once, so `WearLearn` must also believe a single one (cs10).
- Undressed people in M06 with "Looks of everybody": the mission has some, and their look is dealt out as well.

## Crash after loading in M02: old numbers of players 2 to 4 (31 December, found by the release check)

- Players 2 to 4 are made anew after loading and get a new number (ref). Scripts come back out of the save and still know the old one. The guard at the helicopter in M02 asked "do I see 26cc?" (0x6A62E0); the original does not check for nothing: engine check 0x52CE39, then a crash at 0x4E5DDE. Run lote: 26cc was player 2 before the load.
- Repaired (`saves.h`, `hByRef`): the function that turns numbers into things (0x4E5110) leads an old number to the same player. Off: `oldrefs=0`. Older numbers of several loads are kept too (6). Seen in run lotf.
- Second guard (`any47.h`, `Gone`): both questions of the scripts about something that is gone are answered with no. Off: `seesgone=0`.
- Repeat a certain run through the menus: `randnumber=51720` in splitscreen.ini.

## 283, 285: the real 47 on the page with the colours, and the white suit (31 December)

**State: seen in the game.** Page with 1, 2 and 4 players, 1280x720, 1280x800, 1280x960, 1920x1080, in a disguise (cq1 to cq4), main menu (mp9), Requiem with 2 players (rw2), typed codes, own looks and copying by mouse (cp5), controller (cp1), slider and 47 dragged by mouse (cq4, po11). **Not seen:** Ctrl+V, the right stick turning him, the page opened from first person.

- **Portrait (`portrait.h`, `portrait=0`: the drawn figure).** The frame is drawn once more with the camera going round him and copied into a texture. Only while the page is open and there is one full view (paused, or a menu). During it: only his body and tie are drawn, the picture is emptied to one colour (`hClear`), no filters (`hFlush`), no display (`hSprites`), even light (`portlight`), lamps a fifth.
- **Camera record:** +0x48 forward, up, up x forward, then the place; world y is up. The drawing takes the place from 0x4E5E70, not from the record. ZCAMERA +0x2C bit 0x10000 off **crashes** (47c2d0). Nearest and farthest (+0x4C, +0x50) also move the fog, so they stay. If a wall hides him from the drawing (`g_portDrew` 0) the camera comes nearer.
- **Main menu:** the 47 lying in the church is found by his part names (`Menu47`); his long side is the world's z, so the camera's up is turned with him. The menu draws only the middle 75 % of the height (`PortHigh`).
- **White suit (`WHITES`, `suits.h`):** materials TORSO_white and LEGS_white (main menu), TORSO_M13 and LEGS_M13 (Requiem), HEAD_dead. Boxes as in `outfits.h`.
- **The colours are made ahead while a level loads, before any part has a name** (`SuitSoon`): the white suit is known by its name, so this crashed at the start of Requiem (rw1). The name is now set there too.
- Eyes, brows or lips with a colour but no skin colour made the whole head black, in the published version as well. Repaired.

## 251: signs missing on the map (31 December)

- **Not our map: the original's difficulty.** Table at 0x79F3A0, 20 bytes a kind, byte +9 = the difficulty from which on the sign is left out when a mission begins (`CIngameMap::AddIcon`, PC 0x663390; guide: `s_aIconDefs`). Expert: points of interest, power switches, guards, police. Professional: also guard quarters, lifts, stairs, ladders, sewers, vehicles, helicopters, civilians. Only exit, equipment, 47, targets and VIPs always stay.
- Seen in A House of Cards: Rookie shows guard quarters on all four floors inside, also on our map (sg0). With the limits lowered as if it were Professional only exit and ICA are left (sgh_M10); with the limits lifted for places all four are there (sgk_M10). So nothing gets lost in our map. The option for it was taken out again (the owner: fine as the original has it).
- For a next time: the table has to be changed before the mission's signs are handed out (in `PutIcon`, `src/targets.h`); at the first picture it is too late.
- Test: `mapcount` lists every place in the game's own list and on how many floors it is to be seen. Names beginning with `Icon_` are the samples of the legend.

## 253, 277 to 281, 284: bug fixes (31 December)

| Report | Cause | Now | Old way |
|---|---|---|---|
| 281, 253 map sounds | 0x664C40 plays sound 6 at every step of the size; 0x6673E0 at every change of floor, also for the unseen window of the minimap | `hMapZoomSound` (`livemap.h`): only if nothing was zoomed for 250 ms, never for the unseen window | `mapsound=0` |
| 277 darts | message 0x921 runs the script for a wound first: pain, alarm, two seconds | `DartHit` (`ammo.h`) sends 0x92D at once and keeps 0x921 back | `dartquiet=0` |
| 278 scope after loading | the shapes are searched only while somebody looks through a scope, 1 ms a picture, from the front; the scope is drawn last (unknown drawing 910 of 924): 169 pictures for the elephant rifle | the last 16 unknown drawings of each view first, four times the time in the first ten pictures (`ShapeMerged`, `scopes.h`): the first picture | `scopelast=0` |
| 278 lines before the scope | the game asks for its lines one picture before it draws the scope | ours one picture later (`first`, `reticle.h`) | |
| 278 original scope after zooming in and out | the game makes the scope anew each time, six shapes at new places (y2); the list of known shapes held 512 and was then full for the rest of the level | the one not drawn for the longest time makes room (`ShapeKnown`, `scopes.h`); seen with a list of 24: y3 without, y4 with, y7 two players | `scoperoom=0` (`scopeslots=24` to bring it about) |
| 278 marks alone in the blur while the scope is put away | the game asks for its lines one picture longer than for the scope | ours only in a picture with something of the scope in it (`tube`, `reticle.h`) | |
| 278 the original's marks in the first picture (sniper rifle, Browning) | how many drawings to skip is taken from the picture before, which says nothing when the view jumps into a scope | drawings of the sizes that hold scope parts (eleven, the same in every run) are looked through at once, and so are up to 40 behind the first part found; all nine scopes seen from the first picture on (z2, every picture kept) | `scopenext=0` |
| 278 left | the first scope raised in a level: one picture with the enlarged square and no tube. The original does the same (y9, `scopes=0 reticle=0`) | | |
| 278 over the menu | `Paused()` is only true with several players | `Covered()` (`input.h`) | |
| 279 upgrade text | only drawn for a run of the Randomiser; the equipment's names were the game's inner ones | `GearText`, `GearName` (`ammo.h`) | |
| 280 newspaper | right stick moved, left zoomed at full speed; size changes by (1 + v)^8 a second, back by (1 + v / 2)^8 | `NewsStep` (`news.h`); test `newspad=1` | |
| 284 pause menu | `AnyPad` asked every controller | `PadMay` (`input.h`) | `pauselead=0` |

## 287, 288: silent darts, range and precision (31 December)

- **Darts:** `DartGun` (`ammo.h`) is asked in `hDecoyShot` (the shot), `hImpact` (where it lands, `wackyhits.h`) and `hSend` (`guards.h`: message 0x923, "under fire", to everybody a bullet flies past; data[1] is who fired).
- **Range:** near range +0xCC, far range +0xD0 of the weapon's record. Full damage up to the near one, then evenly less down to the least at the far one (guide: `ZItemTemplateWeapon::CalcDamage`). At the far one the bullet is taken away (`ZProjectile`, `m_fMaxTravelDistance`); nothing else limits it.
- Values in the game (test step `guns`): Silverballer 5 to 30 m, shotgun 5 to 25, submachine guns 5 to 50 or 75, assault rifles 5 to 100, sniper rifles 10 to 500. Precision is an angle in degrees: Silverballer 1.75, shotgun 5, sniper rifles 0 to 0.75.
- Test: `landlog=1` says how far away each bullet of a player lands.

### 31 December: music without the original in front of it, hiss, Ave Maria (reports 269, 271, 286)

- **The original in front of ours.** `heardlog=1` counts how long a piece of the game's is heard in its first six seconds, in 0x4C7160, the one
  function every loudness goes through (hook `hLoudness`, `src/mine.h`). Before (`minesource=0`): main menu 406 ms, results 1031 ms. Causes in the results:
  a wait of one second after the mission's last music, a search for the theme every half second, a fade of half a second.
- Now a long piece that has just begun in a menu stays silent in that function until it is decided whose turn it is, at most 0.4 s (4 s
  while the folders are still being read). hm1, re1: 0 ms in the main menu, briefing, results and the main menu again; held back 78 ms at most.
- Missions: the piece has the factor 0 when its loudness is asked for the first time (mm_a, alarm in M04). What the Randomiser and "Unused music" swap is
  changed before the piece begins, so there is no original to be heard (read, not measured).
- A test with `mute=2` never asks for the loudness. `mute=3`: 70 dB down instead of silent. `AUDIO=1` for `tools/ends.sh`.
- **Hiss.** Our player rounded to 16 bits after the change of rate and again after the volume, and the volume of a calm piece is about a tenth.
  Reckoned with twelve of the owner's files: noise 52 to 64 dB under the music, 44 to 50 dB in its quiet parts. Now floats from the file to Windows (dry.sh "noise":
  149 dB); a device that only takes 16 bits gets dither. The owner's files are flac, 44.1 kHz, 16 bits, and on the Deck our own decoder opens them.
  Five of the 53 have as much high sound in their quietest parts themselves. **Not heard on a Deck.** The log now says when the sound had a gap ("own music: a gap").
- **Ave Maria.** 245 s, its sound has no mark for "again from the beginning" (SOUNDCON_Looping, +0x84 bit 8). Without it the sound is gone at its end (avl0).
  Set once at the start it is of no use: the game clears it when the sound starts and looks at it when the stream is opened (avl1: the sound stays, nothing is
  read any more). So `TitleLoop` sets it in every frame (`titleloop=0`: as before), also with "Game only". avq (`titlefrom=225`): the stream begins again at the
  first part of the piece.

### 31 December: rag dolls in the moment of the hit (reports 237, 232, 275)

- `src/limp.h`. ZHM3Actor::ActivateRagdoll 0x6372E0(actor, on, times out, dragged) works on the living, in the same frame as the shot. Body: actor +0x84 (bones),
  +0x308; active +0x21B; points +0x148 (list +4, count +0x10, each 0x34: place +0xC, way per 0.02 s +0x24). The mod sets the way of every point, 30 % of it by
  chance, or he flies as stiff as he stood.
- Getting up (issue 113). Every mission has "/Crouch_Rise/From_Back" and "From_Stomach", each with "_Fast" (81 and 74 frames at 25 a second); the original never plays them. `LimpTurn` ends the rag doll, turns him so that he lies as the movement begins, and calls OnPushed (0x634460); while `g_rising` is set the four questions in ZHM3ActorActionPushed::Execute (0x642CA0: from where, how deep, what is behind him, which movement) get our answers. Seen in runs: from the back (ri10, rk1), from the stomach after a party round, going on with his gun (rj2), women and 16 at once (rm5), hit again and killed while rising (rn1).
  - "/Push/Trip_Back" is only a stumble of 26 frames, no fall.
  - The game blends from movement to movement only, so he would jump out of the rag doll. `LimpPose` keeps the bones as he lay and glides for half a second. They are counted from his place, 100 of them, so they are moved when he is turned.
  - What GetActorRootTM (+0x550) gives has left and right swapped: the first column is negative. Measured against the points of the rag doll, which are places in the level.
  - Room for ten shoves at once, the eleventh stops the game at 0x6344F7. They are counted (Execute and destructor, table 0x796374), nobody gets up while there are eight. The game ends a rag doll by itself after 7.5 s.
  - `limprise=0` upright at once, `limpfast=0` the slow movements, `limplog=1`; test command `limp near X Z N`.
- When he dies the game pushes him once more, away from the shooter (CRagdoll2::Hit). Left out for 1.5 s after a throw: it stopped the magnet (ltm: 0.4 m, then 4.2 of 4.6 m).
- Whoever lives after 2.5 s gets up where he lies (ltm). People the mission protects too.
- lcf: cannon 6.5 m in the first 0.2 s, stopped by something at 7 m. lcw: with a wall 0.5 m behind him he stays in front of it. ltp: party 1.5 m up. lts: both change places
  after the shot has counted. Not run: several players, a target the mission protects.

### 31 December: knockback rounds, throwing arm, other bodies in disguises (reports 289 to 291)

- **Knockback rounds** (`KnockBack`, wackyhits.h; PLUS_KNOCK, bits 42 and 43 of the steps; pistol, sniper rifle, assault rifle, shotgun). LimpThrow away from the shooter, 330, 740 and 1190 cm a second; measured in M04 (ko1 to ko3): 1.9, 3.9 and 5.9 m, he lives and gets up. The shot hurts as ever. Left out for darts, and when a free wacky round does something of its own. A shotgun hits several times, only the first counts for 0.3 s.
- **Throwing arm** (`hThrow`, gear.h; OG_ARM). ZHitmanActionThrowItem::ReleaseItem 0x60E630, slot 0x7907F4, force times 1.45. A small thing flies exactly along the view, so looking down it lands where it did (3 m, th0, th1). Looking up: coin 15.5 m, with it 26 to 35 m (tja, tjb). Knife 12.1 and 17.6 m (tl0, tl1); it flies straight for 7 m, now 14 (490000 at 0x79251C, 700 at 0x60E939, both only during the call). `throwlog=1`.
- **47's body in disguises** (`randworn`, `RaMine`). Only the figure changes, +0xFD0 (what he wears) stays. Random starting places put everybody in a disguise, so "47's body" alone shows nothing there until he is in his suit (rw3 to rw9).

### 31 December: beeps in some songs (report 293)

- `Resample::Run`: the place between two frames, a float times STEPS, can be rounded up to STEPS itself. Then it read the row behind the last one of the table: whatever lies
  there in memory, for "2-05. The Penthouse" no numbers at all, 300 times a second. The old 16 bits hid it, the float output of 12:09 did not. Now the last row is the last.
  `MixBlock` also turns anything that is not a number into silence.
- `dry.exe` checks the row behind the table (Resample with broken numbers put there). **After any change of the music: all songs of the owner through the whole player** with
  `DRYSONGS=<list, one path per line> dry.exe x <folder>` (built with optimising, four at once: about a minute). 53 songs: 0 broken, 149 dB.
- Cannon 5000 / 1200 (f4: 6.6 m in 0.2 s, then a wall), magnet to 0.6 m (f2: 3.7 m in 0.4 s), party 1250 up (f3: 2.1 m in 0.2 s). All rounds are on the page of the rounds.

### 31 December: Requiem alone with a controller (report 296), songs to their end (report 294)

- While 47 lies on the table no player had been set up (frame.h waited until he is up), so with one player the mod's own reading of the controller and the colours of the suit
  were not used (rqo: white and stuck). `LayAlone`: alone he is set up at once (`layalone=0`: as before). With several the others still wait (rq5: two get up together).
- The bar: +5 life whenever the movement changes by more than 0.5 from one frame to the next, and x 0.995 in every frame (PC 0x6C960F). A stick never jumps that far at 60 frames,
  so `Shaken` makes it still or full while he lies (`tablestick=0`); and the drain now goes by time, as at 30 frames (`TableDrain`, `tabledrain=0`). Four shakes a second:
  130 of 190 before (rq2), up after about 9 s now (rq3). The test's stick used to jump from side to side in one frame, which is why this was not seen before.
- "Play songs to the end" (`mymusicend`, mine.h): `g.tail` = the alarm is over, its song goes on; a new alarm keeps it, music of a place ends it. Next part of the same file
  and mood: `MineFollows`. me1: 12 s of 12 played, then calm; me0: faded after the alarm. Tests `alarmfrom=6 alarmto=10`. Not run: bar or opera during the rest of a song, parts
  that follow each other.

### 31 December: colours, second round (reports 292, 297)

- **Face** (`HeadDye`, `headnew=0`: as before): the picture's base colour out, the chosen one in, the shades laid over it; lips, brows and barcode at their real places. Before: a ring
  of undyed skin round an oval, green eyelids, white skin without shades (h0, h2, h3).
- **Tie and shoes** of his own suit (`TieDye`, `ShoeDye`, `suitnew=0`). s4: tie seen from the front. On the page with the colours the hanging tie stays darker: its numbers
  come one by one there (s6), `hSetPC` only knows whole sets.
- **Disguises**: light as for the suit (`weargain` 130, was 110: the FBI's blue was 84 of 118, now 113, fb1/fb2). Nearly black pictures have three or four shades: made soft first
  (`suitsoft`). Folds at 4 of 255 were taken for empty background. `g_wear` keeps three pictures for each part, so one odd drawing no longer takes the colour away.
  Skin in bare arms: what has skin round it is skin (veins). How 'm' in outfits.h: all but what is light.
- Curtains Down, worker: the shirt is the dark triangle in the collar, not the light box round it; the orange slits at the shoulders were the sleeve's edge lying in the box of the shoes (v4).
- The number behind each entry in outfits.h is the number of its boxes: too small, and the last box is silently left out.
- Requiem's drain belongs to "Game timing" now (`GameRate()`): "Original" by frames, else as at 30.

### 31 December: colours, Death of a Showman (report 292)

- Only one disguise can be taken there (`HMAS_Chemist_01`, m0c). The other clothes are seen on 47 with the Randomiser's "47's body"; test step `bodyno N` = the N-th different body of the people here
  (m0e, m0f). The level's training box stops scripts: `early=1`.
- Prints stay as they are (numbers, crown, Eagles, skull on the cap), blood on the lawyer's shirt too (how 'b'), buckles of the trousers `OUT_LEGS` get the metal's colour.
- `ClothDye`: whether cloth is nearly black is told by its middle value, not by the average: white letters lifted that, and the Eagles jacket was blotched.
- Other people's heads (`FaceDye`, `facenew=0`, report 298): all 110 have one of two layouts; the middle of the face tells what skin is in this picture, what is like it is dyed, and painted hair,
  beards, paint and blood stay. Before: spot by spot by a fixed tone, so dark skin was not found at all and light skin had holes. Tried on 27 saved pictures, seen in s8 and s9 (8 people of M00).
- Arms and hands of dark skin are measured by their own light (`usual` in `OutfitDye`), or the colour came out nearly black. The secretary has maps of her own (`OUT_SECBODY`, `OUT_SECDRESS`).
- Head and body differed (owner, Joker's white): heads of other people did not get the brighter, untinted light (`WearBare` kept them out of `BrightPart`), and skin of the body was dyed by a fixed lightness.
  Now both by the skin of their own picture (`SkinDye`, `FaceDye`, sa). "Make sure everything uses the new method when coloured": also his own shirt, gloves, belt and buckle (`OwnDye`) and
  the bare skin in pictures without a map (212, most of them hair, women and animals; not seen yet). Where skin meets cloth the painted dark outline is softened (sd).
- Dark skin in a picture without a map was taken for cloth, in patches (se): a picture with much of the tone of skin and hardly any of it light is judged by the tone alone now; seen only with a map
  so far (`OUT_BIKINI`, sf). Blood on the lawyer's shirt: its pink edges no longer get the colour of skin. Death of a Showman is complete: 14 bodies and the chemist's disguise.

### 31 December: colours, A Vintage Year (report 292)
- The owner is happy with this level (31 December); next is Curtains Down.

- 24 bodies there (v1a, after the repairs 14 of them in v1b). Tourist women: whole body in one picture, map `OUT_TOURISTF`.
- Clothes that the game darkens by a number (c7: the movie star's black suit, trousers, soldiers) stayed dark whenever c7 was sent on its own: now taken out in both cases, in all levels (`BrightPart`).
- Hair is left out of the search for skin in pictures without a map. `bodyno` takes 47's own tie away as the Randomiser does.
- The colour that the game lays over a part comes in three ways: c7 with the others, c7 alone afterwards, and v94 (vertex shader) for each lamp (v1c, `TORSO_pink`). All three are taken out
  (`Untinted`), or shirts stayed pink and lit cloth darker. For faces and bare arms only if a colour for skin is chosen: the tan of the TV crew is such a number (v1g, v1h).
- The TV crew's logo keeps its green 8 (how 'p': print on dark blue).
- 47 himself: his suit has no tint (c7 and v94 are white). In half of the pictures the colour of somebody else's clothes still stands in c7 when his jacket is drawn (ts0, ts1), but it is set to white
  before it is used: on and off every 2 s showed no difference at all (ts2), so it is not why colours come and go (report 297). His tie was left out of the brighter light and nearly navy: in now
  (`CUT_TIE` in `BrightPart`, not on the page with the colours; tie_M00, tie_M01). It is an object of its own and gets its own light, so in deep shade it can still be darker than the jacket.

### 31 December: colours in the sun and in the shade (report 297)
- Brought about in A New Life (FBI, "Full"): right blue in the shade, light cyan in full sun; Joker's purple became pink. The sun is orange and far stronger than the dark cloth of the game
  needs: the blue was at its end while green went on.
- The sun's colour is vertex constant v99 (1 .757 .541). The game sends it again after the pixel constants of a part, so a change made in `BrightPart` was overwritten; it is now changed when it
  is sent (`hSetVC`, `SunOn`, `BrightEnd` puts it back).
- `SunCap`: a strong colour gets only as much sun as it can bear (`suncap` 28, chosen by eye: 55 was still cyan, 20 a little flat), without the orange; grey and white lose nothing.
- Seen: Sonic and Joker in A New Life, sun and shade (sx1, sx2; without it sx0), own suit there (sy1), four bodies and 47 in A Vintage Year (sy2).
- Heads are left out: they use v99 in another way and became white (sw20). In full sun a coloured head therefore still has lighter, whiter edges than the jacket (sy1).

### 31 December: colours, Curtains Down (report 292)
- The owner is happy with this level (31 December); next is Flatline.
- All 27 bodies of the level (`bodyno` 0-26) in Joker or Sonic, runs c3a-c3d; 11, 12 and 25 are rats (the rat club): nothing to be seen in the pictures, too small or not drawn, not looked into (report 299).
- New maps: the singer's uniform and trousers, the tourist woman and what she carries (the same picture in Death on the Mississippi and A House of Cards, not looked at there yet), the bare women
  in the changing room. The small letter 'l' (second cloth of the trousers) was never dyed: it was missing in the list in `OutfitDye`.
- Undershirt under a uniform or overall: its exact triangle instead of "what is light". The same cut in seven missions (`OUT_UNIFORM`, `OUT_UNIFORMID`, `OUT_OVERALL`); how 'g' = all but very light.
- Underwear (`_Nude/..._LEGS`, all missions) was dyed by the map of trousers: half white, half coloured. It is the upper right of that picture (`OUT_SHORTS`).
- Left: a faint speck on the chest of the singer's uniform (noise in the game's own dark picture that the colour brings out).

### 31 December: colours, Flatline (report 292)
- All 20 bodies (`bodyno` 0-19; 0 is a rat) in Joker, runs d4a-d4d. Right from the start except two: the therapist's striped pullover was left brown (now jacket's colour, stripes kept), and
  the edge of Agent Smith's vest was ragged (how 'w' instead of 'l': softer; what is left is his small picture, 256x256).

### 31 December: colours, arms in first person and the inside of the legs (reports 300 and 302)
- The arms in first person are two parts with one light grey picture, coloured by numbers: c7 all round, v94 for each lamp. Before, only c7 was changed, to 88 %, so lamps kept the old colour. Now
  both (`ArmColour`, `BrightArm`, `hSetVC`), for the own suit and for disguises with "Full"; "Tinted" still uses the old way. `armsnew=0`: as before.
- **Sleeve or cuff is told by the shape, not by the name:** sleeve 126 faces, cuff 56 (h0, h5). Mostly the coloured part is the sleeve and `_1st` the cuff; with the chemist's white coat it is the
  other way round (`_1st` the sleeve, `_1st_yellow` the cuff): the sleeve stayed white. The cuff takes the shirt's colour. `ArmLearn` in `hShape`.
- The game lights the arms more strongly through his own eyes, so there the light is not raised (`OwnEyes`): white hands had lost their fingers (fe1, fh2).
- Seen: chemist M00 with pistol and shotgun (h1), FBI and own suit M05 (h6), guard and patient M04 (h7), soldiers M01 (fh2). Not seen: Requiem's white suit, the other missions.
- Inside of the trouser legs: painted pitch black in the pictures of jeans and of the singer, and black was left alone. It is half as bright as most of the cloth now (`legsin`; l1 against l2, jeans l3).
- Soldier (M01): flaps of the back pockets and the holster took the colour of the shoes; flaps belong to the trousers now, the holster stays black.
- For tests: `press rs 0.1` changes the camera (held longer it marks people); `give 12; hold 12` a pistol, 26 the shotgun in M00.

### 31 December: invisible outfit, missing tie (reports 304 and 305)
- A Vintage Year has an outfit nobody wears, `HMAS_SoldierChileanMilitia_04`: its body (figure ddd, variant 15) is not in the file, so 47 was invisible (fc1). `ClothesFor` handed out any outfit of the
  mission to players who start in disguise. Now only those a person has (+0x904) or that lie as a bundle (`ClothesUsed`); M01: 12 of 13 left (t1). Test step `wear list` shows who has what.
  The other missions have not been listed; the rule is the same there.
- The tie: `hTieState` hid it as long as `g_like` was filled in, and that was never emptied when the Randomiser was left. Now the body itself is asked (`RaOther`; `tieasks=0` only the knot is
  left, t30; with it the tie is there, t31).

### 31 December: hair, eyebrows, eyes and lips of other bodies (report 303)
- New part "Hair" (`LK_HAIR`, last in the list, so saved looks stay valid). A theme without a hair colour takes that of its eyebrows. 47 has none; the page says so.
- Heads (`FaceMore`): two layouts, told apart by where the white of the eye is. Painted hair is there if the top of the head has another colour or is darker than the forehead. Tried out on the
  saved pictures of 104 heads: hair found in 54. The final version with a third place on the head was not run over all of them again (Afrikaner M10, wheelchair man M13 to look at).
- Hair as a part (`HairDye`): grey picture and a number; `Untinted` takes the number away. "Wheelchair" contains "hair": `HairPart`.
- Women with the face in the picture of the clothes (`FACEPLACES`): tourists M01, M03 = M08 = M10, M05 = M12, First Lady. Seen: M03, M05, M12, nurse M04 (w4 to w7). Not seen: M01, M08, M10.
- Still open: hair bun of the office worker in M12 stays black; clothes of M05 and M12 come with their levels.

### 31 December: Death of a Showman gone through again (issue 130, remarks of the owner while it was tested)
- "their lips aren't fully coloured either": only the painted upper lip of the men was covered; the lower one hangs from .8 to .83 of the picture. "The ladies lips look a bit like smudged lipstick":
  women's lips follow the edge drawn in the picture, no oval. "Joseph's beard it looks patchy", "Same with some of the hair": holes between the strokes are closed, less light and dark.
- Women's eyebrows lie at .612 to .645, the colour was on the eyelid. Dark brown beards and strokes were taken for blood.
- Braids are strips in the picture of the face: women's beside the eye, the gangster boss's at the lower right. Headbands of the guards: a black patch in the picture of the shirt
  (`Gangster_01_Torso01`, 19 to 37, 75 to 100), now part "hat". Found by leaving parts out (`huntout=1..6`); `hunt=1..5` paints a part with its own places.
- "Same with glasses lenses": the frame has the colour, glass stays as it is ('e' in outfits.h), in the tables of all missions. Seen in M00 only (s8a).
- All 14 bodies seen (s7a, s7b, s6a, s8a).
- A Vintage Year gone through again, all 16 bodies (v1a to v1c, v3a): pure black strokes in painted hair were left out, grey temples (the Don), thin moustache of his son (a beard is counted now:
  faces without one have 0 or 1 spot, the son 24, limit 10 at 256x256), corner of the hairline at the temples. Clothes, skin and lenses were right. The soldiers' and guards' clothes were not worn again.
- Curtains Down gone through again, 20 bodies (x3a, x3b, x4a; the undressed ones left out): black hair (the assistant) had bright rags where skin is mixed in at its edge, its contrast is less now;
  his red scarf takes the tie's colour. Bodies 11 and 12 (`RatClub!Poker4`, `Waitress1`) seemed invisible: they are rats of the hidden rat club, so "random model" can already make a player a rat there (issue 137).
- Flatline gone through again, 19 bodies (y4a, y4b, y5a, y5b, y6a; the rat left out): the nurses' eyes lie in the picture of their uniform (the head has eyes too, unused), so the white took the jacket's colour:
  `FacePlace::eye` keeps it. Grey hair is looked for at the temples only: it had made green specks on necks. Player 2's camera at this start is too close for pictures: judge with player 1.
- A New Life gone through for the first time with all bodies (z5a to z7a, q5a, q5c): maps for the housewife, the neighbours' tracksuits, visor, headband, wrap, bow tie; shaved hair of two shades (`two` in FaceMore);
- Requiem gone through with all 6 people and 47's white suit (w1a, w1b before; w2a the white suit; w3a to w4b after): shirt and tie of the man in the wheelchair, the gloves of "Scar" (they were dyed like the jacket), strands of hair beside the eyes and over
  the forehead. The empty wheelchair is a person for the game (type 0, 'WheelChair_for_game'); putting its figure on 47 made an engine check fail (46FD66, w1a): the Randomiser leaves it out. Left: a thin dark line near the tip of Scar's tie.
- Amendment XXV gone through with all 24 bodies (v1a, v1b before; v3a to v4c after): the First Lady's and the office lady's suit (one picture, 1stLady_01_Body), the tourists' jackets, the Albino's hair (in one picture with his glasses, he was dyed like the
  jacket). The museum guides' red jacket has so few shades that its folds became blotches: a quarter as strong, like the engine crew (v7a, v7b). Left: the office lady's hair bun has the colour of the jacket. The original draws it with the material of the skirt (its place on the picture is that of the head's, .015 to .138 by .167 to .291, read from its points, v5b), which is not
  seen there because that suit is all but black; dyeing that place would leave a spot on the skirt.
- A Dance with the Devil gone through with all 31 bodies (u1a to u1c before; u2a, u2b front, u2c back after): women's bodies and dresses, corsets, the organiser's red braids on a bald head, the angels' buns and hair without stripes. Masks are left out
  altogether ("/Mask_plain", "/Devil_mask"): the white ones were dyed, the others not. Left: hair painted on a head that the game tints by a number (dark-skinned guards, angels) is that much darker when the player has no colour for skin; faint lines
  on the angels' shoulders, seen from close up.
- A House of Cards gone through with all 21 bodies (t1a, t1b before; t2a, t3a, t4a front, t2b, t4b back after): the dancers' costume (cloth like the jacket, trim and bangles metal, "how" 'y' = grey or blue), the Afrikaner's blond hair (it covers the
  place where the forehead is measured: `fringe`, the cheek stands for it), the Sheik's coat and the Afrikaner's jacket calmer (`g_dirty`), ties without anything of their old colour (`g_oneHue`: red bow ties came out redder).
- Till Death Do Us Part gone through with all 19 bodies (r1a, r1b before; r2a front, r2b back after): bride, women's dresses, the groom's pink shirt (counted as skin), loose bow ties, cap visors in one piece (they were cut in two at brightness 95 to 135),
  and dogs are left out altogether ("/Animals/": the belly turned purple).
- Dark cloth packed into four shades or less (the wedding's guards: 48 and 56) had hard streaks instead of folds. It is made smooth first (`packed` in ClothDye, `suitpacked=100`, log line "cloth: ... few shades"); looked at again: M05 0 to 4 and 6, M08 1, 2, 13, 18, 23, 28 (r3a to r3d), 47's own suit (r4_0, r4_100).
- Death on the Mississippi gone through with all 32 bodies (o1a to o1c before; o2a, o2b front, o2c back, o3a, o3b after): maps for the evening dresses and the women's bodies (issue 136: skin clean), black bow tie as a cloth of its own ('t', else it was
  measured against the white tie beside it), the captain's shirt over his trousers, undershirts without brown edges, black arm holes of the vests as deep shade, hair behind the ear of the tourist women (box up to u .968). The cummerbund has the belt's colour.
  Engine crew (owner: "looks patchy"): oil and soot of the original's picture, made stronger by `suitdetail`, and the darkest stains counted as braces (belt colour). Braces only in their strips now, and stains a quarter as strong
  (`g_dirty`, `suitcalm=25`, only M08/CrewEngine; o6a before, o7a, o7b after).
- You Better Watch Out gone through with 29 bodies (n2a to n2e before; n3a, n3b front, n3c back after; body 29 is the dog, not seen in its picture): swimsuits by "how" 'r' (strongly red: green and blue under a quarter of the red, so dark skin
  is no cloth), Santa's belt and armpits, the flashing heart of the VIP guests keeps its red. "M02/fur" is the hair of some women AND the trim of their costume, one material: both take the hair colour, as both have one colour in the original.
- Murder of Crows gone through with all 29 bodies (m6a, m6b before; m7a, m7b, m8a front, m8b back after): maps for the bird costumes (beak and eyes stay), their legs and feet, the feathers (same picture as the sunglasses, right half),
  tops and skirts of the party guests. Their bead necklaces stay as they are. Left: a few brown specks at the hairline of the Albino. Flatline looked at again after the changes for A New Life (m8c): twelve bodies, unchanged.
  hair as bright as the forehead needs a clear difference (the bald agent got spots); cloth of nearly one dark shade is smoothed (`few` in ClothDye), which also took the hard folds off the FBI's back.
  The dyed copy is kept per picture and colours, NOT per map: two materials with one picture need the same map. Left: `M02/Nude_01_Legs_*` against `_Nude/Nude_01_LEGS`. Spot check of M00, M01, M03 after it (q0a, q1a, q3a): fine.

### 31 December: crash in Murder of Crows (report 306)
- `WhoseScript` +0x6c in e519f18 (kept map in out/released): reading 0x43160000, which is 150.0f. A box at +0x24 of a message is no person, its number at +0x60 is only guessed to be one. `Readable` keeps a yes for 16 ms;
  another thread gave the page back. `WordAt` (engine.h) reads the first word under `__try`; used wherever `Readable(x) && *(u32*)x == table` stood (44 places). Dry test "memory given back" (crashes with the old line).
- Death on the Mississippi, 0x549EE4 (report 308): the script's message function 0x549E50 queues a message while flag 0x20 (st[8], upper half) is set and first looks for the same one, comparing as many bytes as 0x43C2C0 says
  (0x86C: 4). We sent 0x86C without data in `RageWatch` and `RageTell`: `g_rageData` now. Rule: a message of 0x800 and above needs its bytes. Shown by setting the flag and sending twice (rj1 crash with the same numbers, rj2 none). Flag 0x100 drops messages.

## 199 (issue 37): one shadow, one beat, one box on every page (31 December)

- **The original's rule** (guide: `ZResourceManager::AddLineObj`, `m_bShadow` is true unless a page says otherwise): every line of text has a black copy one dot right and down. It does not go out with the chosen row. No shadow: its sliders.
- **Ours**: `OvLine` (`src/overlay.h`) draws it for all light letters (`OvShade`, whole dots; `oneshadow=0` off), `OvLetters` is the bare line. Same distance for signs (`ButtonAt`, `KeyAt`), sliders, arrows. Do not draw a shadow by hand any more. Exceptions with a shadow of their own kind: the display (`OvWord`, `OvMessage`, as measured in the original), the marks of the scopes.
- **The original's sliders** (`SliderShades`, `src/windows.h`): a strip under and beside them; places from the text of the menus. Rows are 29 dots apart, on the pause menu's "Render options" 26 and 3 dots higher (`WinRow`).
- **The original's boxes** (`WindowsBoxes`, `WinBoxes`; `ownboxes=0` off): a picture 17 x 17 half a dot beside the pixels, so grey. Left out of the menu text while it is read, `OwnBox` draws them, the tick comes from the element.
- **The beat of the chosen row** (`MenuBeat`): the game's own value, window system +0x1EC (0x552DEA, guide: `ZWINDOWS::UpdateAlpha`): 250 to 50 in half a second, back in a quarter.
- **Two pages over each other** (run mc7): after "back" on a sub-page no page of ours was open for a frame, and the game took the same press. `hButton`/`hAxis` now also ask `OwnUp()`, and `NameFrame` brings the page under it back at once (mc8).
- **Briefing twice beside each other** (pc3): `Paused()` waited three frames; with a page over the whole picture it is true at once (pc4, 2 players: same frame, back too).
- Seen: main menu, all option pages of the original and most of ours, colours, names, pause, controllers, briefing, map, weapons, results, newspaper; 1 to 3 players, 1280x720, 1280x800, 1920x1080. Not looked at: listening page, statistics, loadout for several, inventory (the same function draws them).
