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

Options > Split screen, in the main menu and in the pause menu: a warning guard for every player, guards share out the players, slow motion when somebody is dying,
dying players can be saved (press the action button beside them and stay for three seconds), inventory in your own part of the screen.

## Controllers

The mod uses [SDL 3](https://github.com/libsdl-org/SDL) if `SDL3.dll` lies beside `dinput8.dll` in the game folder: take the official
`win32-x86` release (tested with 3.4.22, zlib licence). Without it, Xbox, PlayStation and Switch 2 Pro pads work through the older built-in way.
A controller that loses its connection gets its player back when it returns.

## Building and testing

- Visual Studio 2022 Build Tools (32-bit C++), Python 3 with `capstone` for the analysis scripts.
- `tools/build.bat` builds the DLL and copies it into a separate test copy of the game, never into the Steam folder.
- `tools/br.sh <run> <seconds> [settings]` builds, runs the test copy and collects the log and pictures.
- The folder paths at the top of these scripts are fixed to one PC and need changing elsewhere.

## Not in this repository

Game files, unpacked or decompiled game code, saves and play logs. You need your own copy of the game.

## Credit

Structure and names come from [Open Blood Money](https://github.com/RobiasTheTieper/open-blood-money) (MIT), a
decompilation of the PS2 version. Addresses for the PC version were checked separately.
