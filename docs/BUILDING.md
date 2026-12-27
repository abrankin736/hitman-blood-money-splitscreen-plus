# Building and testing

## What you need

- Visual Studio 2022 Build Tools (32-bit C++), Git Bash, Python 3 with `pillow`; for the analysis scripts also `capstone`, and Ghidra for `tools/ghidra`.
- A **test copy** of the game in a folder of its own. Nothing here ever builds into the Steam folder.
- `SDL3.dll` (official `win32-x86` release, tested with 3.4.22) and DXVK's `d3d9.dll` (from the **x32** folder, tested with 3.2.1) beside the game's exe. Without the first the mod uses an older way for controllers, without the second the game is slower: 26 to 29 frames a second instead of 35 to 44 in fights with four players.
- The folder paths at the top of the scripts are fixed to one PC and need changing elsewhere.
- Steam has to be running, and the PC must not be locked.

## Making a package

One after the other, with no game open:

1. Commit. A package is only made from a commit, so that the version in a log names it.
2. `tools/make.sh` builds and copies the DLL into the test copy. It ends with BUILD OK or BUILD FAILED.
3. `tools/dry.sh` checks our own rules without starting the game, in seconds: names, option pages, special rounds, loadouts, and the rating as the game itself works it out.
4. `tools/key.sh` does that too and then plays the seven standard checks (saving, restart after deaths, contracts, keycards, a failing extra, random buttons, the Oval Office), about eight minutes.
5. `tools/package.sh` puts folder and zip into `out/package`, and keeps the DLL with its list of functions in `out/released` for reading crash reports. It refuses a build that has not passed step 3.
6. `tools/release.sh "what is new"` puts the zip on GitHub, with a tag that holds the time of the build. **From then on everybody with an older version is told in the main menu**, so only release what is meant for the players.

**Test games run on a Windows desktop of their own** (`CreateDesktop`, `tools/run_test.py`): nobody sees them, and they never take the screen, keyboard or mouse from whoever uses the PC. `show=1` as a setting puts one on the ordinary desktop.

## The tools

| Tool | What it does |
|---|---|
| `make.sh`, `build.bat` | build |
| `dry.sh`, `key.sh`, `package.sh`, `release.sh` | rules without the game, standard checks, package, new version on GitHub |
| `format.sh` | brings the source into one style; run it before a commit |
| `same.sh base`, then `same.sh` | shows whether a change left the program the same, function by function |
| `play.sh <run> <mission> <players> <seconds> '<script>'` | the bot plays a small script; the steps are at the top of `src/test/play.h` |
| `t.sh <run> <players> [seconds] [settings]` | usual short test in the first mission |
| `all.sh <name> <seconds> ["M02 M03"]` | missions in turn, random buttons |
| `saveload.sh`, `finish.sh`, `ends.sh`, `gates.sh`, `errand.sh` | saving and loading; mission 1 to its end; the way out of any mission; search gates; one kind of thing with every player |
| `br.sh`, `run_test.py` | what the ones above are built on: run the test copy, collect log and pictures |
| `check.py <run>` | looks for faults in a log; runs by itself after every test |
| `sheet.py`, `compare.py`, `black.py`, `prof.py` | pictures of a run on one sheet; split view against the ordinary one (`compare=1`); black areas; where the time goes (`prof=1`) |
| `hbm.py`, `show.py` | disassemble the unpacked program, find callers |
| `pcnames.py`, `names47.py`, `scriptnames.py` | names from the guide for addresses in the PC program |
| `launch_trace.py`, `make_pe.py`, `ghidra/gh.sh` | get the unpacked program out of the running test copy, prepare it for analysis, decompile functions |

Results of a run are in `out/runs/<run>`. Old runs are deleted now and then; the notes keep their names and what they showed.
