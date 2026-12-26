@echo off
rem Puts what is needed to find a fault of the split screen mod into one zip on your desktop. Nothing is sent by itself, and nothing in the game is changed.
setlocal
set "SELF=%~f0"
set "GAME=%~1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText($env:SELF); Invoke-Expression $t.Substring($t.IndexOf('#'+'START'))"
if not "%~2"=="nopause" pause
exit /b
#START
$ErrorActionPreference = 'Stop'
$page = 'https://github.com/abrankin736/hitman-blood-money-splitscreen-plus/issues/new?template=bug_report.yml'
$test = $env:HBM_REPORT      # only for testing this file: the folder the zip goes to; nothing is asked or opened then
$game = $env:GAME
if (-not $game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath; $places = @()
    if ($steam) { $places += $steam; $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'; if (Test-Path -LiteralPath $vdf) { $places += [regex]::Matches([IO.File]::ReadAllText($vdf), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } } }
    foreach ($p in $places) { $try = Join-Path $p 'steamapps\common\Hitman Blood Money'; if (Test-Path -LiteralPath (Join-Path $try 'HitmanBloodMoney.exe')) { $game = (Get-Item -LiteralPath $try).FullName; break } }
}
if (-not $game -or -not (Test-Path -LiteralPath $game)) { Write-Host 'Hitman Blood Money was not found. You can also drag the game folder onto this file.' -ForegroundColor Yellow; exit 1 }
$files = @()
$files += Get-ChildItem -LiteralPath $game -File | Where-Object { $_.Name -in 'splitscreen.log', 'splitscreen_before.log', 'options.ini', 'splitscreen.ini', 'HitmanBloodMoney_d3d9.log' }
foreach ($d in @('crash reports', '.txt', 4), @('crash reports', '.dmp', 4), @('older logs', '.log', 4)) {
    $f = Join-Path $game $d[0]; if (Test-Path -LiteralPath $f) { $files += Get-ChildItem -LiteralPath $f -File | Where-Object { $_.Extension -eq $d[1] } | Sort-Object LastWriteTime -Descending | Select-Object -First $d[2] }
}
if (-not ($files | Where-Object { $_.Extension -in '.log', '.txt', '.dmp' })) { Write-Host 'There is no log yet. Start the game with the split screen mod first, then try again.' -ForegroundColor Yellow; exit 1 }
$say = if ($test) { 'test' } else {
    Write-Host 'What happened? For example: "Flatline, 4 players, crash at the restart after player 2 died".'
    Read-Host 'One line, or just Enter'
}
$name = 'Split Screen Plus report ' + (Get-Date -Format 'yyyy-MM-dd HH.mm.ss')
$tmp = Join-Path ([IO.Path]::GetTempPath()) $name; New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    $user = '(?:' + ((@($env:USERNAME, (Split-Path $env:USERPROFILE -Leaf)) | Where-Object { $_ } | Select-Object -Unique | Sort-Object Length -Descending | ForEach-Object { [regex]::Escape($_) }) -join '|') + ')'      # your Windows name is taken out of everything that is text; the folder can be called differently
    foreach ($f in $files) {
        $sub = if ($f.DirectoryName -eq (Get-Item -LiteralPath $game).FullName) { $tmp } else { Join-Path $tmp $f.Directory.Name }
        if (-not (Test-Path -LiteralPath $sub)) { New-Item -ItemType Directory -Path $sub | Out-Null }
        $to = Join-Path $sub $f.Name; Copy-Item -LiteralPath $f.FullName -Destination $to
        if ($f.Extension -ne '.dmp') { $latin = [Text.Encoding]::GetEncoding(28591); $t = [IO.File]::ReadAllText($to, $latin); [IO.File]::WriteAllText($to, [regex]::Replace($t, "(?i)([\\/]Users[\\/])$user", '${1}USER'), $latin) }
    }
    $pc = @("What happened: $say", "Reported: $(Get-Date -Format 'yyyy-MM-dd HH:mm')")
    foreach ($q in 'splitscreen.log') { $l = Join-Path $tmp $q; if (Test-Path -LiteralPath $l) { $pc += Get-Content -LiteralPath $l -TotalCount 1 } }
    try { $o = Get-CimInstance Win32_OperatingSystem; $pc += "Windows: $($o.Caption) $($o.Version)"; $pc += "Memory: $([math]::Round($o.TotalVisibleMemorySize / 1MB)) GB" } catch { }
    try { Get-CimInstance Win32_VideoController | ForEach-Object { $pc += "Graphics: $($_.Name), driver $($_.DriverVersion), $($_.CurrentHorizontalResolution) x $($_.CurrentVerticalResolution)" }; $pc += "Processor: $(@(Get-CimInstance Win32_Processor)[0].Name)" } catch { }
    Set-Content -LiteralPath (Join-Path $tmp 'What happened.txt') -Value $pc -Encoding UTF8
    $out = if ($test) { $test } else { [Environment]::GetFolderPath('Desktop') }
    $zip = Join-Path $out "$name.zip"; Compress-Archive -Path (Join-Path $tmp '*') -DestinationPath $zip
} finally { Remove-Item -LiteralPath $tmp -Recurse -Force }
Write-Host ''; Write-Host "Done: $zip ($([math]::Round((Get-Item -LiteralPath $zip).Length / 1MB, 1)) MB)" -ForegroundColor Green
Write-Host 'In it: logs, crash reports, the settings of the mod with the names of the players, and what kind of PC this is. No saves.'
Write-Host 'A crash report (.dmp) is a piece of the memory of the game; your Windows name can still be in it.'
if (-not $test) {
    Write-Host ''; Write-Host 'Send the zip to whoever gave you the mod, or report it on GitHub: that page can be read by everybody and needs a free account.'
    Start-Process explorer.exe "/select,`"$zip`""
    if ((Read-Host 'Open the GitHub page now? (y/n)') -match '^\s*[yYjJ]') { Start-Process $page; Write-Host 'Drag the zip into the last box of that page.' }
}
