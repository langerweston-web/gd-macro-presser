import type { DeviceStatus } from './types';

/** Detect if we're on HTTPS Pages (can't talk to local HTTP without mixed-content block). */
export function isSecureContextBlocked(): boolean {
  return location.protocol === 'https:' && !location.hostname.endsWith('.local');
}

export function suggestLocalUrl(host: string): string {
  const h = host.replace(/^https?:\/\//, '').split('/')[0];
  return `http://${h}/`;
}

export class HttpClient {
  base = '';

  setHost(host: string) {
    let h = host.trim();
    if (!h) {
      this.base = '';
      return;
    }
    if (!/^https?:\/\//i.test(h)) h = `http://${h}`;
    this.base = h.replace(/\/$/, '');
  }

  private url(path: string) {
    if (!this.base) throw new Error('Set device IP / pekopresser.local first');
    return `${this.base}${path.startsWith('/') ? path : `/${path}`}`;
  }

  async getJson<T = unknown>(path: string): Promise<T> {
    const r = await fetch(this.url(path), { mode: 'cors' });
    if (!r.ok) throw new Error(`${path} → ${r.status}`);
    return r.json() as Promise<T>;
  }

  async post(path: string, body?: BodyInit | null, headers?: HeadersInit) {
    const r = await fetch(this.url(path), { method: 'POST', body, headers, mode: 'cors' });
    if (!r.ok) throw new Error(`${path} → ${r.status}`);
    return r;
  }

  async get(path: string) {
    const r = await fetch(this.url(path), { mode: 'cors' });
    if (!r.ok) throw new Error(`${path} → ${r.status}`);
    return r;
  }

  status() {
    return this.getJson<DeviceStatus>('/api/status');
  }

  start() {
    return this.get('/api/start');
  }
  stop() {
    return this.get('/api/stop');
  }
  arm() {
    return this.get('/api/arm');
  }
  pause() {
    return this.get('/api/pause');
  }
  resume() {
    return this.get('/api/resume');
  }

  load(name: string) {
    return this.get(`/api/load?name=${encodeURIComponent(name)}`);
  }

  deleteMacro(name: string) {
    return this.get(`/api/delete?name=${encodeURIComponent(name)}`);
  }

  async uploadPam(name: string, bytes: Uint8Array) {
    const r = await fetch(this.url(`/api/upload_raw?name=${encodeURIComponent(name)}`), {
      method: 'POST',
      headers: { 'Content-Type': 'application/octet-stream' },
      body: bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength) as ArrayBuffer,
      mode: 'cors',
    });
    if (!r.ok) throw new Error(`upload → ${r.status}`);
  }

  settings(q: Record<string, string | number | boolean>) {
    const params = new URLSearchParams();
    for (const [k, v] of Object.entries(q)) params.set(k, String(v));
    return this.get(`/api/settings?${params}`);
  }

  calib(ch: number, n = 10, mode: 'optical' | 'echo' = 'optical') {
    return this.get(`/api/calib?ch=${ch}&n=${n}&mode=${mode}`);
  }

  wifi(ssid: string, pass: string) {
    const params = new URLSearchParams({ ssid, pass });
    return this.get(`/api/wifi?${params}`);
  }

  press(ch: number, down: boolean) {
    return this.get(`/api/press?ch=${ch}&down=${down ? 1 : 0}`);
  }

  /** Live status over WebSocket (port 81). */
  openSocket(onMsg: (s: DeviceStatus) => void, onErr?: (e: Event) => void): WebSocket {
    if (!this.base) throw new Error('No host');
    const u = new URL(this.base);
    const ws = new WebSocket(`ws://${u.hostname}:81/`);
    ws.onmessage = (ev) => {
      try {
        onMsg(JSON.parse(String(ev.data)) as DeviceStatus);
      } catch {
        /* ignore */
      }
    };
    ws.onerror = (e) => onErr?.(e);
    return ws;
  }
}

export const http = new HttpClient();
