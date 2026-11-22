@echo off
rem Runs the PC port from the repository root. The game's console output (stderr, "[game] ...") is shown here
rem and also saved to build\log.txt. A crash shows a message box (address, registers, function names of the crash and
rem of the likely callers) and writes the same text to build\crash.txt. Debug variables can be set before the call, e.g.:
rem   set BATMAN_QUIT=600 && platform\pc\scripts\run.bat
rem Set BATMAN_GDB=1 to run under gdb and save a crash backtrace in the log.
setlocal
set PATH=C:\msys64\mingw32\bin;%PATH%
cd /d "%~dp0..\..\.." || exit /b 1
if not exist build\pc\batman.exe (
    echo build\pc\batman.exe not found: run platform\pc\scripts\build.bat first
    exit /b 1
)
if not exist disc\file_system\SLUS_003.93 (
    echo disc\file_system\SLUS_003.93 not found: put your own game files into disc\
    exit /b 1
)
set RUNCMD=build\pc\batman.exe
if defined BATMAN_GDB (
    if exist C:\msys64\mingw32\bin\gdb.exe (
        set RUNCMD=gdb -q -batch -x platform\pc\scripts\crash.gdb --args build\pc\batman.exe
    ) else (
        echo gdb not found in C:\msys64\mingw32\bin ^(pacman -S mingw-w64-i686-gdb^)
    )
)
rem cmd merges stderr into stdout itself, so PowerShell does not turn the game's log lines into errors
powershell -NoProfile -Command "cmd /c '%RUNCMD% 2>&1' | Tee-Object -FilePath build\log.txt"
exit /b %ERRORLEVEL%
