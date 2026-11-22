# Finds state objects that the code overruns (docs/pc_port/native_plan.md, N1): builds the guard flavour (every state object ends at an unreadable
# page), runs the scripted replay and lists every object whose guard page was touched, with the source line.
#   powershell -File tools\guard_check.ps1 [frames]
# Each finding is a table that the symbol files split into several names: give it its real size (SIZE) or hold it together with its
# neighbours (HOLD) in src/data/known_objects.txt, then run again. The normal flavour is generated again at the end.
param([int]$Frames = 3000)
$ErrorActionPreference = 'Continue'
Set-Location (Split-Path -Parent $PSScriptRoot)
$env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
$py = if ($env:PYTHON) { $env:PYTHON } else { "python" }
& $py tools\codegen\gen_layout.py --guard | Out-Null
Get-Process batman_guard -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item build\pc\batman_guard.exe -ErrorAction SilentlyContinue
cmd /c "platform\pc\scripts\build.bat -j8 EXE=build/pc/batman_guard.exe" > build\mk.log 2>&1
Remove-Item build\guard.txt -ErrorAction SilentlyContinue
$press = 'start@100-105,' + ((300..($Frames * 3) | Where-Object { $_ % 40 -eq 0 } | ForEach-Object { "cross@$_-$($_ + 4)" }) -join ',')
$job = Start-Job -ArgumentList $press, $Frames {
    param($p, $f)
    Set-Location $using:PWD
    $env:BATMAN_PRESS = $p; $env:BATMAN_VIRTUALTIME = '1'; $env:BATMAN_GUARDLOG = '1'; $env:BATMAN_QUIT = "$f"
    $env:PATH = "C:\msys64\mingw32\bin;$env:PATH"
    & .\build\pc\batman_guard.exe 2>&1 | Out-Null
}
Wait-Job $job -Timeout 600 | Out-Null
Stop-Job $job
Get-Process batman_guard -ErrorAction SilentlyContinue | Stop-Process -Force
if (Test-Path build\guard.txt) {
    Get-Content build\guard.txt | Sort-Object -Unique | ForEach-Object {
        $t = $_ -split ' '
        $where = & C:\msys64\mingw32\bin\addr2line.exe -f -C -p -e build\pc\batman_guard.exe $t[2]
        "{0} ({1}): {2}" -f $t[0], $t[1], $where
    }
} else { 'no overruns in this run' }
& $py tools\codegen\gen_layout.py | Out-Null
