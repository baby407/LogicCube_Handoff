param([string]$Port = 'COM8')
$ErrorActionPreference = 'Stop'
$autoOutput = Join-Path (Split-Path -Parent $PSScriptRoot) 'output\lcd-static-diagnostic'
New-Item -ItemType Directory -Path $autoOutput -Force | Out-Null
$autoLog = [System.Text.StringBuilder]::new()
$autoSerial = [System.IO.Ports.SerialPort]::new($Port, 115200)
$autoSerial.DtrEnable = $false
$autoSerial.RtsEnable = $false
$autoSerial.WriteTimeout = 1000
function Capture-Automatic([int]$Milliseconds) {
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt $Milliseconds) {
        $chunk = $autoSerial.ReadExisting()
        if ($chunk) { [void]$autoLog.Append($chunk) }
        Start-Sleep -Milliseconds 100
    }
}
try {
    $autoSerial.Open()
    Capture-Automatic 12000
    if ($autoLog.ToString() -notmatch '\[LCD-STATIC\] uptime_ms=') {
        throw 'No diagnostic heartbeat; no command sent.'
    }
    $autoOffset = $autoLog.Length
    $autoSerial.Write('r')
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    $seenPhase1 = $false
    $seenPhase2 = $false
    while ($timer.ElapsedMilliseconds -lt 85000) {
        Capture-Automatic 500
        $phaseLog = $autoLog.ToString().Substring($autoOffset)
        if (-not $seenPhase1 -and $phaseLog -match 'AUTO phase=1') {
            $seenPhase1 = $true
            Write-Output 'Observed automatic update start after quiet phase.'
        }
        if ($phaseLog -match 'AUTO phase=2') {
            $seenPhase2 = $true
            Write-Output 'Observed automatic update stop.'
            Capture-Automatic 3200
            break
        }
    }
    $phaseLog = $autoLog.ToString().Substring($autoOffset)
    $initialQuiet = $phaseLog -match 'mode=QUIET updates=0'
    $activeUpdates = $phaseLog -match 'mode=UPDATING updates=[1-9]'
    $stopIndex = $phaseLog.IndexOf('AUTO phase=2')
    $stoppedCounts = @()
    if ($stopIndex -ge 0) {
        $stoppedCounts = @([regex]::Matches($phaseLog.Substring($stopIndex), 'mode=QUIET updates=(\d+)') | ForEach-Object { [int]$_.Groups[1].Value })
    }
    $stopped = $stoppedCounts.Count -ge 2 -and @($stoppedCounts | Select-Object -Unique).Count -eq 1
    $summary = [ordered]@{
        result = $(if ($initialQuiet -and $seenPhase1 -and $activeUpdates -and $seenPhase2 -and $stopped) { 'PASS' } else { 'FAIL' })
        port = $Port
        initial_quiet = $initialQuiet
        automatic_update_start = $seenPhase1
        update_heartbeat = $activeUpdates
        automatic_update_stop = $seenPhase2
        stopped_update_count_stable = $stopped
        scope = 'USB-powered UART automatic phase sequence and software execution only. Battery-only panel result requires user observation.'
    }
    $summary | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $autoOutput 'automatic-uart-result.json') -Encoding utf8
    $summary | ConvertTo-Json | Write-Output
    if ($summary.result -ne 'PASS') { throw 'Automatic diagnostic sequence failed.' }
}
finally {
    if ($autoSerial.IsOpen) { $autoSerial.Close() }
    $autoSerial.Dispose()
    $autoLog.ToString() | Set-Content -LiteralPath (Join-Path $autoOutput 'automatic-uart-test.log') -Encoding utf8
}
