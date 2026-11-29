import type { DeviceStatus } from './types';

export const BLE_SERVICE = '70656b6f-0001-4000-8000-00805f9b34fb';
export const BLE_CHAR = '70656b6f-0002-4000-8000-00805f9b34fb';

const MAGIC = [0x50, 0x4b, 0x53, 0x31]; // PKS1

function packPks(
  type: number,
  opts: {
    attempt?: number;
    levelId?: number;
    startFrame?: number;
    startPct?: number;
    latencyMs?: number;
    flags?: number;
  } = {},
): Uint8Array {
  const buf = new Uint8Array(28);
  buf.set(MAGIC, 0);
  buf[4] = type;
  buf[5] = opts.flags ?? 0;
  const dv = new DataView(buf.buffer);
  dv.setUint16(6, 1, true);
  dv.setUint32(8, opts.attempt ?? 0, true);
  dv.setUint32(12, opts.levelId ?? 0, true);
  dv.setUint32(16, opts.startFrame ?? 0, true);
  buf[20] = opts.startPct ?? 0;
  buf[21] = 0;
  dv.setInt16(22, opts.latencyMs ?? 0, true);
  dv.setUint32(24, Date.now() >>> 0, true);
  return buf;
}

export function bleSupported(): boolean {
  return typeof navigator !== 'undefined' && !!(navigator as Navigator & { bluetooth?: unknown }).bluetooth;
}

export class BleClient {
  private device: BluetoothDevice | null = null;
  private char: BluetoothRemoteGATTCharacteristic | null = null;

  get connected() {
    return !!this.device?.gatt?.connected;
  }

  async connect(): Promise<void> {
    if (!bleSupported()) {
      throw new Error('Web Bluetooth needs Chrome/Edge on Android or desktop (not iPhone Safari)');
    }
    const device = await navigator.bluetooth.requestDevice({
      filters: [{ namePrefix: 'Peko' }, { services: [BLE_SERVICE] }],
      optionalServices: [BLE_SERVICE],
    });
    const server = await device.gatt!.connect();
    const svc = await server.getPrimaryService(BLE_SERVICE);
    this.char = await svc.getCharacteristic(BLE_CHAR);
    this.device = device;
  }

  async disconnect() {
    this.device?.gatt?.disconnect();
    this.device = null;
    this.char = null;
  }

  private async write(type: number, opts?: Parameters<typeof packPks>[1]) {
    if (!this.char) throw new Error('BLE not connected');
    const data = packPks(type, opts);
    // Prefer writeWithoutResponse for low latency
    const payload = data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength) as ArrayBuffer;
    try {
      await this.char.writeValueWithoutResponse(payload);
    } catch {
      await this.char.writeValue(payload);
    }
  }

  start(latencyMs = 0) {
    return this.write(1, { attempt: 1, latencyMs });
  }
  stop(hard = false) {
    return this.write(2, { flags: hard ? 1 : 0 });
  }
  resume() {
    return this.write(3);
  }
  ping() {
    return this.write(5);
  }

  /** BLE only carries sync packets — status still needs Wi-Fi when available. */
  async fakeStatus(): Promise<Partial<DeviceStatus>> {
    return {
      ble: this.connected,
      playing: false,
      paused: false,
      macro: '(BLE sync only)',
      attempts: 0,
      best: 0,
      presses: [0, 0, 0],
      pracStart: 0,
      pracEnd: 100,
      slowMo: 1,
      preset: 0,
      optical: true,
      waitingFlash: false,
      syncMode: 0,
      wirelessLatencyMs: 0,
      ip: '',
      files: [],
    };
  }
}

export const ble = new BleClient();

// Minimal typings for Web Bluetooth used above
declare global {
  interface Navigator {
    bluetooth: Bluetooth;
  }
  interface Bluetooth {
    requestDevice(options: RequestDeviceOptions): Promise<BluetoothDevice>;
  }
  interface RequestDeviceOptions {
    filters?: Array<{ namePrefix?: string; services?: string[] }>;
    optionalServices?: string[];
  }
  interface BluetoothDevice {
    gatt?: BluetoothRemoteGATTServer;
  }
  interface BluetoothRemoteGATTServer {
    connected: boolean;
    connect(): Promise<BluetoothRemoteGATTServer>;
    disconnect(): void;
    getPrimaryService(uuid: string): Promise<BluetoothRemoteGATTService>;
  }
  interface BluetoothRemoteGATTService {
    getCharacteristic(uuid: string): Promise<BluetoothRemoteGATTCharacteristic>;
  }
  interface BluetoothRemoteGATTCharacteristic {
    writeValue(data: BufferSource): Promise<void>;
    writeValueWithoutResponse(data: BufferSource): Promise<void>;
  }
}
