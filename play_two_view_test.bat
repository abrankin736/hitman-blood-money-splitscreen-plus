@echo off
rem Starts the TEST COPY in the first mission. Close the game window to stop. Steam must be running, the PC unlocked.
rem ---- number of players when you just press Enter: 1, 2, 3 or 4 ----
set PLAYERS=4
rem ---- 1 = the film at the start of the mission is skipped, 0 = it is shown ----
set SKIPFILM=1
set /p PLAYERS=How many players, 1 to 4? Just press Enter for %PLAYERS%: 
set PLAYERS=%PLAYERS: =%
for %%N in (1 2 3 4) do if "%PLAYERS%"=="%%N" goto play
echo Please type 1, 2, 3 or 4.
pause
exit /b 1
:play
rem A player takes a controller by pressing any button on it once the others have appeared. Xbox, PlayStation and Switch 2 Pro pads work.
rem pad1 to pad4: 1 = this player may take a controller, 0 = not. Player 1 always has keyboard and mouse as well.
rem   Player 1 on keyboard: pad1=0      Everybody on controllers: pad1=1 (player 1 presses first, then player 2, and so on)
rem turn = stick turning speed in percent.
python -I "%~dp0tools\run_test.py" manual 14400 scene=M01\M01_main.gms res=1920x1080 mode=1 yaw=0 spawn=60 dx=120 dz=120 players=%PLAYERS% bot=0 pad1=0 pad2=1 pad3=1 pad4=1 skip=%SKIPFILM% turn=100 shotMs=9000000 shots=9999
pause
