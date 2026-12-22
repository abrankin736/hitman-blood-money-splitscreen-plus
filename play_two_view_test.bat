@echo off
rem Starts the TEST COPY in the first mission with two players. Close the game window to stop. Steam must be running.
rem A player takes a controller by pressing any button on it once player 2 has appeared. Xbox, PlayStation and Switch 2 Pro pads work.
rem pad1 / pad2: 1 = this player may take a controller, 0 = not. Player 1 always has keyboard and mouse as well.
rem   One controller (for player 2):  pad1=0 pad2=1      Two controllers:  pad1=1 pad2=1  (player 1 presses first)
rem turn = stick turning speed in percent.
python -I "%~dp0tools\run_test.py" manual 14400 scene=M01\M01_main.gms res=1920x1080 mode=1 yaw=0 spawn=60 dx=120 bot=0 pad1=0 pad2=1 turn=100 shotMs=9000000 shots=9999
pause
