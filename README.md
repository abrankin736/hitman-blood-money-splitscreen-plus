# Hitman: Blood Money - local split screen

A mod for up to 4 players on one PC, in one running copy of the game. Every player is a 47 with his own view, camera and
controller. No networking.

It is a stand-in `dinput8.dll` that changes the running game in memory. The game's own files are not modified, and Steam's
ownership check stays as it is.

**State:** in development. `HANDOVER.md` says what works and what is open, `NOTES.md` holds the history and dead ends.

## Which game

Only the Steam version, app 6860, build string `blood-build3-20060601-26089`. On any other build the mod does nothing.

## Controls

Player 1 can use keyboard and mouse. Everybody else takes a controller by pressing a button on it. Xbox names; on a PlayStation pad A, B, X, Y are cross, circle, square, triangle.

| Button | In the game |
|---|---|
| Left stick, right stick | walk (all the way = run), look |
| Right trigger, right bumper | shoot or hit, reload |
| Left trigger | sneak |
| A, held | use what is offered, list of everything that can be done |
| B, held | pick up, list of what lies here |
| X, held | draw or put away the weapon, inventory in your own part of the screen (D-pad left or right chooses, letting go takes; choosing the rifle case unpacks it) |
| Y | drop |
| D-pad left or right | second use of the item, such as the scope |
| D-pad up, down | zoom |
| Left stick held down, right stick pressed | throw, first person |
| Left bumper | map (left stick moves it, right stick zooms, B closes it) |
| Start, Back | pause menu, briefing |
| Both sticks pressed in for a second, or F9 on the keyboard | everybody comes to player 1 (if somebody is stuck or fell off the map) |

## Options

Options > Split screen, in the main menu and in the pause menu. The choice is kept.

| Option | At first | What it does |
|---|---|---|
| A warning guard for every player | on | the guard who tells you off first comes for each player, not only for one |
| Guards share out the players | on | guards who fight spread over the players instead of all taking the same one |
| Slow motion when somebody is dying | off | as in the game with one player; it slows everybody down |
| Dying players can be saved | on | press the action button beside them and stay for three seconds |
| Inventory in your own part of the screen | on | a list for each player; the others play on |
| Everybody must be at the exit to leave | off | "Escape" is refused until all players are within 10 m of whoever presses it |
| Contracts: race for random targets | off | see below |
| Contracts: next target on the same map | off | no restart of the map between two targets |
| Contracts: points to win | 5 | 1 to 20 |

## Contracts

A race for 2 to 4 players, in any mission except the training, the funeral and the hideout. Somebody on the map is the target and carries a red diamond.
He or she has to die in the way on the screen: gun, shot to the head, fiber wire, poison syringe, knife in hand, something thrown, accident or bomb.
Whoever does it first gets a point. The wrong way gives nobody a point. Then the map starts again with a new target, until somebody has enough points.
Everybody gets the tool that is needed. Nothing is written into your profile.

- **Fiber wire:** sneak up from behind with the wire in hand, hold the right trigger and let go when you are close.
- **Poison syringe:** from behind, close, look at the target, right trigger.
- **Bomb:** take the mine in hand and put it down with Y. Then the detonator, within about 25 m of the bomb, right trigger. It takes a few seconds.
- **Something thrown:** hold the left stick down with the knife or tool in hand.

Details: `CONTRACTS.md`.

## Faster with DXVK

The game speaks an old form of Direct3D that costs a lot of processor time with four views. [DXVK](https://github.com/doitsujin/dxvk) (zlib licence) translates it to Vulkan.
In fights with four players it made 35 to 44 frames a second out of 26 to 29; in quiet scenes it changes little. It is not part of this mod:

1. Download the official release (tested: 3.2.1) and unpack it.
2. Copy `d3d9.dll` from its **x32** folder beside `HitmanBloodMoney.exe`.
3. To go back, delete that `d3d9.dll`.

## Controllers

The mod uses [SDL 3](https://github.com/libsdl-org/SDL) if `SDL3.dll` lies beside `dinput8.dll` in the game folder: take the official
`win32-x86` release (tested with 3.4.22, zlib licence). Without it, Xbox, PlayStation and Switch 2 Pro pads work through the older built-in way.
A controller that loses its connection gets its player back when it returns.

## Building and testing

- Visual Studio 2022 Build Tools (32-bit C++), Python 3 with `capstone` for the analysis scripts.
- `tools/make.sh` (or `tools/build.bat`) builds the DLL and copies it into a separate test copy of the game, never into the Steam folder. `make.sh` ends with BUILD OK or BUILD FAILED.
- `tools/br.sh <run> <seconds> [settings]` builds, runs the test copy and collects the log and pictures.
- The folder paths at the top of these scripts are fixed to one PC and need changing elsewhere.

## Not in this repository

Game files, unpacked or decompiled game code, saves and play logs. You need your own copy of the game.

## Credit

Structure and names come from [Open Blood Money](https://github.com/RobiasTheTieper/open-blood-money) (MIT), a
decompilation of the PS2 version. Addresses for the PC version were checked separately.
