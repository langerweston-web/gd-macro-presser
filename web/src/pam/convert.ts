/** Browser-side macro → PAM2 converter (.xd / .gdr.json / .pam). */

export type PamEvent = {
  frame: number;
  down: boolean;
  button: number; // 1 jump, 2 left, 3 right (xdBot)
  player2: boolean;
  channel: number; // 0..2 or 0xFF
};

export type PamMacro = { fps: number; events: PamEvent[] };

function packFlags(ev: PamEvent): number {
  let flags = 0;
  if (ev.down) flags |= 0x01;
  if (ev.player2) flags |= 0x02;
  let btn = 0;
  if (ev.button === 2) btn = 1; // left
  else if (ev.button === 3) btn = 2; // right
  // jump = 0
  flags |= (btn & 0x03) << 2;
  return flags;
}

export function encodePam2(macro: PamMacro): Uint8Array {
  const out = new Uint8Array(12 + macro.events.length * 6);
  out[0] = 0x50; out[1] = 0x41; out[2] = 0x4d; out[3] = 0x32; // PAM2
  new DataView(out.buffer).setFloat32(4, macro.fps, true);
  new DataView(out.buffer).setUint32(8, macro.events.length, true);
  let off = 12;
  for (const ev of macro.events) {
    new DataView(out.buffer).setUint32(off, ev.frame >>> 0, true);
    out[off + 4] = packFlags(ev);
    out[off + 5] = ev.channel & 0xff;
    off += 6;
  }
  return out;
}

export function parseXd(text: string): PamMacro {
  const lines = text.split(/\r?\n/).map((l) => l.trim()).filter(Boolean);
  if (!lines.length) throw new Error('Empty .xd file');
  let start = 0;
  let fps = 240;
  if (!lines[0].includes('|')) {
    fps = parseFloat(lines[0]);
    if (!Number.isFinite(fps)) throw new Error('Bad FPS in .xd');
    start = 1;
  }
  const events: PamEvent[] = [];
  for (let i = start; i < lines.length; i++) {
    const p = lines[i].split('|');
    if (p.length < 4) continue;
    const frame = parseInt(p[0], 10);
    if (!Number.isFinite(frame)) continue;
    const down = p[1] === '1';
    let button = parseInt(p[2], 10);
    if (![1, 2, 3].includes(button)) button = 1;
    const player2 = p[3] !== '1';
    events.push({ frame, down, button, player2, channel: 0xff });
  }
  return { fps, events };
}

export function parseGdrJson(text: string): PamMacro {
  const data = JSON.parse(text);
  const fps = Number(data.framerate ?? data.fps ?? 240);
  const events: PamEvent[] = [];
  const inputs = data.inputs ?? data.actions ?? [];
  for (const item of inputs) {
    const frame = Number(item.frame ?? 0);
    const down = Boolean(item.down ?? item.hold ?? false);
    let button = Number(item.btn ?? item.button ?? 1);
    if (![1, 2, 3].includes(button)) button = 1;
    const player2 = Boolean(item['2p'] ?? item.player2 ?? false);
    let channel = Number(item.channel ?? 0xff);
    if (channel < 0 || channel > 2) channel = 0xff;
    events.push({ frame, down, button, player2, channel });
  }
  return { fps, events };
}

export function parsePam(raw: Uint8Array): PamMacro {
  if (raw.length < 12) throw new Error('PAM too small');
  const magic = String.fromCharCode(raw[0], raw[1], raw[2], raw[3]);
  const dv = new DataView(raw.buffer, raw.byteOffset, raw.byteLength);
  const fps = dv.getFloat32(4, true);
  const count = dv.getUint32(8, true);
  const pam2 = magic === 'PAM2';
  const pam1 = magic === 'PAM1';
  if (!pam1 && !pam2) throw new Error('Not a PAM file');
  const evSize = pam2 ? 6 : 5;
  const events: PamEvent[] = [];
  for (let i = 0; i < count; i++) {
    const off = 12 + i * evSize;
    if (off + evSize > raw.length) break;
    const frame = dv.getUint32(off, true);
    const flags = raw[off + 4];
    const channel = pam2 ? raw[off + 5] : 0xff;
    const down = (flags & 1) !== 0;
    const player2 = (flags & 2) !== 0;
    const btnBits = (flags >> 2) & 3;
    const button = btnBits === 1 ? 2 : btnBits === 2 ? 3 : 1;
    events.push({ frame, down, button, player2, channel });
  }
  return { fps, events };
}

export async function fileToPam(file: File): Promise<{ name: string; bytes: Uint8Array; macro: PamMacro }> {
  const lower = file.name.toLowerCase();
  const stem = file.name.replace(/\.[^.]+$/, '').slice(0, 20);
  if (lower.endsWith('.pam')) {
    const buf = new Uint8Array(await file.arrayBuffer());
    const macro = parsePam(buf);
    return { name: `${stem}.pam`, bytes: encodePam2(macro), macro };
  }
  const text = await file.text();
  let macro: PamMacro;
  if (lower.endsWith('.xd')) macro = parseXd(text);
  else if (lower.endsWith('.json') || lower.endsWith('.gdr.json') || lower.includes('.gdr'))
    macro = parseGdrJson(text);
  else throw new Error('Use .xd, .gdr.json, or .pam');
  return { name: `${stem}.pam`, bytes: encodePam2(macro), macro };
}
