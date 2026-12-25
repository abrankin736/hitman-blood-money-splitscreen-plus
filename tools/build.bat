@echo off
rem Builds dinput8.dll into the SSD output folder and puts it in the TEST COPY only.
set "SRC=%~dp0..\src"
set "OUT=C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
set "REV=unknown"
set "DIRTY="
for /f %%i in ('git -C "%~dp0.." rev-parse --short HEAD') do set "REV=%%i"
for /f %%i in ('git -C "%~dp0.." status --porcelain -- src') do set "DIRTY=+"
cd /d "%OUT%\out\build" || exit /b 1
cl /nologo /LD /O2 /MT /W3 /EHa /D_CRT_SECURE_NO_WARNINGS /DMOD_REV=%REV%%DIRTY% "%SRC%\split.cpp" /Fe:dinput8.dll /link /DEF:"%SRC%\split.def" /MAP:dinput8.map user32.lib || exit /b 1
copy /y dinput8.dll "%OUT%\game\dinput8.dll" >nul && echo built
