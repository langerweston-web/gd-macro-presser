export type DeviceStatus = {
  macro: string;
  playing: boolean;
  paused: boolean;
  armed?: boolean;
  attempts: number;
  best: number;
  lastPercent?: number;
  presses: number[];
  pracStart: number;
  pracEnd: number;
  slowMo: number;
  preset: number;
  mapBtn?: number[];
  mapP2?: number[];
  latency?: number[];
  optical: boolean;
  waitingFlash: boolean;
  syncMode: number;
  wirelessLatencyMs: number;
  ble: boolean;
  ip: string;
  mdns?: string;
  files: string[];
  wifiMode?: string;
  ssid?: string;
};

export type ConnMode = 'none' | 'wifi' | 'ble';
