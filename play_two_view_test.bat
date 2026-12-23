@echo off
rem Starts the TEST COPY of the game the normal way: films, main menu, briefing, missions one after the other. Close the game window to stop. Steam must be running, the PC unlocked.
rem It has its own saves folder (a copy of yours from 22 December), so your real saves are never touched.
rem Number of players, names, controllers and everything else: Options, Split screen, in the main menu or the pause menu.
python -I "%~dp0tools\run_test.py" manual 86400 res=1920x1080
pause
