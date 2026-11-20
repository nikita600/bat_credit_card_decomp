@echo off
rem Starts the game from this folder. The log is also saved to build\log.txt.
setlocal
cd /d "%~dp0"
if not exist disc\file_system\SLUS_003.93 (
    echo disc\file_system\SLUS_003.93 not found.
    echo Put your own game files into the disc folder, see README.txt
    pause
    exit /b 1
)
if not exist build mkdir build
powershell -NoProfile -Command "cmd /c 'batman.exe 2>&1' | Tee-Object -FilePath build\log.txt"
if errorlevel 1 pause
