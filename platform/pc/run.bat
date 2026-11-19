@echo off
rem Runs the PC port from the repository root. The game's console output (stderr, "[game] ...") is shown here
rem and also saved to build\log.txt. Debug variables can be set before the call, e.g.:
rem   set BATMAN_QUIT=600 && platform\pc\run.bat
setlocal
set PATH=C:\msys64\mingw32\bin;%PATH%
cd /d "%~dp0\..\.."
if not exist build\pc\batman.exe (
    echo build\pc\batman.exe not found: run platform\pc\build.bat first
    exit /b 1
)
if not exist disc\file_system\SLUS_003.93 (
    echo disc\file_system\SLUS_003.93 not found: put your own game files into disc\
    exit /b 1
)
rem cmd merges stderr into stdout itself, so PowerShell does not turn the game's log lines into errors
powershell -NoProfile -Command "cmd /c 'build\pc\batman.exe 2>&1' | Tee-Object -FilePath build\log.txt"
exit /b %ERRORLEVEL%
