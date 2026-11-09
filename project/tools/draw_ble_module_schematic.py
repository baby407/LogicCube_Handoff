"""Generate the LogicCube C3 BLE wiring diagram (not a routed PCB/netlist)."""
from pathlib import Path
from html import escape
import shutil

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'design'
OUT.mkdir(exist_ok=True)
parts = ['''<svg xmlns="http://www.w3.org/2000/svg" width="1500" height="1100" viewBox="0 0 1500 1100">
<rect width="1500" height="1100" fill="#f3f7fb"/>
<style>
text {font-family:'Malgun Gothic','Noto Sans CJK KR',Arial,sans-serif;fill:#17324d}
.title {font-size:32px;font-weight:700}.head{font-size:24px;font-weight:700}
.label{font-size:21px}.small{font-size:18px}.tiny{font-size:16px}
.box{fill:white;stroke:#46647d;stroke-width:2}.wire{fill:none;stroke:#19667e;stroke-width:4;stroke-linecap:round}
.power{fill:none;stroke:#bb423c;stroke-width:4}.ground{fill:none;stroke:#46556b;stroke-width:4}
.res{fill:white;stroke:#19667e;stroke-width:3}.warn{fill:#8c3d15;font-size:19px}
</style>
<text x="40" y="50" class="title">LogicCube BLE 모듈 — ESP32-C3-DevKitM-1</text>
<text x="40" y="86" class="label">외부 LED 없음 · 기존 4핀 포고핀 사용 · 전원을 끄고 연결하는 기본 시험 회로</text>
<text x="40" y="118" class="small">논리 배선도: 단자 위치는 실제 보드 배치가 아닙니다. 보드에 인쇄된 3V3 / GND / IO4 / IO5를 확인하세요.</text>
''']
def text(x,y,label,css='label'):
    parts.append(f'<text x="{x}" y="{y}" class="{css}">{escape(label)}</text>')
def path(d,css='wire'):
    parts.append(f'<path d="{d}" class="{css}"/>')
def rect(x,y,w,h,css='box'):
    parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" class="{css}"/>')
def dot(x,y,color='#19667e'):
    parts.append(f'<circle cx="{x}" cy="{y}" r="5" fill="{color}"/>')
def gnd(x,y):
    path(f'M{x} {y} v15 m-22 0 h44 m-35 9 h26 m-18 9 h10','ground')
rect(40,155,1420,545)
rect(70,210,270,430)
text(94,245,'J1  모듈 쪽 포고핀','head')
for y,label in [(300,'1  3.3V'),(630,'2  GND'),(430,'3  SDA'),(550,'4  SCL')]:
    text(100,y-12,label);dot(340,y)
rect(1000,210,420,430)
text(1020,249,'U1  ESP32-C3-DevKitM-1','head')
text(1020,288,'3V3  (J1-2 または J1-3)'.replace('または','또는'))
text(1020,418,'IO4 / GPIO4  (J3-11)')
text(1020,538,'IO5 / GPIO5  (J3-10)')
text(1020,618,'GND  (예: J1-1)')
path('M340 300 H1000','power')
text(470,283,'3V3_BLE — 전원 직결, 5V 핀에는 연결하지 않음','small')
for y,name in [(430,'R1'),(550,'R2')]:
    path(f'M340 {y} H620 M720 {y} H1000')
    rect(620,y-17,100,34,'res')
    text(616,y-32,f'{name}  100Ω','small')
    text(760,y-12,'I²C 데이터' if name=='R1' else 'I²C 클록','small')
path('M340 630 H1000','ground')
text(540,662,'모듈 · 메인 · C3의 GND는 공통','small')
text(80,190,'① 전원·신호 연결','head')
rect(40,720,850,260)
text(65,756,'② 전원 커패시터 — C3의 3V3 / GND 핀 가까이','head')
path('M220 800 H720','power')
text(70,807,'3V3_BLE','small')
path('M220 925 H720','ground')
for x,name,value in [(360,'C1','0.1µF / 104'),(630,'C2','10µF ≥ 6.3V')]:
    path(f'M{x} 800 V845 M{x-20} 845 H{x+20} M{x-20} 860 H{x+20} M{x} 860 V925')
    dot(x,800,'#bb423c');dot(x,925,'#46556b')
    text(x+34,844,name,'small');text(x+34,875,value,'small')
text(110,932,'GND','small')
text(65,965,'C1·C2는 병렬입니다. C2가 전해형이면 +는 3V3, −는 GND.','small')
rect(915,720,545,260)
text(940,756,'③ 메인 쪽 기존 설정','head')
text(940,795,'왼쪽: SDA GPIO1 / SCL GPIO2')
text(940,832,'오른쪽: SDA GPIO42 / SCL GPIO41')
text(940,869,'각 SDA·SCL → 기존 4.7kΩ → 3.3V','small')
text(940,906,'C3 쪽에 풀업 저항을 중복 추가하지 않음','small')
text(940,943,'예정: 주소 0x33 · SDA4 / SCL5 · 25kHz','small')
text(45,1015,'USB 업로드: 포고핀을 먼저 분리 → C3 USB 연결. USB와 포고 전원을 동시에 공급하지 마세요.','warn')
text(45,1046,'기본 회로는 핫플러그 검증 전입니다. 3.3V 공급 여유 확인 필요; 100µF·47Ω 전원 저항은 추가하지 않습니다.','small')
text(45,1077,'설계안 / 실물 미검증 · 외부 LED·추가 RESET 회로 없음 · 보드 내장 안테나 부분을 금속으로 덮지 마세요.','tiny')
parts.append('</svg>')
svg = OUT / 'ble-module-pogo-schematic.svg'
svg.write_text('\n'.join(parts)+'\n',encoding='utf8')
repo_design=ROOT/'LogicCube_Handoff/project/design'
if repo_design.is_dir():shutil.copy2(svg,repo_design/svg.name)
print(svg)
