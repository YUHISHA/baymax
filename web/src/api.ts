import type { OtaInfo, ReactionInfo, Settings, Status } from './types';

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  const res = await fetch(path, {
    ...init,
    headers: { 'Content-Type': 'application/json', ...(init?.headers || {}) },
  });
  const text = await res.text();
  let data: unknown;
  try { data = text ? JSON.parse(text) : {}; } catch { data = { error: text }; }
  if (!res.ok) {
    const err = (data as { error?: string }).error || `HTTP ${res.status}`;
    throw new Error(err);
  }
  return data as T;
}

export const api = {
  status: () => request<Status>('/api/status'),
  settings: () => request<Settings>('/api/settings'),
  saveSettings: (s: Partial<Settings>) => request<{ ok: boolean }>('/api/settings', { method: 'POST', body: JSON.stringify(s) }),
  trigger: (gesture: string) => request<{ ok: boolean }>('/api/reaction', { method: 'POST', body: JSON.stringify({ gesture }) }),
  syncTime: () => request<{ ok: boolean; synced: boolean }>('/api/time/sync', { method: 'POST' }),
  reactions: () => request<{ reactions: ReactionInfo[] }>('/api/reactions'),
  saveReactions: (r: Partial<Settings>) => request<{ ok: boolean }>('/api/reactions', { method: 'POST', body: JSON.stringify(r) }),
  restart: () => request<{ ok: boolean }>('/api/device/restart', { method: 'POST' }),
  otaInfo: () => request<OtaInfo>('/api/ota'),
  otaUpload: (file: File, onProgress: (pct: number) => void) =>
    new Promise<{ ok: boolean; message?: string }>((resolve, reject) => {
      const xhr = new XMLHttpRequest();
      xhr.open('POST', '/api/ota');
      xhr.setRequestHeader('Content-Type', 'application/octet-stream');
      xhr.upload.onprogress = (e) => { if (e.lengthComputable) onProgress(Math.round((e.loaded / e.total) * 100)); };
      xhr.onload = () => {
        let parsed: { ok?: boolean; error?: string; message?: string } = {};
        try { parsed = JSON.parse(xhr.responseText); } catch { /* ignore */ }
        if (xhr.status >= 200 && xhr.status < 300 && parsed.ok) resolve({ ok: true, message: parsed.message });
        else reject(new Error(parsed.error || `Upload failed (HTTP ${xhr.status})`));
      };
      xhr.onerror = () => reject(new Error('Network error during upload'));
      xhr.send(file);
    }),
};

export function wsUrl(): string {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  return `${proto}//${location.host}/ws`;
}
