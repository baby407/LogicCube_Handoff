param([string]$Port = 'COM8')
$ErrorActionPreference = 'Stop'
$diagRoot = Split-Path -Parent $PSScriptRoot
$diagOutput = Join-Path $diagRoot 'output\lcd-battery-diagnostic'
New-Item -ItemType Directory -Path $diagOutput -Force | Out-Null
$diagCapture = [System.Text.StringBuilder]::new()
$diagSerial = [System.IO.Ports.SerialPort]::new($Port, 115200)
$diagSerial.DtrEnable = $false
$diagSerial.RtsEnable = $false
$diagSerial.ReadTimeout = 300
$diagSerial.WriteTimeout = 1000

function Capture-DiagnosticPhase([string]$Label, [int]$DurationMs) {
    [void]$diagCapture.AppendLine("--- $Label ---")
    $diagTimer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($diagTimer.ElapsedMilliseconds -lt $DurationMs) {
        $diagChunk = $diagSerial.ReadExisting()
        if ($diagChunk) { [void]$diagCapture.Append($diagChunk) }
        Start-Sleep -Milliseconds 100
    }
}

function Wait-DiagnosticText([string]$Pattern, [int]$DurationMs, [int]$StartOffset) {
    $diagWaitTimer = [System.Diagnostics.Stopwatch]::StartNew()
    while ($diagWaitTimer.ElapsedMilliseconds -lt $DurationMs) {
        $diagChunk = $diagSerial.ReadExisting()
        if ($diagChunk) { [void]$diagCapture.Append($diagChunk) }
        if ($diagCapture.ToString().Substring($StartOffset) -match $Pattern) { return }
        Start-Sleep -Milliseconds 100
    }
    throw "Timed out waiting for diagnostic reply: $Pattern"
}

try {
    $diagSerial.Open()
    Capture-DiagnosticPhase 'Initial 8MHz' 6000
    if ($diagCapture.ToString() -notmatch '\[LCD-DIAG\] uptime_ms=') {
        throw 'Diagnostic heartbeat not detected. No test commands were sent.'
    }
    $diagStartOffset = $diagCapture.Length
    $diagSerial.Write('r')
    Wait-DiagnosticText 'draw commands complete spi_hz=1000000' 20000 $diagStartOffset
    Capture-DiagnosticPhase '1MHz heartbeat after redraw' 3200
    $diagStartOffset = $diagCapture.Length
    $diagSerial.Write('f')
    Wait-DiagnosticText 'draw commands complete spi_hz=8000000' 12000 $diagStartOffset
    Capture-DiagnosticPhase '8MHz heartbeat after redraw' 3200

    $diagRaw = $diagCapture.ToString()
    $diagMatches = [regex]::Matches($diagRaw, '\[LCD-DIAG\] uptime_ms=(\d+) spi_hz=(\d+) heap=(\d+)')
    $diagUptimes = @($diagMatches | ForEach-Object { [long]$_.Groups[1].Value })
    $diagHeaps = @($diagMatches | ForEach-Object { [long]$_.Groups[3].Value })
    $diagMonotonic = $true
    for ($diagIndex = 1; $diagIndex -lt $diagUptimes.Count; $diagIndex++) {
        if ($diagUptimes[$diagIndex] -le $diagUptimes[$diagIndex - 1]) { $diagMonotonic = $false }
    }
    $diagSlowAck = $diagRaw -match 'draw commands complete spi_hz=1000000'
    $diagFastAck = $diagRaw -match 'draw commands complete spi_hz=8000000'
    $diagSlowHeartbeats = @($diagMatches | Where-Object { $_.Groups[2].Value -eq '1000000' }).Count
    $diagFastHeartbeats = @($diagMatches | Where-Object { $_.Groups[2].Value -eq '8000000' }).Count
    $diagPass = $diagMatches.Count -ge 8 -and $diagMonotonic -and $diagSlowAck -and $diagFastAck -and $diagSlowHeartbeats -ge 2 -and $diagFastHeartbeats -ge 4
    $diagSummary = [ordered]@{
        checked_at = (Get-Date).ToString('o')
        port = $Port
        baud = 115200
        result = $(if ($diagPass) { 'PASS' } else { 'FAIL' })
        heartbeat_count = $diagMatches.Count
        uptime_monotonic = $diagMonotonic
        retry_1mhz_acknowledged = $diagSlowAck
        restore_8mhz_acknowledged = $diagFastAck
        heartbeat_1mhz_count = $diagSlowHeartbeats
        heartbeat_8mhz_count = $diagFastHeartbeats
        min_heap = ($diagHeaps | Measure-Object -Minimum).Minimum
        max_heap = ($diagHeaps | Measure-Object -Maximum).Maximum
        scope = 'UART heartbeat and software LCD initialization/draw execution only; panel pixels and SPI waveforms are not read back.'
        battery_only_test = 'NOT PERFORMED: USB cable remains connected; user must disconnect it for the battery test.'
    }
    $diagJson = $diagSummary | ConvertTo-Json -Depth 4
    $diagJson | Set-Content -LiteralPath (Join-Path $diagOutput 'uart-test-result.json') -Encoding utf8
    Write-Output $diagJson
    if (-not $diagPass) { throw 'Diagnostic UART checks did not all pass.' }
}
finally {
    if ($diagSerial.IsOpen) { $diagSerial.Close() }
    $diagSerial.Dispose()
    $diagCapture.ToString() | Set-Content -LiteralPath (Join-Path $diagOutput 'uart-test.log') -Encoding utf8
}
