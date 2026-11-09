"""Host checks for actual BLE transfer code and firmware screen rendering."""
import importlib.util
import argparse
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--sketch-dir', type=Path, default=ROOT / 'LogicCube_main')
args = parser.parse_args()
SKETCH = args.sketch_dir.resolve()
DEMO = SKETCH.name == 'LogicCube_main_Demo'
BUILD = Path.home() / '.codex/tmp' / ('logiccube-ble-host-' + SKETCH.name)
OUTPUT = ROOT / ('output/demo-ble' if DEMO else 'output/ble-module')
BUILD.mkdir(parents=True, exist_ok=True)
OUTPUT.mkdir(parents=True, exist_ok=True)
for header in SKETCH.glob('*.h'):
    shutil.copy2(header, BUILD / header.name)
compiler = shutil.which('g++') or r'C:\mingw64\bin\g++.exe'
def run(source, name):
    exe = BUILD / (name + '.exe')
    flags = ['-DLOGICCUBE_DEMO_TEST'] if DEMO else []
    subprocess.run([compiler, '-std=c++17', '-O2', *flags, '-o', str(exe), str(source), '-I', str(BUILD)], check=True)
    subprocess.run([str(exe)], cwd=BUILD, check=True)

spec = importlib.util.spec_from_file_location('ui_runner', ROOT / 'tools/test_ui.py')
ui = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ui)
source = (SKETCH / (SKETCH.name + '.ino')).read_text(encoding='utf-8')
def extract_bool(name):
    start = source.index('bool ' + name + '(')
    pos = source.index('{', start) + 1
    depth = 1
    while depth:
        depth += (source[pos] == '{') - (source[pos] == '}')
        pos += 1
    return source[start:pos]
(BUILD / 'module_probe_functions.h').write_text('\n\n'.join(extract_bool(n) for n in ('readModulePacket', 'detectKnownModule')), encoding='utf-8')
shutil.copy2(ROOT / 'tests/ble_module_transport_host.cpp', BUILD / 'ble_module_transport_host.cpp')
run(BUILD / 'ble_module_transport_host.cpp', 'ble-transport')
(BUILD / 'text_primitives.h').write_text('\n\n'.join(ui.extract_function(source, n) for n in ('drawText', 'fitText')), encoding='utf-8')
prefix = (ROOT / 'tests/ble_ui_backend.cpp').read_text(encoding='utf-8')
prefix = prefix.replace('#include "ui_screens.h"', 'void runC5NetworkMenuAction(int);\n#include "ui_screens.h"')
prefix = re.sub(r'#define FIRMWARE_VER "[^"]*"', re.search(r'#define FIRMWARE_VER "[^"]*"', source).group(0), prefix)
extra = r'''
bool requestIRRecording() { return true; }
bool requestIRReplay() { return true; }
bool eraseIRRecording() { return true; }
bool requestWiFiModuleBlink() { return true; }
bool executeCryptoLab() { return true; }
void runC5NetworkMenuAction(int) {}
void selectModulePort(uint8_t port) { selectedModulePort=port; moduleView=moduleSlots[port]; }
int bleModuleOpens=0;
bool bleStartRequested=false;
void openBLEModuleResults(bool start) {
  ++bleModuleOpens; bleStartRequested=start; bleScanFromModule=true;
  bleResultsPort=selectedModulePort; bleScanReturnScreen=SCREEN_MODULE_SCAN;
  goToScreen(SCREEN_BLE_SCAN);
}
int main() {
  moduleSlots[0].connected=true; moduleSlots[0].kind=MODULE_BLE;
  moduleSlots[0].version=1; moduleSlots[0].address=BLE_MODULE_ADDRESS;
  moduleSlots[0].flags=LogicCubeBLE::Ready;
  selectModulePort(0); refreshHomeEntries(); fresh(SCREEN_MAIN_MENU); save("ble-module-home");
  assert(homeEntryTitle(0)=="BLE Module");
  assert(moduleOnlineBadge()==String("BLE ONLINE"));
  fresh(SCREEN_MODULE_SCAN); save("ble-module-tools"); parity("BLE module tools");
  press('D'); press('O'); assert(bleModuleOpens==1 && !bleStartRequested);
  assert(currentScreen==SCREEN_BLE_SCAN); press('L'); assert(currentScreen==SCREEN_MODULE_SCAN);
  press('U'); press('O'); assert(bleModuleOpens==2 && bleStartRequested && bleCalls==0);
  for (auto stage : {SCAN_IDLE,SCAN_RUNNING,SCAN_READY,SCAN_FAILED}) {
    fixture(bleScan,false); bleScan.stage=stage;
    if(stage!=SCAN_READY) bleScan.count=0;
    ++bleScan.revision; fresh(SCREEN_BLE_SCAN); parity("BLE module scan stage");
  }
  fixture(bleScan,false); fresh(SCREEN_BLE_SCAN); save("ble-module-results");
  press('R'); assert(currentScreen==SCREEN_BLE_DETAIL); press('L');
  press('L'); assert(currentScreen==SCREEN_MODULE_SCAN);
  moduleSlots[0].connected=false; moduleView=ModuleView();
  fresh(SCREEN_MODULE_SCAN); save("ble-module-disconnected");
#ifdef LOGICCUBE_DEMO_TEST
  for (uint8_t port=0; port<2; ++port) {
    moduleSlots[port].connected=true; moduleSlots[port].kind=MODULE_WIFI;
    moduleSlots[port].version=1; selectModulePort(port);
    assert(isLegacyWiFiDemo(moduleView) && hasWiFiToolsMenu(moduleView));
    fresh(SCREEN_MODULE_SCAN); press('O');
    assert(currentScreen==SCREEN_C5_WIFI_TOOLS && moduleView.version==1);
    wifiToolIndex=5; press('O'); assert(currentScreen==SCREEN_C5_NETWORK);
    wifiAPKnown=true; wifiAPBand=LogicCubeWiFi::Band5G; wifiAPState=LogicCubeWiFi::APFailed;
    fresh(SCREEN_C5_WIFI_TOOLS); save(port==0 ? "demo-legacy-left" : "demo-legacy-right");
    moduleSlots[port].version=LogicCubeWiFi::NetworkVersion; selectModulePort(port);
    assert(!isLegacyWiFiDemo(moduleView) && hasWiFiToolsMenu(moduleView));
  }
  std::cout << "PASS: demo legacy WiFi tools on both ports, unchanged v1 identity, network menu route, C5 capability distinction\n";
#endif
  std::cout << "PASS: BLE module card, tools, start/view routing, back navigation, renderer bounds/parity\n";
}
'''
renderer = BUILD / 'ble_renderer.cpp'
renderer.write_text(prefix + extra, encoding='utf-8')
run(renderer, 'ble-renderer')
from PIL import Image
for ppm in [*BUILD.glob('ble-module-*.ppm'), *BUILD.glob('demo-*.ppm')]:
    Image.open(ppm).save(OUTPUT / (ppm.stem + '.png'))
(OUTPUT / 'host-verification.json').write_text(json.dumps({
    'transport': 'PASS', 'renderer': 'PASS',
    'sketch': str(SKETCH), 'demo_legacy_wifi_ui': 'PASS' if DEMO else 'not applicable',
    'scope': 'Host peer model and real firmware renderer; physical C3/S3 I2C and BLE radio not tested.'
}, indent=2) + '\n', encoding='utf-8')
