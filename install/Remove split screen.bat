@echo off
rem Takes the split screen mod out of your Hitman Blood Money again. It only deletes what the mod brought. Your saves and any copy of them stay where they are.
setlocal
set "SELF=%~f0"
set "GAME=%~1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText($env:SELF); Invoke-Expression $t.Substring($t.IndexOf('#'+'START'))"
if not "%~2"=="nopause" pause
exit /b
#START
$ErrorActionPreference = 'Stop'
function Stop-Here($why) { Write-Host ''; Write-Host $why -ForegroundColor Yellow; Write-Host 'Nothing was changed.'; exit 1 }
$game = $env:GAME
if (-not $game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath; $places = @()
    if ($steam) { $places += $steam; $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'; if (Test-Path -LiteralPath $vdf) { $places += [regex]::Matches([IO.File]::ReadAllText($vdf), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } } }
    foreach ($p in $places) { $try = Join-Path $p 'steamapps\common\Hitman Blood Money'; if (Test-Path -LiteralPath (Join-Path $try 'splitscreen_files.txt')) { $game = (Get-Item -LiteralPath $try).FullName; break } }
}
$list = if ($game) { Join-Path $game 'splitscreen_files.txt' }
if (-not $list -or -not (Test-Path -LiteralPath $list)) { Stop-Here 'The split screen mod is not installed.' }
Write-Host "Game folder: $game"
if (Get-Process HitmanBloodMoney -ErrorAction SilentlyContinue) { Stop-Here 'The game is running. Please close it and try again.' }
$left = 0
foreach ($l in Get-Content -LiteralPath $list) {
    $a = $l -split '\|'; if ($a.Count -ne 2 -or $a[0] -match '[\\/:]') { continue }; $f = Join-Path $game $a[0]; if (-not (Test-Path -LiteralPath $f)) { continue }
    if ((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -eq $a[1]) { Remove-Item -LiteralPath $f; Write-Host "removed $($a[0])" } else { $left++; Write-Host "left alone: $($a[0]) was changed by something else" -ForegroundColor Yellow }
}
foreach ($n in 'options.ini', 'splitscreen.ini', 'splitscreen.log', 'splitscreen_before.log', 'HitmanBloodMoney_d3d9.log', 'loadout.txt', 'splitscreen_files.txt') { $f = Join-Path $game $n; if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f; Write-Host "removed $n" } }
$logs = Join-Path $game 'older logs'; if (Test-Path -LiteralPath $logs) { Get-ChildItem -LiteralPath $logs -File | Where-Object { $_.Name -match '^\d{4}-\d\d-\d\d \d\d\.\d\d\.\d\d\.log$' } | Remove-Item; if (-not (Get-ChildItem -LiteralPath $logs)) { Remove-Item -LiteralPath $logs; Write-Host 'removed older logs' } }
# The music folders: only when nothing of the player's is in them.
$music = Join-Path $game 'music'
if (Test-Path -LiteralPath $music) {
    if (@(Get-ChildItem -LiteralPath $music -Recurse -File | Where-Object { $_.Name -ne 'volumes.ini' }).Count) { Write-Host 'left there: music (your own files are in it)' }
    else {
        $v = Join-Path $music 'volumes.ini'; if (Test-Path -LiteralPath $v) { Remove-Item -LiteralPath $v }
        foreach ($m in 'calm', 'alarm', 'event', 'menu') { $f = Join-Path $music $m; if ((Test-Path -LiteralPath $f) -and -not (Get-ChildItem -LiteralPath $f -Force)) { Remove-Item -LiteralPath $f } }
        if (-not (Get-ChildItem -LiteralPath $music -Force)) { Remove-Item -LiteralPath $music; Write-Host 'removed music (empty)' }
    }
}
foreach ($n in 'crash reports', 'records.ini', 'upgrades.txt', 'bought.txt') { if (Test-Path -LiteralPath (Join-Path $game $n)) { Write-Host "left there: $n (delete it yourself if you do not need it)" } }
Write-Host ''; if ($left) { Write-Host 'Done, except for the file named above.' -ForegroundColor Yellow } else { Write-Host 'Done. The game is as it was before.' -ForegroundColor Green }
Write-Host 'Your saves were not touched. If you had them copied, the copy is in your Documents folder: "Hitman Blood Money - copy before split screen ...".'
