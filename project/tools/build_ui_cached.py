"""Local ESP32 verification using an unchanged, previously built Arduino core/library cache.

Recompiles all sketch code/headers, then runs the installed official link/image recipes.
This is NOT a clean build or an upload. The cache must match the original FQBN/core.
Use Arduino IDE for a normal full build on other machines.
"""
import argparse
import hashlib
import json
import shutil
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def main():
    started = time.monotonic()
    p = argparse.ArgumentParser()
    p.add_argument('--cache', type=Path, required=True)
    p.add_argument('--build-dir', type=Path, required=True)
    p.add_argument('--compile-db', type=Path, required=True)
    args = p.parse_args()
    dest = args.build_dir.resolve()
    assert str(dest).isascii(), 'Use an ASCII output path for the Windows ESP linker'
    assert dest != args.cache.resolve()
    if not dest.exists(): shutil.copytree(args.cache, dest)
    options = json.loads((args.cache/'build.options.json').read_text(encoding='utf-8'))
    assert '3.3.8' in options['hardwareFolders'] and 'PSRAM=opi' in options['fqbn']
    assert 'USBMode=hwcdc' in options['fqbn'] and 'PartitionScheme=default' in options['fqbn']
    command = next(c for c in json.loads(args.compile_db.read_text(encoding='utf-8')) if c['file'].endswith('LogicCube_main.ino.cpp'))
    compile_args = command['arguments'][:]
    original_build = Path(command['file']).parent.parent
    for i,a in enumerate(compile_args):
        a = a.replace(str(original_build), str(dest))
        if a.startswith('-I') and a.endswith('LogicCube_main'):
            a = '-I' + str(dest/'sketch')
        compile_args[i] = a
    compiler = Path(compile_args[0]).with_suffix('.exe')
    compile_args[0] = str(compiler)
    compile_args.remove('-w')
    compile_args += ['-Wall', '-Wextra']
    for source in (ROOT/'LogicCube_main').glob('*'):
        if source.suffix == '.h': shutil.copy2(source, dest/'sketch'/source.name)
    shutil.copy2(ROOT/'LogicCube_main/LogicCube_main.ino', dest/'sketch/LogicCube_main.ino.cpp')
    print('Recompiling the new firmware translation unit', flush=True)
    subprocess.run(compile_args, cwd=dest, check=True)
    package = compiler.parents[4]
    sdk = package/'tools/esp32s3-libs/3.3.8'
    assert (sdk/'flags/ld_flags').is_file()
    objects = sorted((dest/'sketch').glob('*.o')) + sorted((dest/'libraries').rglob('*.o'))
    assert len(list((dest/'sketch').glob('*.o'))) == 1
    elf = dest/'LogicCube_main.ino.elf'
    link_args = ['-Wl,--Map='+(dest/'LogicCube_main.ino.map').as_posix(),
        '-L'+(sdk/'lib').as_posix(), '-L'+(sdk/'ld').as_posix(), '-L'+(sdk/'qio_opi').as_posix(),
        '-Wl,--wrap=esp_panic_handler', '@'+(sdk/'flags/ld_flags').as_posix(),
        '@'+(sdk/'flags/ld_scripts').as_posix(), '-Wl,--start-group',
        *[o.as_posix() for o in objects], (dest/'core/core.a').as_posix(),
        '@'+(sdk/'flags/ld_libs').as_posix(), '-Wl,--end-group', '-Wl,-EL', '-o', elf.as_posix()]
    rsp = dest/'ui-link.rsp'
    rsp.write_text('\n'.join('"'+a.replace('"','\\"')+'"' for a in link_args), encoding='ascii')
    subprocess.run([str(compiler),'@'+str(rsp)], cwd=dest, check=True)
    binary = dest/'LogicCube_main.ino.bin'
    subprocess.run([str(package/'tools/esptool_py/5.2.0/esptool.exe'), '--chip','esp32s3','elf2image',
        '--flash-mode','dio','--flash-freq','80m','--flash-size','4MB','--elf-sha256-offset','0xb0',
        '-o',str(binary),str(elf)], cwd=dest, check=True)
    sizes = subprocess.check_output([str(compiler.with_name('xtensa-esp32s3-elf-size.exe')), '-A', str(elf)], text=True)
    sections = {f[0]:int(f[1]) for line in sizes.splitlines() if len(f:=line.split())==3 and f[1].isdigit()}
    flash_names = {'.iram0.text','.iram0.vectors','.dram0.data','.dram1.data','.flash.text','.flash.rodata','.flash.appdesc','.flash.init_array','.eh_frame'}
    ram_names = {'.dram0.data','.dram0.bss','.dram1.data','.dram1.bss','.noinit'}
    flash=sum(v for k,v in sections.items() if k in flash_names)
    ram=sum(v for k,v in sections.items() if k in ram_names)
    assert flash<=1310720 and ram<=327680
    report={'result':'PASS','method':'fresh sketch compile + cached unchanged core/libraries + official link/image recipes',
        'fqbn':options['fqbn'],'core_version':'3.3.8','flash_bytes':flash,'flash_limit':1310720,'ram_bytes':ram,
        'hardware_tested':False,'uploaded':False,'elapsed_seconds':round(time.monotonic()-started,1),
        'arduino_cli_preprocess':'stopped during redundant library dependency discovery; explicit forward declarations supplied',
        'sources':{s.name:hashlib.sha256(s.read_bytes()).hexdigest() for s in sorted((ROOT/'LogicCube_main').glob('*')) if s.suffix in ('.ino','.h')}}
    output=ROOT/'output/ui-redesign'
    (output/'build-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    shutil.copy2(binary,output/binary.name)
    print(json.dumps(report),flush=True)

if __name__=='__main__': main()
