@echo off
rem Builds the checks without the game (src\test\dry.cpp). Started by dry.sh.
set "OUT=C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\dry"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul 2>nul || exit /b 1
if not exist "%OUT%" mkdir "%OUT%"
cd /d "%OUT%" || exit /b 1
cl /nologo /Od /MT /W0 /EHa /D_CRT_SECURE_NO_WARNINGS /DMOD_REV=dry "%~dp0..\src\test\dry.cpp" /Fe:dry.exe /link /BASE:0x30000000 /FIXED /DYNAMICBASE:NO user32.lib || exit /b 1
echo compiled
