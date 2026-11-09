// Run with Node.js and the sharp package available on NODE_PATH.
const path = require('node:path');
const fs = require('node:fs/promises');
const sharp = require('sharp');
const root = path.resolve(__dirname, '..');
async function main() {
  const name = 'ble-module-pogo-schematic';
  const png = path.join(root, 'design', name + '.png');
  await sharp(path.join(root, 'design', name + '.svg')).png().toFile(png);
  const archive = path.join(root, 'LogicCube_Handoff/project/design');
  try { await fs.access(archive); }
  catch { console.log('Rendered BLE module wiring diagram.'); return; }
  await fs.copyFile(png, path.join(archive, name + '.png'));
  console.log('Rendered and archived BLE module wiring diagram.');
}
main().catch(error => { console.error(error); process.exitCode = 1; });
