"""Build the actual firmware UI with host framebuffer primitives and run regressions."""
import argparse
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def extract_function(source, name):
    start = re.search(r'^(?:void|String) '+name+r'\(', source, re.M).start()
    pos = source.index('{', start) + 1
    depth = 1
    while depth:
        depth += (source[pos] == '{') - (source[pos] == '}')
        pos += 1
    return source[start:pos]

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--build-dir', type=Path, default=ROOT/'output/ui-redesign/host')
    p.add_argument('--compiler', default='g++')
    args = p.parse_args()
    build = args.build_dir.resolve()
    build.mkdir(parents=True, exist_ok=True)
    for header in (ROOT/'LogicCube_main').glob('*.h'):
        shutil.copy2(header, build/header.name)
    shutil.copy2(ROOT/'tests/ui_host.cpp', build/'ui_host.cpp')
    source = (ROOT/'LogicCube_main/LogicCube_main.ino').read_text(encoding='utf-8')
    (build/'text_primitives.h').write_text('\n\n'.join(extract_function(source, n) for n in ('drawText', 'fitText')), encoding='utf-8')
    executable = build/'ui_host.exe'
    subprocess.run([args.compiler, '-std=c++17', '-O2', '-Wall', '-Wextra', '-o', str(executable), str(build/'ui_host.cpp')], cwd=build, check=True)
    subprocess.run([str(executable)], cwd=build, check=True)
    from PIL import Image, ImageDraw
    output = ROOT/'output/ui-redesign'
    for ppm in build.glob('*.ppm'):
        Image.open(ppm).save(output/(ppm.stem+'.png'))
    sheet = Image.new('RGB', (1008, 752), '#e9e6df')
    draw = ImageDraw.Draw(sheet)
    for i, (name, title) in enumerate([('home','01 HOME'),('wifi','02 WI-FI'),('ble','03 BLE'),('usb','04 USB HID')]):
        x=16+(i%2)*496; y=16+(i//2)*368
        draw.text((x,y), title, fill='#14191e')
        sheet.paste(Image.open(output/(name+'.png')), (x,y+24))
    draw.text((16,738), 'Firmware renderer / 480 x 320 each / scan data are fixtures / hardware not tested', fill='#14191e')
    sheet.save(output/'ui-contact-sheet.png')
    print('Saved actual-renderer previews to', output)

if __name__ == '__main__': main()
