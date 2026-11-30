import './style.css';
import { http, isSecureContextBlocked, suggestLocalUrl } from './api/http';
import { ble, bleSupported } from './api/ble';
import { fileToPam } from './pam/convert';
import type { ConnMode, DeviceStatus } from './api/types';

const app = document.querySelector<HTMLDivElement>('#app')!;

let mode: ConnMode = 'none';
let status: DeviceStatus | null = null;
let selectedMacro = '';
let ws: WebSocket | null = null;
let toastTimer = 0;

const state = {
  host: localStorage.getItem('peko-host') || 'pekopresser.local',
  latency: Number(localStorage.getItem('peko-lat') || '0'),
};

function toast(msg: string, err = false) {
  let el = document.querySelector('.toast');
  if (!el) {
    el = document.createElement('div');
    el.className = 'toast';
    document.body.appendChild(el);
  }
  el.textContent = msg;
  el.classList.toggle('err', err);
  clearTimeout(toastTimer);
  toastTimer = window.setTimeout(() => el?.remove(), 3200);
}

function pill(): string {
  const on = mode !== 'none';
  const ver = status?.version ? ` · FW ${status.version}` : '';
  const label =
    mode === 'wifi'
      ? `Wi-Fi connected${ver}`
      : mode === 'ble'
        ? `Bluetooth connected${ver}`
        : 'Not connected';
  return `<div class="pill"><span class="dot ${on ? 'on' : ''}"></span>${label}</div>`;
}

function mixedBanner(): string {
  if (!isSecureContextBlocked()) return '';
  const local = suggestLocalUrl(state.host);
  return `<div class="banner">
    You’re on the secure website. Wi-Fi control can’t reach your ESP32 from here (browser rule).
    <br><b>Easy fix:</b> open the same app on the device —
    <a href="${local}" target="_blank" rel="noopener">${local}</a>
    — or use <b>Bluetooth</b> below (Chrome/Edge/Android).
  </div>`;
}

function render() {
  const s = status;
  const files = s?.files ?? [];
  app.innerHTML = `
    <header class="hero">
      <div>
        <div class="brand">Peko <span>Presser</span></div>
        <div class="tag">Control your Geometry Dash presser — phone or computer</div>
      </div>
      ${pill()}
    </header>

    ${mixedBanner()}

    <div class="grid two">
      <section class="card">
        <h2>Connect</h2>
        <label>Device address</label>
        <input id="host" type="text" value="${state.host}" placeholder="pekopresser.local or 192.168.x.x" />
        <div class="row" style="margin-top:10px">
          <button id="btn-wifi" class="good" ${isSecureContextBlocked() ? 'disabled' : ''}>Connect Wi-Fi</button>
          <button id="btn-ble" class="secondary" ${bleSupported() ? '' : 'disabled'}>Connect Bluetooth</button>
          <button id="btn-disc" class="secondary">Disconnect</button>
        </div>
        <p class="hint">
          Wi-Fi works best when you open this page from the device itself (http://pekopresser.local).
          Bluetooth works from this GitHub website in Chrome, Edge, or Android — not on iPhone Safari.
          On iPhone, use Wi-Fi via the device page.
        </p>
      </section>

      <section class="card">
        <h2>Live status</h2>
        <div class="stats">
          <div class="stat"><b>${s?.attempts ?? '—'}</b><span>Attempts</span></div>
          <div class="stat"><b>${s?.best ?? '—'}%</b><span>Best</span></div>
          <div class="stat"><b>${s?.playing ? (s.paused ? 'PAUSE' : 'PLAY') : 'IDLE'}</b><span>State</span></div>
        </div>
        <p class="hint" style="margin-top:10px">
          Macro: <b>${s?.macro || '—'}</b><br>
          IP: <b>${s?.ip || '—'}</b> · Sync: <b>${['Wi-Fi', 'Light', 'Both'][s?.syncMode ?? 2] ?? '—'}</b><br>
          Presses: <b>${(s?.presses ?? [0, 0, 0]).join(' / ')}</b>
          ${typeof s?.lateCount === 'number' ? `<br>Late SchedPress: <b>${s.lateCount}</b>` : ''}
        </p>
      </section>
    </div>

    <div class="grid two" style="margin-top:12px">
      <section class="card">
        <h2>Playback</h2>
        <div class="row">
          <button id="btn-start" class="good">Start</button>
          <button id="btn-arm" class="warn">Arm</button>
          <button id="btn-stop" class="bad">Stop</button>
        </div>
        <div class="row" style="margin-top:8px">
          <button id="btn-pause" class="secondary">Pause</button>
          <button id="btn-resume" class="secondary">Resume</button>
        </div>
        <label>Wireless latency offset (ms) <b id="latv">${state.latency}</b></label>
        <input id="latency" type="range" min="-100" max="200" value="${state.latency}" />
        <p class="hint">Sent with Bluetooth START, and saved to the device over Wi-Fi.</p>
      </section>

      <section class="card">
        <h2>Macros on SD</h2>
        <label>Upload .xd / .gdr.json / .pam (converts in your browser)</label>
        <input id="file" type="file" accept=".xd,.json,.pam,.gdr.json" />
        <ul class="macro-list" id="macros">
          ${
            files.length
              ? files
                  .map(
                    (f) => `<li class="${f === selectedMacro ? 'active' : ''}">
              <span class="name">${f}</span>
              <span class="actions">
                <button data-load="${f}" class="secondary">Load</button>
                <button data-del="${f}" class="bad">Delete</button>
              </span>
            </li>`,
                  )
                  .join('')
              : '<li><span class="name">No macros yet — upload one</span></li>'
          }
        </ul>
      </section>
    </div>

    <div class="grid two" style="margin-top:12px">
      <section class="card">
        <h2>Practice & sync</h2>
        <label>Start % <b id="ps">${s?.pracStart ?? 0}</b></label>
        <input id="pracStart" type="range" min="0" max="99" value="${s?.pracStart ?? 0}" />
        <label>End % <b id="pe">${s?.pracEnd ?? 100}</b></label>
        <input id="pracEnd" type="range" min="1" max="100" value="${s?.pracEnd ?? 100}" />
        <label>Slow-mo × <b id="sm">${(s?.slowMo ?? 1).toFixed(2)}</b></label>
        <input id="slow" type="range" min="10" max="200" value="${Math.round((s?.slowMo ?? 1) * 100)}" />
        <label>Sync mode</label>
        <select id="syncMode">
          <option value="0" ${(s?.syncMode ?? 2) === 0 ? 'selected' : ''}>Wireless (UDP/BLE)</option>
          <option value="1" ${(s?.syncMode ?? 2) === 1 ? 'selected' : ''}>Light sensor only</option>
          <option value="2" ${(s?.syncMode ?? 2) === 2 ? 'selected' : ''}>Both</option>
        </select>
        <label><input id="opt" type="checkbox" ${(s?.optical ?? true) ? 'checked' : ''}/> Optical flash sensor</label>
        <button id="btn-save" style="margin-top:12px;width:100%">Save settings to device</button>
      </section>

      <section class="card">
        <h2>Timing (frame-perfect aims)</h2>
        <p class="hint">
          Solenoids still jitter a few ms (~±1 frame at 240 FPS). Software aims for µs-accurate fire times;
          calibrate lead times so the <i>physical</i> press lands on the target frame.
        </p>
        <label><input id="precise" type="checkbox" ${s?.preciseSched !== false ? 'checked' : ''}/> Precise FreeRTOS schedule</label>
        <label><input id="kickHold" type="checkbox" ${s?.kickHold !== false ? 'checked' : ''}/> Kick-and-hold PWM</label>
        <label>Kick (ms) <b id="kmv">${s?.kickMs ?? 8}</b></label>
        <input id="kickMs" type="range" min="0" max="40" value="${s?.kickMs ?? 8}" />
        <label>Hold duty (0–255) <b id="hdv">${s?.holdDuty ?? 140}</b></label>
        <input id="holdDuty" type="range" min="40" max="255" value="${s?.holdDuty ?? 140}" />
        <label>Release lead (µs) <b id="rlv">${s?.releaseLeadUs ?? 0}</b></label>
        <input id="releaseLeadUs" type="range" min="0" max="20000" step="100" value="${s?.releaseLeadUs ?? 0}" />
        <label>Fixed timing buffer (ms) <b id="fbv">${s?.fixedBufferMs ?? 10}</b></label>
        <input id="fixedBuffer" type="range" min="0" max="50" step="1" value="${s?.fixedBufferMs ?? 10}" />
        <p class="hint">Default 10 ms — mod sends each live press early; device fires at target−lead. 0 = off. Match the Geode <code>fixed-buffer-ms</code> setting.</p>
        <h3 style="margin-top:14px">Quiet mode (soft landing)</h3>
        <p class="hint">Kick → PWM hold @ 25 kHz → soft duty → ramp on release. Adds latency — recalibrate after enabling. Default OFF.</p>
        <div class="row">
          ${[0, 1, 2]
            .map(
              (ch) =>
                `<label><input id="quiet${ch}" type="checkbox" ${(s?.quietEn?.[ch] ?? 0) ? 'checked' : ''}/> Quiet CH${ch}</label>`,
            )
            .join('')}
        </div>
        <label>Quiet kick (ms) <b id="qkv">${s?.quietKickMs ?? 6}</b></label>
        <input id="quietKick" type="range" min="0" max="40" value="${s?.quietKickMs ?? 6}" />
        <label>Quiet hold (%) <b id="qhv">${s?.quietHoldPct ?? 45}</b></label>
        <input id="quietHold" type="range" min="10" max="100" value="${s?.quietHoldPct ?? 45}" />
        <label>Release ramp (ms) <b id="qrv">${s?.quietRampMs ?? 5}</b></label>
        <input id="quietRamp" type="range" min="0" max="40" value="${s?.quietRampMs ?? 5}" />
        <div class="map-grid" style="margin-top:10px">
          ${[0, 1, 2]
            .map((ch) => {
              const us = s?.leadUs?.[ch] ?? (s?.latency?.[ch] ?? 40) * 1000;
              return `<div>
              <label>CH${ch} lead (µs) <b id="luv${ch}">${us}</b></label>
              <input id="lead${ch}" type="range" min="0" max="120000" step="500" value="${us}" />
            </div>`;
            })
            .join('')}
        </div>
        <div class="row" style="margin-top:10px">
          <button id="btn-calib0" class="secondary">Calib CH0</button>
          <button id="btn-calib1" class="secondary">Calib CH1</button>
          <button id="btn-calib2" class="secondary">Calib CH2</button>
        </div>
        <label>Calib mode</label>
        <select id="calibMode">
          <option value="optical">Optical sensor</option>
          <option value="echo">Mod input-echo (UDP)</option>
        </select>
        <p class="hint" style="margin-top:8px">
          ${
            s?.calib?.ok
              ? `Last calib CH${s.calib.ch}: mean ${(s.calib.meanUs / 1000).toFixed(1)} ms ± ${(s.calib.stdUs / 1000).toFixed(2)} ms (${s.calib.n} samples, ${s.calib.mode})`
              : s?.calib?.active
                ? 'Calibration running…'
                : 'No calib results yet.'
          }
          ${s?.clockSynced ? `<br>Clock synced · RTT ~${((s.clockRttUs ?? 0) / 1000).toFixed(2)} ms` : '<br>Clock not synced yet (mod TimeSync).'}
          ${typeof s?.schedEvents === 'number' ? `<br>Schedule events loaded: ${s.schedEvents}` : ''}
        </p>
      </section>

      <section class="card">
        <h2>Key map (3 channels)</h2>
        <label>Preset</label>
        <select id="preset">
          <option value="0" ${(s?.preset ?? 0) === 0 ? 'selected' : ''}>Platformer L / R / Jump</option>
          <option value="1" ${(s?.preset ?? 0) === 1 ? 'selected' : ''}>2-player jumps</option>
        </select>
        <div class="map-grid" style="margin-top:10px">
          ${[0, 1, 2]
            .map(
              (ch) => `<div>
            <label>CH${ch} test</label>
            <button data-test="${ch}" class="secondary" style="width:100%">Tap</button>
          </div>`,
            )
            .join('')}
        </div>
        <h2 style="margin-top:16px">Wi-Fi setup</h2>
        <label>Home Wi-Fi name (SSID)</label>
        <input id="ssid" type="text" placeholder="MyWifi" />
        <label>Password</label>
        <input id="wpass" type="password" placeholder="••••••••" />
        <button id="btn-wifi-save" class="secondary" style="margin-top:10px;width:100%">Save Wi-Fi to SD & reboot join</button>
        <p class="hint">Writes /wifi.cfg on the device. Use this from the local device page.</p>
      </section>
    </div>

    <footer>
      Installable app: use browser “Add to Home Screen” / “Install”. ·
      Same site is also served by your ESP32 over Wi-Fi.
    </footer>
  `;

  wire();
}

function val(id: string) {
  return (document.getElementById(id) as HTMLInputElement | HTMLSelectElement).value;
}

function wire() {
  document.getElementById('host')?.addEventListener('change', (e) => {
    state.host = (e.target as HTMLInputElement).value.trim();
    localStorage.setItem('peko-host', state.host);
  });
  document.getElementById('latency')?.addEventListener('input', (e) => {
    state.latency = Number((e.target as HTMLInputElement).value);
    localStorage.setItem('peko-lat', String(state.latency));
    const el = document.getElementById('latv');
    if (el) el.textContent = String(state.latency);
  });
  const bindRange = (id: string, label: string, fmt: (n: number) => string) => {
    document.getElementById(id)?.addEventListener('input', (e) => {
      const n = Number((e.target as HTMLInputElement).value);
      const el = document.getElementById(label);
      if (el) el.textContent = fmt(n);
    });
  };
  bindRange('pracStart', 'ps', (n) => String(n));
  bindRange('pracEnd', 'pe', (n) => String(n));
  bindRange('slow', 'sm', (n) => (n / 100).toFixed(2));
  bindRange('kickMs', 'kmv', (n) => String(n));
  bindRange('holdDuty', 'hdv', (n) => String(n));
  bindRange('releaseLeadUs', 'rlv', (n) => String(n));
  bindRange('fixedBuffer', 'fbv', (n) => String(n));
  bindRange('quietKick', 'qkv', (n) => String(n));
  bindRange('quietHold', 'qhv', (n) => String(n));
  bindRange('quietRamp', 'qrv', (n) => String(n));
  for (const ch of [0, 1, 2]) {
    bindRange(`lead${ch}`, `luv${ch}`, (n) => String(n));
    document.getElementById(`btn-calib${ch}`)?.addEventListener('click', () => runCalib(ch));
  }

  document.getElementById('btn-wifi')?.addEventListener('click', connectWifi);
  document.getElementById('btn-ble')?.addEventListener('click', connectBle);
  document.getElementById('btn-disc')?.addEventListener('click', disconnect);
  document.getElementById('btn-start')?.addEventListener('click', () => runPlay('start'));
  document.getElementById('btn-arm')?.addEventListener('click', () => runPlay('arm'));
  document.getElementById('btn-stop')?.addEventListener('click', () => runPlay('stop'));
  document.getElementById('btn-pause')?.addEventListener('click', () => runPlay('pause'));
  document.getElementById('btn-resume')?.addEventListener('click', () => runPlay('resume'));
  document.getElementById('btn-save')?.addEventListener('click', saveSettings);
  document.getElementById('btn-wifi-save')?.addEventListener('click', saveWifi);
  document.getElementById('file')?.addEventListener('change', onUpload);

  app.querySelectorAll('[data-load]').forEach((b) =>
    b.addEventListener('click', () => loadMacro((b as HTMLElement).dataset.load!)),
  );
  app.querySelectorAll('[data-del]').forEach((b) =>
    b.addEventListener('click', () => deleteMacro((b as HTMLElement).dataset.del!)),
  );
  app.querySelectorAll('[data-test]').forEach((b) =>
    b.addEventListener('click', () => testCh(Number((b as HTMLElement).dataset.test))),
  );
}

async function connectWifi() {
  try {
    if (isSecureContextBlocked()) {
      toast('Open the device page over http:// for Wi-Fi', true);
      return;
    }
    http.setHost(state.host);
    status = await http.status();
    mode = 'wifi';
    selectedMacro = status.macro || '';
    startWs();
    toast('Wi-Fi connected');
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Wi-Fi failed', true);
  }
}

async function connectBle() {
  try {
    await ble.connect();
    mode = 'ble';
    status = { ...(await ble.fakeStatus()), attempts: status?.attempts ?? 0 } as DeviceStatus;
    toast('Bluetooth connected');
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Bluetooth failed', true);
  }
}

function disconnect() {
  ws?.close();
  ws = null;
  void ble.disconnect();
  mode = 'none';
  toast('Disconnected');
  render();
}

function startWs() {
  ws?.close();
  try {
    ws = http.openSocket(
      (s) => {
        status = s;
        // soft update stats without full re-render thrash
        const play = document.querySelector('.stat:nth-child(3) b');
        if (play) play.textContent = s.playing ? (s.paused ? 'PAUSE' : 'PLAY') : 'IDLE';
      },
      () => {
        /* fall back to poll */
      },
    );
  } catch {
    /* ignore */
  }
  window.setInterval(async () => {
    if (mode !== 'wifi') return;
    try {
      status = await http.status();
    } catch {
      /* keep last */
    }
  }, 2500);
}

async function runPlay(kind: 'start' | 'arm' | 'stop' | 'pause' | 'resume') {
  try {
    if (mode === 'wifi') {
      if (kind === 'start') await http.start();
      else if (kind === 'arm') await http.arm();
      else if (kind === 'stop') await http.stop();
      else if (kind === 'pause') await http.pause();
      else await http.resume();
      status = await http.status();
    } else if (mode === 'ble') {
      if (kind === 'start' || kind === 'arm') await ble.start(state.latency);
      else if (kind === 'stop' || kind === 'pause') await ble.stop(kind === 'stop');
      else await ble.resume();
    } else {
      toast('Connect first', true);
      return;
    }
    toast(kind.toUpperCase());
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Command failed', true);
  }
}

async function onUpload(ev: Event) {
  const input = ev.target as HTMLInputElement;
  const file = input.files?.[0];
  if (!file) return;
  try {
    const { name, bytes, macro } = await fileToPam(file);
    if (mode !== 'wifi') {
      // Offer download if not on Wi-Fi
      const blob = new Blob([bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength) as ArrayBuffer], {
        type: 'application/octet-stream',
      });
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = name;
      a.click();
      toast(`Converted ${macro.events.length} events → ${name} (saved to Downloads; connect Wi-Fi to upload)`);
      return;
    }
    await http.uploadPam(name, bytes);
    status = await http.status();
    selectedMacro = name;
    toast(`Uploaded ${name}`);
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Upload failed', true);
  } finally {
    input.value = '';
  }
}

async function loadMacro(name: string) {
  if (mode !== 'wifi') return toast('Wi-Fi needed to load macros', true);
  try {
    await http.load(name);
    selectedMacro = name;
    status = await http.status();
    toast(`Loaded ${name}`);
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Load failed', true);
  }
}

async function deleteMacro(name: string) {
  if (mode !== 'wifi') return toast('Wi-Fi needed', true);
  if (!confirm(`Delete ${name}?`)) return;
  try {
    await http.deleteMacro(name);
    status = await http.status();
    toast('Deleted');
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Delete failed', true);
  }
}

async function saveSettings() {
  if (mode !== 'wifi') return toast('Wi-Fi needed to save device settings', true);
  try {
    await http.settings({
      start: val('pracStart'),
      end: val('pracEnd'),
      slow: val('slow'),
      preset: val('preset'),
      optical: (document.getElementById('opt') as HTMLInputElement).checked ? '1' : '0',
      syncMode: val('syncMode'),
      wlat: state.latency,
      precise: (document.getElementById('precise') as HTMLInputElement)?.checked ? '1' : '0',
      kickHold: (document.getElementById('kickHold') as HTMLInputElement)?.checked ? '1' : '0',
      kickMs: val('kickMs'),
      holdDuty: val('holdDuty'),
      releaseLeadUs: val('releaseLeadUs'),
      fixedBuffer: val('fixedBuffer'),
      quiet0: (document.getElementById('quiet0') as HTMLInputElement)?.checked ? '1' : '0',
      quiet1: (document.getElementById('quiet1') as HTMLInputElement)?.checked ? '1' : '0',
      quiet2: (document.getElementById('quiet2') as HTMLInputElement)?.checked ? '1' : '0',
      quietKick: val('quietKick'),
      quietHold: val('quietHold'),
      quietRamp: val('quietRamp'),
      lead0: val('lead0'),
      lead1: val('lead1'),
      lead2: val('lead2'),
    });
    status = await http.status();
    toast('Settings saved');
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Save failed', true);
  }
}

async function runCalib(ch: number) {
  if (mode !== 'wifi') return toast('Wi-Fi needed for calib', true);
  try {
    const modeSel = ((document.getElementById('calibMode') as HTMLSelectElement)?.value ||
      'optical') as 'optical' | 'echo';
    await http.calib(ch, 10, modeSel);
    toast(`Calib CH${ch} started (${modeSel})`);
    for (let i = 0; i < 40; i++) {
      await new Promise((r) => setTimeout(r, 500));
      status = await http.status();
      if (status.calib && !status.calib.active) break;
    }
    render();
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Calib failed', true);
  }
}

async function saveWifi() {
  if (mode !== 'wifi') return toast('Connect over Wi-Fi first (use device page)', true);
  try {
    await http.wifi(val('ssid'), val('wpass'));
    toast('Wi-Fi saved — device will join that network');
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Wi-Fi save failed', true);
  }
}

async function testCh(ch: number) {
  if (mode !== 'wifi') return toast('Wi-Fi needed for test taps', true);
  try {
    await http.press(ch, true);
    setTimeout(() => void http.press(ch, false), 40);
  } catch (e) {
    toast(e instanceof Error ? e.message : 'Test failed', true);
  }
}

// Auto-detect when served from the ESP32 itself (not localhost / Pages / Vite)
const host = location.hostname;
const onDevice =
  location.protocol === 'http:' &&
  host !== 'localhost' &&
  host !== '127.0.0.1' &&
  (host === 'pekopresser.local' || host === '192.168.4.1' || /^192\.168\.\d+\.\d+$/.test(host) || /^10\.\d+\.\d+\.\d+$/.test(host));
if (onDevice) {
  state.host = location.host;
  http.setHost(state.host);
  void connectWifi();
}

render();
