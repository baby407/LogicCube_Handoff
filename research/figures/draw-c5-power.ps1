$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$taskOutput = Join-Path $PSScriptRoot 'C5_hotplug_power.png'
$taskBitmap = New-Object System.Drawing.Bitmap 1500,1040
$taskGraphics = [System.Drawing.Graphics]::FromImage($taskBitmap)
$taskGraphics.Clear([System.Drawing.Color]::White)
$taskGraphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$taskGraphics.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$taskWire = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(32,80,106)),3
$taskInk = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(25,43,58))
$taskAccent = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(220,239,231))
$taskWarning = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(171,53,33))
function Label($x,$y,$value,$size=21,$brush=$taskInk) {
  $taskFont = [System.Drawing.Font]::new('Malgun Gothic',[single]$size,[System.Drawing.FontStyle]::Regular,[System.Drawing.GraphicsUnit]::Pixel)
  $taskGraphics.DrawString($value,$taskFont,$brush,[single]$x,[single]$y)
  $taskFont.Dispose()
}
function Wire($x1,$y1,$x2,$y2) { $taskGraphics.DrawLine($taskWire,[single]$x1,[single]$y1,[single]$x2,[single]$y2) }
function Node($x,$y) { $taskGraphics.FillEllipse($taskInk,[single]($x-5),[single]($y-5),10,10) }
function Ground($x,$y) {
  Wire $x ($y-15) $x $y
  Wire ($x-20) $y ($x+20) $y
  Wire ($x-13) ($y+8) ($x+13) ($y+8)
  Wire ($x-6) ($y+16) ($x+6) ($y+16)
}
function Capacitor($x,$top,$ground,$name,$value,$labelX) {
  Wire $x $top $x ($top+45)
  Wire ($x-20) ($top+45) ($x+20) ($top+45)
  Wire ($x-20) ($top+57) ($x+20) ($top+57)
  Wire $x ($top+57) $x ($ground-15)
  Ground $x $ground
  Label $labelX ($top+28) $name 20
  Label $labelX ($top+54) $value 20
}
Label 45 28 'C5 WiFi 모듈 전원 회로 — 메인 회로 변경 없음' 33
Label 45 79 'TPS22918DBVR / SOT-23-6   ·   모든 추가 부품은 C5 모듈 쪽 포고핀 뒤에 설치' 23
Label 45 120 '기존 포고핀 → C5 3V3 직결선은 제거. VOUT을 우회하는 전원선이 없어야 합니다.' 22 $taskWarning

# Input and automatic enable, both on the C5 side of the connector.
Label 55 207 'J1-1: 3.3V 포고핀' 22
Wire 90 280 530 280
Node 230 280
Node 350 280
Wire 350 280 350 410
Wire 350 410 530 410
Capacitor 230 310 530 'C1' '1µF 세라믹' 70
Wire 230 280 230 310
Label 365 353 'VIN과 ON 직결' 20
Label 65 593 'J1-2: GND 포고핀' 22
Wire 90 640 250 640
Ground 250 640

# U1 schematic symbol; pin names and numbers match the DBV pin table.
$taskGraphics.FillRectangle($taskAccent,530,230,300,330)
$taskGraphics.DrawRectangle($taskWire,530,230,300,330)
Label 580 325 'U1 TPS22918' 25
Label 573 358 '소프트스타트' 23
Label 547 266 '1  VIN' 22
Label 547 396 '3  ON' 22
Label 723 266 'VOUT  6' 22
Label 728 396 'QOD  5' 22
Label 746 486 'CT  4' 22
Label 640 529 'GND  2' 20
Wire 680 560 680 615
Ground 680 630
Wire 830 410 850 410
Label 860 394 '미연결' 19
Wire 830 500 860 500
Capacitor 860 500 655 'C3' '10nF (103)' 886

# Soft-start output, existing bulk cap, EN pull-up and reset RC.
Wire 830 280 1210 280
Node 950 280
Node 1090 280
Wire 950 280 950 310
Capacitor 950 310 530 'C2 기존' '10µF' 970
Wire 1090 280 1090 330
$taskGraphics.DrawRectangle($taskWire,1078,330,24,65)
Wire 1090 395 1090 450
Wire 1090 450 1210 450
Label 1110 331 'R1' 20
Label 1110 359 '10kΩ' 20
Node 1090 450
Capacitor 1090 470 640 'C4' '1µF (105)' 1112
Wire 1090 450 1090 470
Label 925 675 'C4: 기존 EN의 0.1µF를 1µF로 교체' 19

# C5 module.
$taskGraphics.DrawRectangle($taskWire,1210,230,230,350)
Label 1226 266 '3V3' 22
Label 1235 336 'ESP32-C5' 27
Label 1260 373 'N8R8' 23
Label 1226 436 'EN' 22
Label 1280 548 'GND' 20
Wire 1320 580 1320 620
Ground 1320 635

# Existing signal routes, unchanged; ground symbols denote one common net.
Label 45 705 '기존 신호선: 로드 스위치를 거치지 않음' 23
Wire 90 772 1210 772
Label 90 738 'J1 SDA 포고핀' 21
Label 1230 755 'C5 GPIO0' 21
Wire 90 827 1210 827
Label 90 795 'J1 SCL 포고핀' 21
Label 1230 810 'C5 GPIO1' 21
Label 45 866 '모든 GND 기호는 같은 공통 GND입니다. 콘덴서는 각 IC 핀 가까이에 설치하세요.' 21
Label 45 904 '전해 콘덴서 사용 시: +는 전원/EN, −는 GND. C1·C3·C4는 세라믹 권장.' 21
Label 45 943 '핀 번호는 IC 위에서 본 DBV 패키지 기준. 실물 조립 후 전원만 먼저 연결해 끊김을 확인하세요.' 20
Label 45 986 '근거: TI TPS22918 Rev.C 핀 표·CT 설정 / Espressif ESP32-C5 EN 권장 RC. 실물 미검증 설계.' 17
$taskBitmap.Save($taskOutput,[System.Drawing.Imaging.ImageFormat]::Png)
$taskGraphics.Dispose()
$taskBitmap.Dispose()
$taskWire.Dispose()
$taskInk.Dispose()
$taskAccent.Dispose()
$taskWarning.Dispose()
Write-Output $taskOutput
