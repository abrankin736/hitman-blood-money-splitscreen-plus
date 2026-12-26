@echo off
rem Puts the split screen mod into your Hitman Blood Money (Steam). Double-click it. It only adds files, none of the game's own files is changed, and your saves are copied first.
setlocal
set "SELF=%~f0"
set "HERE=%~dp0"
set "GAME=%~1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText($env:SELF); Invoke-Expression $t.Substring($t.IndexOf('#'+'START'))"
if not "%~2"=="nopause" pause
exit /b
#START
$ErrorActionPreference = 'Stop'
function Stop-Here($why) { Write-Host ''; Write-Host $why -ForegroundColor Yellow; Write-Host 'Nothing was changed.'; exit 1 }
$from = Join-Path $env:HERE 'files'; $ours = 'dinput8.dll', 'SDL3.dll', 'd3d9.dll'
foreach ($f in $ours) { if (-not (Test-Path -LiteralPath (Join-Path $from $f))) { Stop-Here "The file $f is missing. Please unpack the whole folder first." } }
$game = $env:GAME
if (-not $game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath; $places = @()
    if ($steam) { $places += $steam; $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'; if (Test-Path -LiteralPath $vdf) { $places += [regex]::Matches([IO.File]::ReadAllText($vdf), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } } }
    foreach ($p in $places) { $try = Join-Path $p 'steamapps\common\Hitman Blood Money'; if (Test-Path -LiteralPath (Join-Path $try 'HitmanBloodMoney.exe')) { $game = (Get-Item -LiteralPath $try).FullName; break } }
}
if (-not $game -or -not (Test-Path -LiteralPath (Join-Path $game 'HitmanBloodMoney.exe'))) { Stop-Here 'Hitman Blood Money was not found. You can also drag the game folder onto this file.' }
Write-Host "Game folder: $game"
if (Get-Process HitmanBloodMoney -ErrorAction SilentlyContinue) { Stop-Here 'The game is running. Please close it and try again.' }
if ((Get-FileHash -LiteralPath (Join-Path $game 'HitmanBloodMoney.exe') -Algorithm SHA256).Hash -ne 'B45BF59665F98B6547152218F33A0FE006836290F004960A49C37918F22D2713') { Stop-Here 'This is a different version of the game (the mod is made for the Steam version).' }
$list = Join-Path $game 'splitscreen_files.txt'; $known = @{}
if (Test-Path -LiteralPath $list) { foreach ($l in Get-Content -LiteralPath $list) { $a = $l -split '\|'; if ($a.Count -eq 2) { $known[$a[0]] = $a[1] } } }
function Is-Foreign($f) { $to = Join-Path $game $f; (Test-Path -LiteralPath $to) -and $known[$f] -ne (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash }
# The mod's own file works under three names; the first one that no other mod uses is taken.
$as = 'dinput8.dll', 'dsound.dll', 'winmm.dll' | Where-Object { -not (Is-Foreign $_) } | Select-Object -First 1
if (-not $as) { Stop-Here 'Other mods already use dinput8.dll, dsound.dll and winmm.dll. This mod needs one of these names. Please take one of the other mods out first.' }
if (Is-Foreign 'SDL3.dll') { Stop-Here 'There is already a file SDL3.dll in the game folder that is not from this mod. Please take the other mod out first.' }
$put = [ordered]@{ 'dinput8.dll' = $as; 'SDL3.dll' = 'SDL3.dll'; 'd3d9.dll' = 'd3d9.dll' }
if (Is-Foreign 'd3d9.dll') { $put.Remove('d3d9.dll') }
$saves = if ($env:HBM_SAVES) { $env:HBM_SAVES } else { Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Hitman Blood Money' }      # HBM_SAVES: only for testing this file
if (Test-Path -LiteralPath $saves) {
    $copy = "$saves - copy before split screen " + (Get-Date -Format 'yyyy-MM-dd HH.mm.ss'); Copy-Item -LiteralPath $saves -Destination $copy -Recurse
    $n = @(Get-ChildItem -LiteralPath $saves -Recurse -File).Count; $m = @(Get-ChildItem -LiteralPath $copy -Recurse -File).Count
    if ($n -ne $m) { Stop-Here "Your saves could not be copied completely ($m of $n files)." }
    Write-Host "Your saves were copied to: $copy"
} else { Write-Host 'No saves found, so there was nothing to copy.' }
foreach ($f in 'dinput8.dll', 'dsound.dll', 'winmm.dll') { if ($f -ne $as -and $known[$f] -and (Test-Path -LiteralPath (Join-Path $game $f)) -and -not (Is-Foreign $f)) { Remove-Item -LiteralPath (Join-Path $game $f) } }      # from an earlier version, under another name
$new = foreach ($f in $put.Keys) { $to = Join-Path $game $put[$f]; Copy-Item -LiteralPath (Join-Path $from $f) -Destination $to -Force; '{0}|{1}' -f $put[$f], (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash }
Set-Content -LiteralPath $list -Value $new -Encoding ASCII
Write-Host ''
if ($as -eq 'dinput8.dll') { Write-Host 'The mod is in the game folder as dinput8.dll.' } else { Write-Host "Another mod uses dinput8.dll, so this one was put in as $as. Both can stay." }
Write-Host 'It works as dinput8.dll, dsound.dll or winmm.dll. If you add another mod later that needs the same file name, let it replace the file and run this installer again: it then takes a free name by itself.'
if (-not $put.Contains('d3d9.dll')) { Write-Host 'Another mod uses d3d9.dll. It was left alone, so DXVK is not used (the game may run slower with several players).' }
Write-Host ''; Write-Host 'Done. Start the game from Steam as always.' -ForegroundColor Green
Write-Host 'Number of players, names, controllers and everything else: Options, Split screen (main menu or pause menu).'
Write-Host 'To take the mod out again: "Remove split screen.bat".'
