@echo off
rem Builds the PC port (MSYS2 mingw32 toolchain required). Output: build\pc\batman.exe
rem Extra arguments go to make, e.g.:  platform\pc\scripts\build.bat -j8
setlocal
set MINGW=C:\msys64\mingw32\bin
set PATH=%MINGW%;C:\msys64\usr\bin;%PATH%
cd /d "%~dp0..\..\.." || exit /b 1
if not exist "%MINGW%\gcc.exe" (
    echo mingw32 toolchain not found in %MINGW%
    exit /b 1
)
mingw32-make -f platform/pc/Makefile -k -j4 CC=C:/msys64/mingw32/bin/gcc.exe %*
exit /b %ERRORLEVEL%
