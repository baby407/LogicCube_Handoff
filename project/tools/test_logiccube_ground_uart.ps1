param([string]$Port = 'COM8')
$ErrorActionPreference = 'Stop'
$mainOutput = Join-Path (Split-Path -Parent $PSScriptRoot) 'output\main-ground-check'
New-Item -ItemType Directory -Path $mainOutput -Force | Out-Null
$mainLog = [System.Text.StringBuilder]::new()
$mainSerial = [System.IO.Ports.SerialPort]::new($Port, 115200)
$mainSerial.DtrEnable = $false
$mainSerial.RtsEnable = $false
$mainSerial.WriteTimeout = 1000
function Capture-Main([int]$Milliseconds) {
    $timer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt $Milliseconds) {
        $chunk = $mainSerial.ReadExisting()
        if ($chunk) { [void]$mainLog.Append($chunk) }
        Start-Sleep -Milliseconds 100
    }
}
try {
    $mainSerial.Open()
    Capture-Main 7000
    $mainSerial.Write('?')
    Capture-Main 2500
    if ($mainLog.ToString() -notmatch '\[DIAG\] uptime_ms=') {
        throw 'Main diagnostic response absent; no navigation commands sent.'
    }
    # Selection changes redraw the main menu; do not enter or execute a feature.
    foreach ($key in @('s', 's', 'w', 'w')) {
        $mainSerial.Write($key)
        Capture-Main 1000
    }
    $mainSerial.Write('?')
    Capture-Main 2500
    $raw = $mainLog.ToString()
    $uptimes = @([regex]::Matches($raw, '\[DIAG\] uptime_ms=(\d+)') | ForEach-Object { [long]$_.Groups[1].Value })
    $monotonic = $uptimes.Count -ge 2
    for ($i = 1; $i -lt $uptimes.Count; $i++) {
        if ($uptimes[$i] -le $uptimes[$i - 1]) { $monotonic = $false }
    }
    $downCount = [regex]::Matches($raw, '\[INPUT\] DOWN serial').Count
    $upCount = [regex]::Matches($raw, '\[INPUT\] UP serial').Count
    $drawn = $raw -match 'display_pending=0 recovery_armed=\d+ screen_drawn=1'
    $fatal = $raw -match 'Guru Meditation|panic\(|Brownout detector|abort\(\)'
    $summary = [ordered]@{
        result = $(if ($monotonic -and $downCount -eq 2 -and $upCount -eq 2 -and $drawn -and -not $fatal) { 'PASS' } else { 'FAIL' })
        port = $Port
        diagnostic_responses = $uptimes.Count
        uptime_monotonic = $monotonic
        down_acknowledgements = $downCount
        up_acknowledgements = $upCount
        software_screen_drawn_no_pending_recovery = $drawn
        fatal_error_seen = $fatal
        scope = 'USB-powered UART diagnostics and menu selection/redraw execution only; physical LCD image and battery-only main operation require user observation.'
    }
    $summary | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $mainOutput 'uart-result.json') -Encoding utf8
    $summary | ConvertTo-Json | Write-Output
    if ($summary.result -ne 'PASS') { throw 'Main UART verification did not pass.' }
}
finally {
    if ($mainSerial.IsOpen) { $mainSerial.Close() }
    $mainSerial.Dispose()
    $mainLog.ToString() | Set-Content -LiteralPath (Join-Path $mainOutput 'uart-test.log') -Encoding utf8
}
