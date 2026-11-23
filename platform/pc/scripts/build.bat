@echo off
rem Builds the PC port with MSYS2. Set BATMAN_ARCH=x64 for build\pc64\batman.exe.
rem Extra arguments go to make, e.g.:  platform\pc\scripts\build.bat -j8
setlocal
if not defined BATMAN_ARCH set "BATMAN_ARCH=x86"
set "MINGW=C:\msys64\mingw32\bin"
if /i "%BATMAN_ARCH%"=="x64" set "MINGW=C:\msys64\mingw64\bin"
set PATH=%MINGW%;C:\msys64\usr\bin;%PATH%
cd /d "%~dp0..\..\.." || exit /b 1
if not exist "%MINGW%\gcc.exe" (
    echo MinGW toolchain not found in %MINGW%
    exit /b 1
)
mingw32-make -f platform/pc/Makefile -k -j4 ARCH=%BATMAN_ARCH% CC="%MINGW:\=/%/gcc.exe" %*
exit /b %ERRORLEVEL%
