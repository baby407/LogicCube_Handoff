"""Check paper archive links, source hashes, required artifacts and test scope."""
from pathlib import Path
from datetime import date
import argparse,hashlib,json,re
parser=argparse.ArgumentParser()
parser.add_argument('--verified-on',type=date.fromisoformat,default=date.today())
args=parser.parse_args()
REPO=Path(__file__).resolve().parents[2]
R=REPO/'research'
errors=[];checks=[]
def matches(p,meta,raw_key='sha256'):
 if not p.is_file():return False
 data=p.read_bytes()
 if hashlib.sha256(data).hexdigest()==meta[raw_key]:return True
 try:normalized=data.decode('utf8').replace('\r\n','\n').encode('utf8')
 except UnicodeDecodeError:return False
 return hashlib.sha256(normalized).hexdigest()==meta.get('normalized_sha256')
required=['README.md']+[f'{n:02d}-{suffix}.md' for n,suffix in enumerate(['paper-outline-ko','system-architecture-ko','module-implementation-ko','development-history-ko','evidence-and-results-ko','reproduction-ko','evaluation-plan-ko','pcb-status-ko','education-and-scope-ko','references-ko'],1)]
required+=['tables/claim-ledger.csv','tables/feature-matrix.csv','tables/hardware-pin-map.csv','tables/experiment-template.csv','validation/source-snapshot.json','validation/check-results.json','evidence/conversation-observations-ko.md','evidence/attachment-index.json','evidence/unavailable-originals.json','figures/system-architecture.svg']
for name in required:
 if not (R/name).is_file():errors.append('Missing '+name)
checks.append({'name':'required deliverables','count':len(required)})
snapshot=json.loads((R/'validation/source-snapshot.json').read_text(encoding='utf8'))
locations_file=R/'validation/source-locations-2026-10-12.json'
locations=json.loads(locations_file.read_text(encoding='utf8'))['locations'] if locations_file.exists() else {}
for name,meta in snapshot['files'].items():
 # Preserve October hashes when project/ intentionally advances to newer code.
 p=(REPO/locations.get(name,name)).resolve()
 if not p.is_relative_to(REPO.resolve()):
  errors.append('Source archive path escapes repository: '+name)
  continue
 if not matches(p,meta):errors.append('Source changed: '+name)
checks.append({'name':'source snapshot hashes','count':len(snapshot['files'])})
checks.append({'name':'historical source locations','count':len(locations)})
for row in json.loads((R/'evidence/collection-index.json').read_text(encoding='utf8')):
 p=REPO/row['path']
 if not matches(p,row):errors.append('Collected artifact changed: '+row['path'])
for row in json.loads((R/'evidence/attachment-index.json').read_text(encoding='utf8')):
 p=REPO/row['path']
 if not matches(p,row,'archive_sha256'):errors.append('Log changed: '+row['path'])
protocols=[REPO/'project'/p/'wifi_module_protocol.h' for p in ['LogicCube_main','ESP32_C5_WiFi_Module']]
if protocols[0].read_bytes()!=protocols[1].read_bytes():errors.append('Main/C5 protocol header mismatch')
hw=(REPO/'project/LogicCube_main/hardware_config.h').read_text(encoding='utf8')
for macro,value in [('MODULE_SDA_PIN',1),('MODULE_SCL_PIN',2),('RIGHT_MODULE_SDA_PIN',42),('RIGHT_MODULE_SCL_PIN',41),('BATTERY_ADC_PIN',8)]:
 if not re.search(rf'#define\s+{macro}\s+{value}\b',hw):errors.append('Pin contract mismatch '+macro)
for md in R.glob('*.md'):
 for target in re.findall(r'\]\(([^)]+)\)',md.read_text(encoding='utf8')):
  if target.startswith(('http:','https:','#')):continue
  target=target.split('#')[0].strip('<>')
  if not (md.parent/target).exists():errors.append(f'Broken link {md.name}: {target}')
for p in R.rglob('*'):
 if p.is_file() and p.stat().st_size>=100_000_000:errors.append('Oversized git artifact '+str(p))
results=json.loads((R/'validation/check-results.json').read_text(encoding='utf8'))
for result in results['checks']:
 if result.get('exit_code')!=0:errors.append('Check failed '+result['name'])
if results.get('latest_firmware_compiled') or results.get('device_uploaded'):errors.append('Archive must not claim new firmware/device verification')
report={'date':'2026-10-12','verified_on':args.verified_on.isoformat(),'scope':'Historical October archive and preserved source bytes; newer build/device evidence is documented separately in UPDATES_2026_11_09_KO.md.','result':'PASS' if not errors else 'FAIL','checks':checks,'source_version':snapshot['main_version'],'errors':errors,'limitations':['No new board compile/upload/device tests in the October archive scope','PCB not fabrication-ready','Historical raw user text partially encoding-damaged','See unavailable-originals.json for two missing temporary photos']}
(R/'validation/archive-verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
print(json.dumps(report,ensure_ascii=False,indent=2))
raise SystemExit(bool(errors))
