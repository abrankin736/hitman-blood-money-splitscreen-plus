@echo off
rem Puts the split screen mod into your Hitman Blood Money (Steam). Double-click it. It only adds files, none of the game's own files is changed, and it asks whether to copy your saves first.
setlocal
set "SELF=%~f0"
set "HERE=%~dp0"
set "GAME=%~1"
set "NOASK=%~2"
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
if (Test-Path -LiteralPath $list) { foreach ($l in Get-Content -LiteralPath $list) { $a = $l -split '\|'; if ($a.Count -eq 2) { $known[$a[0]] = @($known[$a[0]]) + $a[1] } } }      # a file can stand there twice: before and after an update
function Is-Foreign($f) { $to = Join-Path $game $f; (Test-Path -LiteralPath $to) -and $known[$f] -notcontains (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash }
$coop = Join-Path $game 'dinput8.dll'
if ((Is-Foreign 'dinput8.dll') -and [Text.Encoding]::GetEncoding(28591).GetString([IO.File]::ReadAllBytes($coop)).Contains('hbm-coop')) { Stop-Here 'The online co-op mod (hbm-coop) is installed. Both mods add players to the game, so only one of them can be in it. Please take that one out first.' }
# The mod's own file works under three names; the first one that no other mod uses is taken.
$as = 'dinput8.dll', 'dsound.dll', 'winmm.dll' | Where-Object { -not (Is-Foreign $_) } | Select-Object -First 1
if (-not $as) { Stop-Here 'Other mods already use dinput8.dll, dsound.dll and winmm.dll. This mod needs one of these names. Please take one of the other mods out first.' }
if (Is-Foreign 'SDL3.dll') { Stop-Here 'There is already a file SDL3.dll in the game folder that is not from this mod. Please take the other mod out first.' }
$put = [ordered]@{ 'dinput8.dll' = $as; 'SDL3.dll' = 'SDL3.dll'; 'd3d9.dll' = 'd3d9.dll' }
$foreign = Is-Foreign 'd3d9.dll'
$off = -not $foreign -and $known['d3d9.dll'] -and -not (Test-Path -LiteralPath (Join-Path $game 'd3d9.dll'))      # deleted by hand because the game did not start with it (READ ME): stays away
if ($foreign -or $off) { $put.Remove('d3d9.dll') }
$saves = if ($env:HBM_SAVES) { $env:HBM_SAVES } else { Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Hitman Blood Money' }      # HBM_SAVES: only for testing this file
if (Test-Path -LiteralPath $saves) {
    # One copy of the same saves is enough: no new one if they are in an earlier copy already.
    function Get-Sum($dir) { $top = (Get-Item -LiteralPath $dir).FullName.Length; (Get-ChildItem -LiteralPath $dir -Recurse -File | Sort-Object FullName | ForEach-Object { $_.FullName.Substring($top) + '|' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }) -join "`n" }
    $sum = Get-Sum $saves
    $same = Get-ChildItem -LiteralPath (Split-Path -Parent $saves) -Directory | Where-Object { $_.Name.StartsWith((Split-Path -Leaf $saves) + ' - copy before split screen ') -and (Get-Sum $_.FullName) -ceq $sum } | Select-Object -First 1
    if ($same) { Write-Host "Your saves are already in an earlier copy: $($same.FullName)" }
    # Enter means yes. Started with "nopause" nobody is there to answer: then they are copied.
    elseif (-not $env:NOASK -and (Read-Host 'Make a copy of your saves first? Enter: yes. N and Enter: no') -match '^\s*n') { Write-Host 'Your saves were not copied. The mod does not change them by being installed.' }
    else {
        $copy = "$saves - copy before split screen " + (Get-Date -Format 'yyyy-MM-dd HH.mm.ss'); Copy-Item -LiteralPath $saves -Destination $copy -Recurse
        $n = @(Get-ChildItem -LiteralPath $saves -Recurse -File).Count; $m = @(Get-ChildItem -LiteralPath $copy -Recurse -File).Count
        if ($n -ne $m) { Stop-Here "Your saves could not be copied completely ($m of $n files)." }
        Write-Host "Your saves were copied to: $copy"
    }
} else { Write-Host 'No saves found, so there was nothing to copy.' }
# Written before anything is copied, old and new: if a copy fails half way, the next try still knows which files are ours.
$new = @(foreach ($f in $put.Keys) { '{0}|{1}' -f $put[$f], (Get-FileHash -LiteralPath (Join-Path $from $f) -Algorithm SHA256).Hash })
if ($off) { $new += 'd3d9.dll|off' }
$old = @(foreach ($f in $known.Keys) { foreach ($h in $known[$f]) { if ($h) { "$f|$h" } } })
Set-Content -LiteralPath $list -Value (@($old + $new) | Select-Object -Unique) -Encoding ASCII
foreach ($f in 'dinput8.dll', 'dsound.dll', 'winmm.dll') { if ($f -ne $as -and $known[$f] -and (Test-Path -LiteralPath (Join-Path $game $f)) -and -not (Is-Foreign $f)) { Remove-Item -LiteralPath (Join-Path $game $f) } }      # from an earlier version, under another name
foreach ($f in $put.Keys) { Copy-Item -LiteralPath (Join-Path $from $f) -Destination (Join-Path $game $put[$f]) -Force }
Set-Content -LiteralPath $list -Value $new -Encoding ASCII
# Folders for the player's own music. What is there already stays as it is; without them the mod still works.
$music = Join-Path $game 'music'
try { foreach ($m in 'calm', 'alarm', 'event', 'menu') { $null = New-Item -ItemType Directory -Force -Path (Join-Path $music $m) } } catch { $music = $null }
Write-Host ''
if ($as -eq 'dinput8.dll') { Write-Host 'The mod is in the game folder as dinput8.dll.' } else { Write-Host "Another mod uses dinput8.dll, so this one was put in as $as. Both files can stay." }
if (Test-Path -LiteralPath (Join-Path $game 'Requiem')) { Write-Host 'The mod Requiem is installed as well. The two have not been tried together: if something goes wrong, take one of them out.' -ForegroundColor Yellow }
Write-Host 'It works as dinput8.dll, dsound.dll or winmm.dll. If you add another mod later that needs the same file name, let it replace the file and run this installer again: it then takes a free name by itself.'
if ($off) { Write-Host 'You had deleted d3d9.dll (DXVK), so it was left out again. To get it back: "Remove split screen.bat", then this installer.' }
if ($foreign) { Write-Host 'Another mod uses d3d9.dll. It was left alone, so DXVK is not used (the game may run slower with several players).' }
Write-Host ''; Write-Host 'Done. Start the game from Steam as always.' -ForegroundColor Green
Write-Host 'Number of players, names, controllers and everything else: Options, Split screen (main menu or pause menu).'
if ($music) { Write-Host "Your own music goes into the folders in $music and is switched on under Options, Enhancements, Music." }
Write-Host 'To take the mod out again: "Remove split screen.bat".'
