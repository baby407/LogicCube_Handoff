"""Finish the installed Arduino-ESP32 3.3.8 link recipe in an ASCII path.

Uses the complete object files from the first compile; no board upload.
"""
from pathlib import Path
import hashlib
import json
import shutil
import subprocess

workspace = Path(__file__).resolve().parents[2]
source_build = workspace / 'output/build-menu-redraw'
dest = Path('C:/Users/yjs10/.codex/visualizations/2026/09/07/01a07bad-b9d5-7810-bb62-7acf1545e7b5/logiccube-link-check')
shutil.copytree(source_build, dest)
package = Path('C:/Users/yjs10/AppData/Local/Arduino15/packages/esp32')
sdk = package / 'tools/esp32s3-libs/3.3.8'
compiler = package / 'tools/esp-x32/2601/bin/xtensa-esp32s3-elf-g++.exe'
elf = dest / 'LogicCube_main.ino.elf'
objects = sorted((dest / 'sketch').rglob('*.o')) + sorted((dest / 'libraries').rglob('*.o'))
assert len(list((dest / 'sketch').rglob('*.o'))) == 1
assert (dest / 'core/core.a').is_file()
# platform.txt recipe.c.combine.pattern, with qio + OPI PSRAM from build.options.json.
args = [
    '-Wl,--Map=' + (dest / 'LogicCube_main.ino.map').as_posix(),
    '-L' + (sdk / 'lib').as_posix(), '-L' + (sdk / 'ld').as_posix(),
    '-L' + (sdk / 'qio_opi').as_posix(), '-Wl,--wrap=esp_panic_handler',
    '@' + (sdk / 'flags/ld_flags').as_posix(),
    '@' + (sdk / 'flags/ld_scripts').as_posix(), '-Wl,--start-group',
    *[p.as_posix() for p in objects], (dest / 'core/core.a').as_posix(),
    '@' + (sdk / 'flags/ld_libs').as_posix(),
    '-Wl,--end-group', '-Wl,-EL', '-o', elf.as_posix(),
]
response = dest / 'link.rsp'
response.write_text('\n'.join('"' + a.replace('"', '\\"') + '"' for a in args), encoding='ascii')
subprocess.run([str(compiler), '@' + str(response)], cwd=dest, check=True)
esptool = package / 'tools/esptool_py/5.2.0/esptool.exe'
subprocess.run([str(esptool), '--chip', 'esp32s3', 'elf2image', '--flash-mode', 'dio',
                '--flash-freq', '80m', '--flash-size', '4MB', '--elf-sha256-offset', '0xb0',
                '-o', str(dest / 'LogicCube_main.ino.bin'), str(elf)], cwd=dest, check=True)
size_tool = compiler.with_name('xtensa-esp32s3-elf-size.exe')
sizes = subprocess.check_output([str(size_tool), '-A', str(elf)], text=True)
flash_names = {'.iram0.text', '.iram0.vectors', '.dram0.data', '.dram1.data', '.flash.text',
               '.flash.rodata', '.flash.appdesc', '.flash.init_array', '.eh_frame'}
ram_names = {'.dram0.data', '.dram0.bss', '.dram1.data', '.dram1.bss', '.noinit'}
sections = {p[0]: int(p[1]) for line in sizes.splitlines() if len(p := line.split()) == 3 and p[1].isdigit()}
flash = sum(v for k, v in sections.items() if k in flash_names)
ram = sum(v for k, v in sections.items() if k in ram_names)
assert flash <= 1310720 and ram <= 327680
report = {'result': 'PASS', 'core_version': '3.3.8', 'objects_linked': len(objects),
          'flash_bytes': flash, 'ram_bytes': ram, 'binary': str(dest / 'LogicCube_main.ino.bin'),
          'source_sha256': hashlib.sha256((workspace / 'LogicCube_main/LogicCube_main.ino').read_bytes()).hexdigest(),
          'hardware_tested': False}
(dest / 'verification.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(report))
