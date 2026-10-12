"""Rebuild paper tables and vector architecture figures from repository source."""
from pathlib import Path
import csv, hashlib, json, re
from html import escape

REPO=Path(__file__).resolve().parents[2]
R=REPO/'research'
def csv_out(name,fields,rows):
 p=R/'tables'/name;p.parent.mkdir(exist_ok=True)
 with p.open('w',newline='',encoding='utf-8-sig') as f:
  w=csv.writer(f);w.writerow(fields);w.writerows(rows)
pins=[('LCD','SCK','GPIO9','SPI','code'),('LCD','MOSI','GPIO10','SPI','code'),('LCD','RESET','GPIO11','GPIO','code'),('LCD','DC','GPIO12','GPIO','code'),('LCD','CS','GND','always selected','code'),('LCD','VCC','SYS5V','power','prototype contract'),('LCD','LED','3V3','power','prototype contract'),('BUTTON','UP','GPIO4','active LOW','code'),('BUTTON','DOWN','GPIO5','active LOW','code'),('BUTTON','LEFT/BACK','GPIO6','active LOW','code'),('BUTTON','RIGHT','GPIO7','active LOW','code'),('BUTTON','OK','GPIO15','active LOW','code'),('LEFT_POGO','SDA','GPIO1','I2C 25kHz','code'),('LEFT_POGO','SCL','GPIO2','I2C 25kHz','code'),('RIGHT_POGO','SDA','GPIO42','I2C 25kHz','code'),('RIGHT_POGO','SCL','GPIO41','I2C 25kHz','code'),('BATTERY','ADC','GPIO8','100k/100k +100nF','code; protection-ground review pending'),('C5_MODULE','SDA','GPIO0','slave 0x32','code'),('C5_MODULE','SCL','GPIO1','slave 0x32','code')]
csv_out('hardware-pin-map.csv',['component','signal','pin_or_net','interface','evidence'],pins)
claims=[
 ('LC01','Module identity and dynamic UI','SOURCE;DEVICE_LOG;USER_REPORT','project/LogicCube_main/LogicCube_main.ino;research/evidence/logs/','Implemented; historical IR communication observed','No current repeated success rate'),
 ('LC02','Two independent ports GPIO1/2 and42/41','SOURCE','project/LogicCube_main/hardware_config.h','Current wiring contract','All modules/dual simultaneous hotplug not quantitatively evaluated'),
 ('LC03','Nominal disconnect0.5-1s','SOURCE','project/LogicCube_main/LogicCube_main.ino','Design estimate at idle','Not empirical percentile; C5 quiet periods excluded'),
 ('LC04','IR record EEPROM and replay','SOURCE;USER_REPORT','project/ATtiny85_IR_Module/ATtiny85_IR_Module.ino;research/evidence/conversation-observations-ko.md','Implemented bounded envelope recorder','Air purifier replay failed; compatibility unproven'),
 ('LC05','Crypto six algorithm education','SOURCE;HISTORICAL_HOST_TEST','project/LogicCube_main/crypto_engine.h;project/output/module-integration/crypto-v45-verification.json','Algorithm round-trip education implementation','Not secure key storage or standard-vector conformance'),
 ('LC06','Battery operation','USER_REPORT','research/evidence/conversation-observations-ko.md','Prototype battery-powered operation was reported','No runtime/current profile or universal hotplug reliability'),
 ('LC07','Battery80% at4043mV','DEVICE_LOG','research/evidence/conversation-observations-ko.md','Voltage-derived indicator working in supplied log','No true SoC accuracy; no charging-status input'),
 ('LC08','GPS coordinates/geofence','DEVICE_LOG;HISTORICAL_SOURCE','project/circuit-diagrams/09-gps-uart-module.md;research/evidence/conversation-observations-ko.md','NMEA received; no fix observed','Absent from latest v5.4 firmware'),
 ('LC09','C5 dual-band and network services','SOURCE','project/ESP32_C5_WiFi_Module/NETWORK_FEATURES.md','Current source implementation v14/protocol6','Latest full compile/upload/device tests not run'),
 ('LC10','Education effectiveness','PLANNED','research/07-evaluation-plan-ko.md','Educational content design','No participants/control group/pre-post results'),
 ('LC11','PCB','DRAFT;CAD_CHECK','project/LogicCube_PCB/design_draft/','Schematic and provisional placement','64 unrouted; no fabricated board'),
 ('LC12','Python5 and Node28 checks','HOST_TEST','research/validation/check-results.json','Archive date rerun passed','Legacy preview/test scope; not complete current firmware E2E'),
 ('LC13','100uF removal fixes hotplug case','USER_REPORT','research/evidence/conversation-observations-ko.md','One reported configuration improved','Inrush causal waveform unmeasured'),
 ('LC14','USB HID education demo','SOURCE;HISTORICAL_HOST_TEST','project/LogicCube_main/LogicCube_main.ino;project/preview-editor/tests/','Explicit input gated demo','Host mock not real targetPC execution'),
 ('LC15','FM/RDS module','PLANNED;HISTORICAL_SCHEMATIC','project/circuit-diagrams/07-radio-module.md','Receiver circuit concept','No current firmware/UI/RDS result')]
csv_out('claim-ledger.csv',['id','claim','evidence_level','source_paths','permitted_statement','limits'],claims)
features=[
 ('Main','ILI9488/button/UI/180degree rotation','current source;historical user report','v5.4.0','Latest complete hardware regression missing'),
 ('Module','Left/right independent I2C discovery','current source','v5.4.0','No repeated reliability distribution'),
 ('IR','Record/save/replay/erase one frame','current source;user partial observation','ATtiny v2','Appliance replay failed'),
 ('Crypto','Six-position selector + main calculation','current source;historical host tests','ATtiny v2','Rotary latest hardware unverified'),
 ('WiFi identity','ATtiny type + LED; main S3 radio','legacy-compatible current source','ATtiny v1','Not independent RF module'),
 ('C5','Dual-band scan/AP/bulk transfer','current source','v14/protocol6','Latest final revision device unverified'),
 ('C5','STA/web/TCP/UDP/HTTP/NVS/features','current source','v14/protocol6','Compile/upload/hardware unverified'),
 ('Battery','Voltage approximate percent/filter','current source;historical diagnostic log','v5.4.0','No SoC accuracy/runtime/chargingstatus proof'),
 ('GPS','NMEA/fix/geofence UI','historical experiment','v5.1.1','NO_FIX; removed from current firmware'),
 ('Radio','FM/RDS','planned historical circuit','no current firmware','Not implemented device result'),
 ('PCB','Carrier schematic/placement','draft','2026-10-12','No routing/manufacturing'),
 ('Education','Learning effectiveness','planned','none','No study data')]
csv_out('feature-matrix.csv',['area','feature','status','version','limitations'],features)
csv_out('experiment-template.csv',['experiment_id','trial','date_time','git_commit','main_version','module_version','circuit_revision','power','battery_mv','port','connect_mode','condition','success','latency_ms','reset_count','failure_reason','raw_log_path','equipment','notes'],[])
sources={}
for folder in ['LogicCube_main','ATtiny85_IR_Module','ATtiny85_Crypto_Module','ATtiny85_WiFi_Module','ESP32_C5_WiFi_Module','ESP32_IR_Module_Test','ESP32_IR_LCD_Test']:
 for p in sorted((REPO/'project'/folder).glob('*')):
  if p.suffix in {'.ino','.h'}:sources[p.relative_to(REPO).as_posix()]={'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'normalized_sha256':hashlib.sha256(p.read_text(encoding='utf8').replace('\r\n','\n').encode('utf8')).hexdigest(),'bytes':p.stat().st_size}
firmware=(REPO/'project/LogicCube_main/LogicCube_main.ino').read_text(encoding='utf8')
snap={'archive_date':'2026-10-12','main_version':re.search(r'#define FIRMWARE_VER "([^"]+)"',firmware).group(1),'scope':'source files only; no claim of compiling/uploading this revision','files':sources}
(R/'validation').mkdir(exist_ok=True)
(R/'validation/source-snapshot.json').write_text(json.dumps(snap,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
(R/'figures').mkdir(exist_ok=True)
(R/'figures/system-architecture.mmd').write_text('''flowchart LR
  BAT[1S battery] --> TP[Protected TP4056]
  TP --> MT[MT3608 nominal 5V]
  MT --> SW[Physical switch]
  SW --> S3[ESP32-S3 main]
  SW --> LCD[ILI9488 480x320]
  S3 -->|SPI9/10/11/12| LCD
  BTN[5 buttons4/5/6/7/15] --> S3
  ADC[GPIO8 battery divider] --> S3
  S3 -->|left I2C1/2| L[4-pin port]
  S3 -->|right I2C42/41| R[4-pin port]
  L -. replaceable .-> IR[ATtiny85 IR0x30]
  L -. replaceable .-> CR[ATtiny85 selector0x31]
  R -. replaceable .-> C5[ESP32-C5 WiFi0x32]
''',encoding='utf8')
parts=['<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="720" viewBox="0 0 1200 720">','<rect width="1200" height="720" fill="#f7fafc"/>','<defs><marker id="arrow" markerWidth="10" markerHeight="10" refX="8" refY="5" orient="auto"><path d="M0 0 L10 5 L0 10Z" fill="#46647d"/></marker></defs>','<style>text{font-family:Arial,sans-serif;fill:#17324d}.title{font-size:25px;font-weight:bold}.box{fill:white;stroke:#46647d;stroke-width:2}.label{font-size:18px}.small{font-size:14px}.edge{stroke:#46647d;stroke-width:2;fill:none;marker-end:url(#arrow)}</style>','<text x="32" y="40" class="title">LogicCube implementation architecture</text>','<text x="32" y="65" class="small">Source-based diagram, 2026-10-12. Firmware implementation does not imply end-to-end device validation.</text>']
def box(x,y,w,h,lines):
 parts.append(f'<rect class="box" x="{x}" y="{y}" width="{w}" height="{h}" rx="8"/>')
 for i,line in enumerate(lines):parts.append(f'<text class="label" x="{x+15}" y="{y+30+i*26}">{escape(line)}</text>')
def edge(path,label,x,y):
 parts.append(f'<path class="edge" d="{path}"/>');parts.append(f'<text class="small" x="{x}" y="{y}">{escape(label)}</text>')
box(35,105,200,95,['1S battery','TP4056 protection'])
box(295,105,190,95,['MT3608','5V + physical switch'])
box(310,280,300,130,['ESP32-S3 main','UI / cryptography / control','GPIO8 voltage indicator','3.3V module interfaces'])
box(750,105,330,95,['ILI9488 480 x 320 LCD','SPI9/10/11/12; CS grounded'])
box(35,300,200,95,['Five buttons','4 / 5 / 6 / 7 / 15'])
box(85,490,260,90,['Left I2C: GPIO1/2','4 pins; nominal25kHz'])
box(655,280,350,130,['Right I2C: GPIO42/41','4 pins; nominal25kHz','UART0 GPIO43/44 separate'])
box(30,620,280,65,['ATtiny85 IR: address0x30'])
box(355,620,300,65,['ATtiny85 selector:0x31'])
box(780,490,350,110,['ESP32-C5 WiFi:0x32','SDA0 / SCL1; protocol6','Scan / AP / network services'])
edge('M235 150 H295','OUT',249,138)
edge('M390 200 V280','system5V',400,245)
edge('M485 150 H750','system5V',550,138)
edge('M585 280 V240 H915 V200','SPI',730,229)
edge('M235 347 H310','activeLOW',245,335)
edge('M390 410 V455 H215 V490','left bus',265,446)
edge('M610 347 H655','right bus',613,335)
edge('M215 580 V620','alternative attachment',55,609)
edge('M345 535 H505 V620','alternative attachment',371,566)
edge('M930 410 V490','module',940,453)
parts.append('</svg>');(R/'figures/system-architecture.svg').write_text('\n'.join(parts),encoding='utf8')
print(f'Generated four CSV tables, two architecture files, snapshot of {len(sources)} source files')
