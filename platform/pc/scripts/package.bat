@echo off
rem Makes a release archive of the PC port: dist\batman_pc_<commit>.zip
rem Run platform\pc\scripts\build.bat first. The archive holds the exe, SDL2.dll, run.bat and README.txt, no game data.
setlocal
set MINGW=C:\msys64\mingw32\bin
cd /d "%~dp0..\..\.." || exit /b 1
if not exist build\pc\batman.exe (
    echo build\pc\batman.exe not found: run platform\pc\scripts\build.bat first
    exit /b 1
)
for /f %%h in ('git rev-parse --short HEAD') do set REV=%%h
set NAME=batman_pc_%REV%
set STAGE=dist\%NAME%
if exist dist\%NAME% rmdir /s /q dist\%NAME%
if exist dist\%NAME%.zip del dist\%NAME%.zip
mkdir %STAGE%\disc
mkdir %STAGE%\build
copy /y build\pc\batman.exe %STAGE%\ >nul
copy /y %MINGW%\SDL2.dll %STAGE%\ >nul
copy /y platform\pc\release\README.txt %STAGE%\ >nul
copy /y platform\pc\release\run.bat %STAGE%\ >nul
echo Put your own game files here, see ..\README.txt> %STAGE%\disc\PUT_GAME_FILES_HERE.txt
powershell -NoProfile -Command "Compress-Archive -Path 'dist\%NAME%' -DestinationPath 'dist\%NAME%.zip' -Force"
echo.
echo Created dist\%NAME%.zip
