# Contracts mode: proposal

Idea of the owner (2026-12-23): a mode like "Contracts" in the newer Hitman games. **Researched, nothing built.** Everything here was read in the guide and the PC program; no address below has been hooked or tried.

## How it would play

1. **Create by playing**, as in the newer games: start a mission as a contract, mark one to three people, kill them, leave. What was used (weapon, clothes) becomes the contract's conditions.
2. **Random contract**: the mod picks the target and the condition itself. Good for a quick round.
3. **Play a saved one** from a page "Contracts" in the main menu.
4. In the mission: targets red on the map, a line with name and conditions on the screen, the mission's own goals switched off.
5. All targets dead: an exit opens where the mission has its own. Then a result page of our own: time, conditions kept or not, other people killed, witnesses, bodies found, and who got the target.
6. Players work together, one result for all. "Who gets the target first" could be a second way to play later.

## What is there already

| Part | Where |
|---|---|
| A whole contracts mode for the guide's own port, as a pattern: conditions, names, who must not be a target, exits of 11 missions | guide `port/builtin_mods/contracts`, `randomiser` (Lua, MIT licence) |
| A person's role and map colour (3 = target) | guide `hm3actor.h` `m_eCharacterType`, script function `Changemapiconandcharactertype` |
| One place every death goes through, with weapon and accident | guide `ZHM3LevelControl::CharacterKilled` |
| What 47 wears | 47 +0xFD0; names from the object's name (guide `names.lua`) |
| Who killed whom, for four players | our `stats.h` |
| Menu pages, text in the game's lettering, results rows, own files, test bot | our `menu.h`, `overlay.h`, `stats.h`, `options.h`, `play.h` |

PC level control (`*(*0x81F83C + 0xA48)`), table slots: +0x94 CharacterKilled (0x6ADA40), +0xF0 MissionFailed (0x6ABF00), +0xF8 MissionCompleted (0x6ABA80), +0xFC MissionCompleted2 (0x6AEC80), +0x104/+0x108/+0x10C/+0x110 objectives done / not done / hide / show. Most missions have their own CharacterKilled.
Not found on PC yet: role and icon setter, map icons, the victim's "last weapon" and "accident" fields.

## What has to be built

1. Notice each death with victim, weapon, player and clothes.
2. Block the mission's own endings while a contract runs, except 47's death. **MissionCompleted2 must never run in a contract: it writes money and progress into the profile.**
3. Set roles and icons, and set them again: M02, M03 and M11 change them during play.
4. An exit of our own. The mission's exits stay shut until its real targets are dead.
5. Choosing people: living, on the map, not `!Backup!` or `Reinforcement`, and the guide's list of exceptions.
6. Result page, contract file (`contracts.ini` beside the dll), menu page.

## Risks

- Every mission has its own logic: M04, M06 and M09 fail when a certain person dies, M05 calls reinforcements, scenes wait for the real targets. Each mission needs its own test.
- Finding the same person again: names are not always unique, so the starting place has to be kept too.
- Judging weapon and head shot at the moment of death with several players.

## Order

1. M01 only: random or marked target, any weapon, exit, plain result, saved in a file.
2. Conditions: weapon, accident, clothes, nobody else killed.
3. M03, M08, M05, then the harder ones (M02, M04, M06, M09-M12). M00 and M13 are left out, as in the guide.
