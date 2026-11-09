param([string]$Port = 'COM8')
$ErrorActionPreference = 'Stop'
$staticOutput = Join-Path (Split-Path -Parent $PSScriptRoot) 'output\lcd-static-diagnostic'
New-Item -ItemType Directory -Path $staticOutput -Force | Out-Null
$staticLog = [System.Text.StringBuilder]::new()
$staticSerial = [System.IO.Ports.SerialPort]::new($Port, 115200)
$staticSerial.DtrEnable = $false
$staticSerial.RtsEnable = $false
$staticSerial.WriteTimeout = 1000

function Capture-Static([int]$DurationMs) {
    $staticTimer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($staticTimer.ElapsedMilliseconds -lt $DurationMs) {
        $chunk = $staticSerial.ReadExisting()
        if ($chunk) { [void]$staticLog.Append($chunk) }
        Start-Sleep -Milliseconds 100
    }
}

try {
    $staticSerial.Open()
    Capture-Static 12000
    if ($staticLog.ToString() -notmatch '\[LCD-STATIC\] uptime_ms=') {
        throw 'Static diagnostic heartbeat absent; no commands sent.'
    }
    $staticSerial.Write('r')
    $staticWait = [System.Diagnostics.Stopwatch]::StartNew()
    $staticOffset = $staticLog.Length
    do { Capture-Static 250 } while (
        $staticWait.ElapsedMilliseconds -lt 20000 -and
        $staticLog.ToString().Substring($staticOffset) -notmatch 'QUIET: RGB commands complete'
    )
    if ($staticLog.ToString().Substring($staticOffset) -notmatch 'QUIET: RGB commands complete') {
        throw 'Static redraw did not acknowledge completion.'
    }
    $quietStart = $staticLog.Length
    Capture-Static 5000
    $quietPhase = $staticLog.ToString().Substring($quietStart)
    $staticSerial.Write('u')
    $updateStart = $staticLog.Length
    Capture-Static 4500
    $updatePhase = $staticLog.ToString().Substring($updateStart)
    $staticSerial.Write('u')
    $stopStart = $staticLog.Length
    Capture-Static 3200
    $stopPhase = $staticLog.ToString().Substring($stopStart)
    $quietOK = $quietPhase -match 'mode=QUIET updates=0'
    $updateOK = $updatePhase -match 'mode=UPDATING updates=[1-9]'
    $stoppedCounts = @([regex]::Matches($stopPhase, 'mode=QUIET updates=(\d+)') | ForEach-Object { $_.Groups[1].Value })
    $stopOK = $stoppedCounts.Count -ge 2 -and @($stoppedCounts | Select-Object -Unique).Count -eq 1
    $summary = [ordered]@{
        result = $(if ($quietOK -and $updateOK -and $stopOK) { 'PASS' } else { 'FAIL' })
        port = $Port
        quiet_heartbeat = $quietOK
        updating_heartbeat = $updateOK
        stopped_update_count_stable = $stopOK
        scope = 'USB-powered UART state transitions and software draw execution; panel display and battery-only behavior require user observation.'
    }
    $summary | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $staticOutput 'uart-result.json') -Encoding utf8
    $summary | ConvertTo-Json | Write-Output
    if ($summary.result -ne 'PASS') { throw 'Static diagnostic checks failed.' }
}
finally {
    if ($staticSerial.IsOpen) { $staticSerial.Close() }
    $staticSerial.Dispose()
    $staticLog.ToString() | Set-Content -LiteralPath (Join-Path $staticOutput 'uart-test.log') -Encoding utf8
}
