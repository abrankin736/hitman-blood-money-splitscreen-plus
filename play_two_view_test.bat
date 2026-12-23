@echo off
rem Starts the TEST COPY of the game the normal way: films, main menu, briefing, missions one after the other. Close the game window to stop. Steam must be running, the PC unlocked.
rem It has its own saves folder (a copy of yours from 22 December), so your real saves are never touched.
rem ---- number of players when you just press Enter: 1, 2, 3 or 4 ----
set PLAYERS=4
rem ---- 0 = films and cut scenes are shown (A or Start on any controller, or Esc, skips them), 1 = they are skipped by themselves ----
set SKIPFILM=0
rem ---- does player 1 play on a controller too? 0 = keyboard and mouse, 1 = controller ----
set PAD1=0
set /p PLAYERS=How many players, 1 to 4? Just press Enter for %PLAYERS%: 
set PLAYERS=%PLAYERS: =%
for %%N in (1 2 3 4) do if "%PLAYERS%"=="%%N" goto who
echo Please type 1, 2, 3 or 4.
pause
exit /b 1
:who
set ANSWER=n
set /p ANSWER=Does player 1 use a controller too? Type y or n, just press Enter for keyboard and mouse: 
if /i "%ANSWER:~0,1%"=="y" set PAD1=1
rem A player takes a controller by pressing any button on it. Xbox, PlayStation and Switch 2 Pro pads work.
rem If player 1 uses one, he presses first, then player 2, and so on. The others appear beside player 1 when a mission has started.
rem turn = stick turning speed in percent.
python -I "%~dp0tools\run_test.py" manual 14400 res=1920x1080 mode=1 yaw=0 spawn=60 dx=120 dz=120 players=%PLAYERS% bot=0 pad1=%PAD1% pad2=1 pad3=1 pad4=1 skip=%SKIPFILM% turn=100 shotMs=9000000 shots=9999
pause
