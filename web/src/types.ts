export type Mood =
  | 'neutral' | 'happy' | 'sad' | 'angry' | 'surprised' | 'confused'
  | 'sleepy' | 'excited' | 'dizzy' | 'curious' | 'affectionate' | 'sleeping';

export const EXPRESSIONS: Mood[] = [
  'neutral', 'happy', 'sad', 'angry', 'surprised', 'confused',
  'sleepy', 'excited', 'dizzy', 'curious', 'affectionate', 'sleeping',
];

export const GESTURES = [
  'single_tap', 'double_tap', 'long_press', 'repeated_taps',
  'shake', 'tilt_left', 'tilt_right', 'tilt_forward', 'tilt_back',
  'sudden_movement', 'idle_sleepy', 'idle_sleep', 'wake_up',
] as const;
export type Gesture = (typeof GESTURES)[number];

export interface WifiInfo {
  connected: boolean;
  apMode: boolean;
  ssid: string;
  ip: string;
  rssi: number;
}

export interface TimeInfo {
  synced: boolean;
  time: string;
  date: string;
  timezone: string;
  posix?: string;
}

export interface SensorInfo {
  mpu: boolean;
  touch: boolean;
  ax: number; ay: number; az: number;
  pitch: number; roll: number;
}

export interface Status {
  device: string;
  version: string;
  mood: Mood;
  expression: Mood;
  lastEvent?: string;
  wifi: WifiInfo;
  time: TimeInfo;
  sensor: SensorInfo;
  uptimeMs: number;
  clients?: number;
}

export interface Settings {
  deviceName: string;
  timezonePosix: string;
  timezoneName: string;
  use24Hour: boolean;
  showClock: boolean;
  brightness: number;
  animSpeed: number;
  sensorSensitivity: number;
  idleSleepyMs: number;
  idleSleepMs: number;
  enableTouch: boolean;
  enableShake: boolean;
  enableTilt: boolean;
  enableIdle: boolean;
}

export interface ReactionInfo {
  id: string;
  label: string;
  enabled: boolean;
}

export interface OtaInfo {
  version: string;
  status: 'idle' | 'in_progress' | 'success' | 'failed';
  progress: number;
  error: string;
  partition: string;
}

export type WsMessage =
  | { type: 'status' } & Status
  | { type: 'expression'; expression: Mood; ts: number }
  | { type: 'event'; kind: string; data?: string; ts?: number }
  | { type: 'pong' }
  | { type: 'error'; message: string };
