# Builds BulkBuy.asi and runs the tests. Use -Install to copy it to the game (RDR2 must be closed).
# The game is found through Steam; use -Game "<folder>" if it is somewhere else.
param([string]$Game, [switch]$Install)
$ErrorActionPreference = 'Stop'
if (-not $Game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    $libraries = if ($steam) { "$steam/steamapps/libraryfolders.vdf" }
    if ($libraries -and (Test-Path $libraries)) {
        $Game = [regex]::Matches((Get-Content $libraries -Raw), '"path"\s+"([^"]+)"') |
            ForEach-Object { $_.Groups[1].Value.Replace('\\', '\') + '\steamapps\common\Red Dead Redemption 2' } |
            Where-Object { Test-Path "$_\RDR2.exe" } | Select-Object -First 1
    }
}
$hook = if ($Game) { Join-Path $Game 'ScriptHookRDR2.dll' }
$checkHook = $hook -and (Test-Path $hook)
if ($Install -and -not ($Game -and (Test-Path "$Game\RDR2.exe"))) { throw 'The game was not found. Use -Game "<folder>".' }
$root = $PSScriptRoot
$out = Join-Path $root 'build'
New-Item -ItemType Directory -Force $out | Out-Null

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'The C++ build tools were not found.' }

$flags = '/nologo /std:c++20 /utf-8 /O2 /W4 /WX /EHsc /MT'
$script = @"
@echo off
call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
cd /d "$out" || exit /b 1
cl $flags ..\tests\watch_test.cpp /Fe:watch_test.exe /Fo:watch_test.obj || exit /b 1
cl $flags ..\tests\buy_test.cpp /Fe:buy_test.exe /Fo:buy_test.obj || exit /b 1
cl $flags /LD ..\tests\fake_scripthook.cpp /Fe:ScriptHookRDR2.dll /Fo:fake.obj /link /IMPLIB:ScriptHookRDR2.lib || exit /b 1
cl $flags /LD ..\src\main.cpp /Fe:BulkBuy.asi /Fo:main.obj /link ScriptHookRDR2.lib /IMPLIB:mod.lib || exit /b 1
cl $flags ..\tests\mod_test.cpp /Fe:mod_test.exe /Fo:mod_test.obj /link ScriptHookRDR2.lib || exit /b 1
.\watch_test.exe || exit /b 1
.\buy_test.exe || exit /b 1
dumpbin /nologo /imports:ScriptHookRDR2.dll BulkBuy.asi > imports.txt || exit /b 1
dumpbin /nologo /imports BulkBuy.asi > all-imports.txt || exit /b 1
$(if ($checkHook) { "dumpbin /nologo /exports `"$hook`" > exports.txt || exit /b 1" })
"@
$bat = Join-Path $out 'build.bat'
Set-Content $bat $script -Encoding ascii
cmd /c "`"$bat`""
if ($LASTEXITCODE) { throw 'Build or tests failed.' }

# The runs against the fake ScriptHook mostly wait, so they are shared between four processes, each in its own folder.
$parts = 4
$tests = foreach ($i in 0..($parts - 1)) {
    $dir = Join-Path $out "part$i"
    New-Item -ItemType Directory -Force $dir | Out-Null
    foreach ($file in 'mod_test.exe', 'BulkBuy.asi', 'ScriptHookRDR2.dll') { Copy-Item "$out\$file" $dir -Force }
    $test = Start-Process "$dir\mod_test.exe" "$i $parts" -WorkingDirectory $dir -NoNewWindow -PassThru -RedirectStandardOutput "$dir\result.txt"
    $null = $test.Handle      # without this the exit code is lost
    $test
}
$tests | Wait-Process
foreach ($i in 0..($parts - 1)) { Get-Content "$out\part$i\result.txt" }
if ($tests | Where-Object { $_.ExitCode -ne 0 }) { throw 'The mod test failed.' }

# The mod reads the keyboard, but must never press a key, and must not use the network.
$banned = Select-String -Path "$out\all-imports.txt" -Pattern 'SendInput|keybd_event|mouse_event|WS2_32|WINHTTP|WININET|WriteProcessMemory'
if ($banned) { throw "The mod must not import this: $banned" }

# Every function the mod imports must exist in the real ScriptHook.
if ($checkHook) {
    $names = { param($f) [regex]::Matches((Get-Content $f -Raw), '\?\w+@@\S+') | ForEach-Object Value }
    $missing = & $names "$out\imports.txt" | Where-Object { $_ -notin (& $names "$out\exports.txt") }
    if ($missing) { throw "Missing in the installed ScriptHook: $missing" }
    Write-Output 'Imports match the installed ScriptHook.'
} else { Write-Output 'ScriptHookRDR2 was not found, so the imports were not checked against it.' }

if ($Install) {
    if (Get-Process RDR2 -ErrorAction SilentlyContinue) { throw 'Close RDR2 first.' }
    Copy-Item "$out\BulkBuy.asi" $Game -Force
    if (-not (Test-Path "$Game\BulkBuy.ini")) { Copy-Item "$root\BulkBuy.ini" $Game }
    Write-Output "Installed in $Game"
}
