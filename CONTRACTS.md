# Contracts mode

Idea of the owner (2026-12-23). The first version is a **race** (`src/contracts.h`): somebody on the map is the target and has to die in a given way. Whoever does that first gets a point; whoever has enough points first wins.
What was tested and what was not is in `HANDOVER.md`. The older idea, contracts made by playing them, is at the end.

## How it plays

1. Switch it on in Options > Split screen: "Contracts: race for random targets". It starts in the mission you are in. At least two players.
2. Three seconds after the start a target and a way are drawn. Everybody sees the name, the clothes, the way, the points and a red mark over the target with the distance; beside or behind the player the mark is an arrow at the edge of the view.
3. Everybody gets what the way needs (fiber wire, poison syringe, knife, bomb with remote). If the mission does not know the thing, another way is drawn.
4. Right way: one point. Wrong way, or nobody's doing: no point. Either way a new target follows.
5. After every target the map starts again. Option "next target on the same map" leaves it as it is.
6. A player who goes down is back where he started after five seconds, with full health. If somebody dies for good all the same, the map starts again and nobody gets a point.
7. After five minutes (`contracttime`) any way counts.
8. Points to win: slider in the options, 1 to 20, normally 5. The winner is shown for 15 seconds, then a new race begins.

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
- Ours, not the game's: points, the five seconds, the time limit, 12 m between a new target and the nearest player.

## Settings for tests

`contracts=1 samemap=1 racepoints=3` (or `points=`), `way=` 0 any, 1 gun, 2 head, 3 wire, 4 poison, 5 knife, 6 thrown, 7 accident, 8 bomb, `contracttime=` seconds, `seed=`, `contractlist=1` lists everybody who could be the target.
With `bot=12` all four hunt the target; in scripts (`bot=15`) `@target` is the target's name.

## Later: contracts made by playing

As in the newer games: mark one to three people, kill them, leave; weapon and clothes become the conditions. Would need an exit of our own, a result page, a file for the contracts and a way to find the same person again (names are not always unique, so the starting place has to be kept too).
