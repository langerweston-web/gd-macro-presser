#!/usr/bin/env node
/** Copy web/dist → arduino/PekoActuatorESP32/data/www for SD/LittleFS serving */
import { cpSync, mkdirSync, rmSync, existsSync, writeFileSync, readdirSync, unlinkSync, statSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const dist = join(root, 'dist');
const dest = join(root, '..', 'arduino', 'PekoActuatorESP32', 'data', 'www');

if (!existsSync(dist)) {
  console.error('dist/ missing — run npm run build first');
  process.exit(1);
}
rmSync(dest, { recursive: true, force: true });
mkdirSync(dest, { recursive: true });
cpSync(dist, dest, { recursive: true });

/** Drop source maps — they bloat the SD image and are not served usefully. */
function stripMaps(dir) {
  for (const name of readdirSync(dir)) {
    const p = join(dir, name);
    if (statSync(p).isDirectory()) stripMaps(p);
    else if (name.endsWith('.map')) unlinkSync(p);
  }
}
stripMaps(dest);

writeFileSync(
  join(dest, 'README.txt'),
  'Copy this www/ folder to the ESP32 SD card as /www so the device can serve the control site.\n',
);
console.log('Synced', dist, '→', dest);
