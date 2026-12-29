# load.ps1 <seconds>: how much of the PC the test game takes, once every 5 s after it has started: processor seconds per second, graphics card in percent, memory
param([int]$secs = 80)
$end = (Get-Date).AddSeconds($secs); $was = $null; $cpu = @(); $gpu = @(); $mem = 0; $gm = 0; $part = @{}
while ((Get-Date) -lt $end) {
    $p = Get-Process HitmanBloodMoney -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '*Mods*' } | Select-Object -First 1
    if ($p) {
        $now = Get-Date
        try { $all = (Get-Counter "\GPU Engine(pid_$($p.Id)_*)\Utilization Percentage" -ErrorAction Stop).CounterSamples; $g = ($all | Measure-Object CookedValue -Sum).Sum; foreach ($c in $all) { $e = $c.InstanceName -replace '.*engtype_', ''; $part[$e] = $part[$e] + $c.CookedValue } } catch { $g = $null }
        try { $gm = [Math]::Max($gm, ((Get-Counter "\GPU Process Memory(pid_$($p.Id)_*)\Dedicated Usage" -ErrorAction Stop).CounterSamples | Measure-Object CookedValue -Sum).Sum / 1MB) } catch { }
        $mem = [Math]::Max($mem, $p.WorkingSet64 / 1MB)
        if ($was -and $was[2] -eq $p.Id) { $cpu += ($p.TotalProcessorTime.TotalSeconds - $was[1]) / ($now - $was[0]).TotalSeconds; $gpu += $g }
        $was = @($now, $p.TotalProcessorTime.TotalSeconds, $p.Id)
    }
    Start-Sleep -Seconds 4
}
"processor (1 = one core): " + (($cpu | ForEach-Object { '{0:N2}' -f $_ }) -join ' ')
"graphics card %: " + (($gpu | ForEach-Object { '{0:N0}' -f $_ }) -join ' ')
"memory {0:N0} MB, on the card {1:N0} MB" -f $mem, $gm
"parts of the card, summed: " + (($part.GetEnumerator() | Where-Object { $_.Value -gt 0 } | ForEach-Object { '{0} {1:N0}' -f $_.Key, $_.Value }) -join ', ')
