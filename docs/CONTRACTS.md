# Contracts mode

Idea of the owner (2026-12-23). Everything is in `src/contracts.h`. Somebody on the map is the target and has to die in a given way. There are three types (option "Type", `racerules`):

- **Kill and escape** (0, the normal one, wish of the owner of the same evening): the killer is marked and has to reach the exit before the others stop him.
- **First to kill** (1, the first version): the kill itself gives the point.
- **Elusive target** (2, wish of the players, 24 December): as Kill and escape, but nothing leads to the target.

What is still open is in `../HANDOVER.md`. The older idea, contracts made by playing them, is at the end.

## Kill and escape

1. Friendly fire is off, whatever the option on the Split screen page says. Target, method and tools as below, points 1 to 3.
2. Right method: the killer is marked and friendly fire is on for everybody. He sees a green mark at the nearest exit, the others a red one over him.
3. He is within 2.5 m of the exit, or uses the exit's own action: the points of the kill (point 4 of "First to kill"), and 1 more if his own rank is Silent Assassin or Professional. Then the map restarts, or he has won.
4. He goes down first: nobody scores, the map restarts.
5. Anybody else who goes down is back at his start after five seconds with full health, during the hunt and during the chase.
6. Wrong method, or nobody's doing: no point, the map restarts.

**His own rank** is the original's rule (0x6CFE80, guide `CalculateRating`) fed with his own deeds: `RankOf`. Witnesses are the people the original itself notes (0x6AC280, `AddWitness`), kept per player. The same number is shown above the health display.
**Exits** are the places of the mission's own "Escape" actions (`FindExits`), so each mission keeps its own. A mission without one falls back to "First to kill".

## Elusive target

1. No red diamond, no distance, no arrow and no mark on the map. In a mission where he is one of the mission's own targets his usual mark is taken away as in the other types.
2. Everybody sees who it is and the method. Option "Show last seen" (`raceseen=1`, normally off, wish of the owner): also the place where the target was last seen, for example "Wine Cellar, Main Room".
3. The place is the name of the room in the game's own data (`Place`; the room of a person: 0x432900, guide `ZBaseGeom::GetOwnerRoom`). It is renewed every 60 seconds; that number is ours.
4. From the kill on, everything is as in Kill and escape: marked, exit, points, deaths.
5. He has the role "target" in the game, only without the sign on the map (`AsTarget`). Without the role his death counted as a killed bystander, 12 points of the rating (until 27 December).

## First to kill

1. Switch it on in Options > Contracts: "Contracts mode". It starts in the mission you are in. At least two players.
2. Three seconds after the start a target and a way are drawn. Everybody sees the name, the clothes, the way, the points and a red mark over the target with the distance; beside or behind the player the mark is an arrow at the edge of the view.
3. Everybody gets what the way needs (fiber wire, poison syringe, knife, bomb with remote). If the mission does not know the thing, another way is drawn.
4. Since 27 December (page "Points"): the given way 2 points, any other way 1 (-1 to 3 can be chosen), nobody's doing none. Either way a new target follows.
5. After every target the map starts again. Option "Keep the map" leaves it as it is.
6. A player who goes down is back where he started after five seconds, with full health, and nobody can die for good (`hDie`): a deadly fall or an order to die only puts him down. If all are down at the same moment, the map starts again and nobody gets a point. In "Kill and escape" it also starts again when the marked player goes down.
7. After five minutes (`contracttime`) any way counts.
8. Points to win: slider in the options, 1 to 20, normally 10 (5 before the given way was worth 2). The winner is shown for 15 seconds, then a new race begins.

Nobody can leave and the mission cannot be won or lost while it runs, so **no money and no progress is written into the profile**. The training, the funeral and the hideout are left out, as in the guide.

## The ways

| Way | Counts when |
|---|---|
| gun | the last hit was a bullet from a gun |
| shot to the head | the same, and the bullet hit bone 1 |
| fiber wire | damage kind 4 or 16 and no syringe, or the wire was the weapon |
| poison syringe | the poison syringe was the weapon (its damage kind is the same as the wire's) |
| knife or tool in hand | a close-combat weapon that is still in the attacker's hand |
| thrown | the weapon is not in the attacker's hand any more |
| accident | the game has marked the death as an accident; nothing else counts then |
| bomb | damage kind 7, or a bomb was the weapon; the point goes to whoever put it down (`src/bombs.h`) |

## Where it comes from

- Who can be a target, the names and the exceptions follow the guide's contracts mode (`port/builtin_mods/contracts`: `generate.lua`, `names.lua`, `levels.lua`; MIT licence). The mission's own targets lose their mark (role 2) and are drawn like everybody else, about one round in five (`racestory=20`); the guide leaves them out.
- Role and map picture: 0x6A47E0. Person: role +0x900, clothes +0x904, +0xA3F bit 8 = accident.
- Every hit is message 0x921 with the weapon, the bone and the kind of damage. Wire, syringe and explosions also come through `WeaponUsed` (0x6ADC00).
- Held back: MissionFailed 0x6ABF00, MissionCompleted 0x6ABA80, **MissionCompleted2 0x6AEC80, which writes money and progress into the profile**, and every action called "Escape".
- Ours, not the game's: points, being marked, the 2.5 m at the exit, the five seconds, the time limit, 12 m between a new target and the nearest player.

## Settings for tests

`contracts=1 racerules=0 (1 = First to kill, 2 = Elusive target) samemap=1 racepoints=3` (or `points=`), `way=` 0 any, 1 gun, 2 head, 3 wire, 4 poison, 5 knife, 6 thrown, 7 accident, 8 bomb, `contracttime=` seconds, `seed=`, `contractlist=1` lists everybody who could be the target, the place of each and the raw room names.
With `bot=12` all four hunt the target; in scripts (`bot=15`) `@target` is the target's name.

## Later: contracts made by playing

As in the newer games: mark one to three people, kill them, leave; weapon and clothes become the conditions. Would need an exit of our own, a result page, a file for the contracts and a way to find the same person again (names are not always unique, so the starting place has to be kept too).
