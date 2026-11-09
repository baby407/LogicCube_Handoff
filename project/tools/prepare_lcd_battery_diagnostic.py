"""Copy the existing ILI9488 driver verbatim for an isolated power diagnostic."""
from pathlib import Path
import hashlib, json, re, shutil

root = Path(__file__).resolve().parents[1]
source_path = root / 'LogicCube_main/LogicCube_main.ino'
source = source_path.read_text(encoding='utf8')
out = root / 'ESP32_LCD_Battery_Diagnostic'
names = ['spiWrite', 'spiWriteBuffer', 'writeCommand', 'writeData', 'writeData16',
         'lcdReset', 'ili9488Init', 'setAddressWindow', 'rgb565To888',
         'fillRect', 'fillScreen', 'drawChar']
functions = []
for name in names:
    match = re.search(r'^void\s+' + name + r'\s*\(', source, re.M)
    if not match:
        raise ValueError('Missing existing LCD driver function: ' + name)
    start = match.start()
    brace = source.index('{', match.end())
    depth, end = 1, brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    functions.append(source[start:end])
out.mkdir(exist_ok=True)
(out / 'lcd_driver.h').write_text(
    '#pragma once\n// Copied verbatim from the current LogicCube LCD driver.\n\n' +
    '\n\n'.join(functions) + '\n', encoding='utf8')
shutil.copy2(root/'LogicCube_main/font5x7.h', out/'font5x7.h')
(out/'driver-provenance.json').write_text(json.dumps({
    'source': 'LogicCube_main/LogicCube_main.ino',
    'source_sha256': hashlib.sha256(source_path.read_bytes()).hexdigest(),
    'copied_functions': names,
    'initial_spi_hz': 8000000, 'manual_retry_spi_hz': [1000000, 8000000],
    'scope': 'temporary LCD-only diagnostic, no claim of isolating electrical cause without measurements',
    'main_firmware_modified': False, 'board_uploaded': False
}, ensure_ascii=False, indent=2) + '\n', encoding='utf8')
print(out)
