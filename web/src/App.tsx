import { useCallback, useEffect, useRef, useState } from 'react';
import { api, wsUrl } from './api';
import type { Settings, Status, WsMessage } from './types';
import { Dashboard } from './pages/Dashboard';
import { ReactionManager } from './pages/ReactionManager';
import { Personality } from './pages/Personality';
import { TimeDate } from './pages/TimeDate';
import { DeviceSettings } from './pages/DeviceSettings';
import { Ota } from './pages/Ota';

type Page = 'dashboard' | 'reactions' | 'personality' | 'time' | 'device' | 'ota';
const NAV: { id: Page; label: string }[] = [
  { id: 'dashboard', label: 'Dashboard' },
  { id: 'reactions', label: 'Reactions' },
  { id: 'personality', label: 'Personality' },
  { id: 'time', label: 'Time & Date' },
  { id: 'device', label: 'Device' },
  { id: 'ota', label: 'OTA Update' },
];

export default function App() {
  const [page, setPage] = useState<Page>('dashboard');
  const [status, setStatus] = useState<Status | null>(null);
  const [settings, setSettings] = useState<Settings | null>(null);
  const [online, setOnline] = useState(false);
  const [error, setError] = useState('');
  const [loading, setLoading] = useState(true);
  const [events, setEvents] = useState<{ kind: string; data?: string }[]>([]);
  const wsRef = useRef<WebSocket | null>(null);
  const retryRef = useRef<number | null>(null);

  const refresh = useCallback(async () => {
    try {
      const [s, cfg] = await Promise.all([api.status(), api.settings()]);
      setStatus(s); setSettings(cfg); setOnline(true); setError('');
    } catch (e) {
      setOnline(false); setError(String(e));
    } finally { setLoading(false); }
  }, []);

  useEffect(() => {
    refresh();
    const id = window.setInterval(refresh, 10000);
    return () => window.clearInterval(id);
  }, [refresh]);

  useEffect(() => {
    let stopped = false;
    const connect = () => {
      if (stopped) return;
      let ws: WebSocket;
      try { ws = new WebSocket(wsUrl()); } catch { return; }
      wsRef.current = ws;
      ws.onopen = () => setOnline(true);
      ws.onclose = () => { setOnline(false); retryRef.current = window.setTimeout(connect, 2500); };
      ws.onerror = () => ws.close();
      ws.onmessage = (ev) => {
        try {
          const msg = JSON.parse(ev.data) as WsMessage;
          if (msg.type === 'status') {
            const { type: _t, ...rest } = msg;
            void _t;
            setStatus(rest as Status);
            setOnline(true);
          } else if (msg.type === 'expression') {
            setStatus((prev) => prev ? { ...prev, expression: msg.expression, mood: msg.expression } : prev);
          } else if (msg.type === 'event') {
            setEvents((prev) => [...prev.slice(-19), { kind: msg.kind, data: msg.data }]);
          }
        } catch { /* ignore malformed */ }
      };
    };
    connect();
    return () => { stopped = true; if (retryRef.current) clearTimeout(retryRef.current); wsRef.current?.close(); };
  }, []);

  const saveSettings = async (patch: Partial<Settings>) => {
    setSettings((prev) => prev ? { ...prev, ...patch } : prev);
    try { await api.saveSettings(patch); setError(''); await refresh(); }
    catch (e) { setError(String(e)); }
  };

  return (
    <div className="min-h-screen flex flex-col md:flex-row">
      <aside className="md:w-60 bg-slate-900 border-b md:border-b-0 md:border-r border-slate-800 p-4 flex flex-col gap-2">
        <div className="flex items-center gap-2 mb-4">
          <div className="h-9 w-9 rounded-xl bg-sky-500/20 border border-sky-500/40 flex items-center justify-center text-sky-400 font-bold">B</div>
          <div><div className="font-semibold tracking-tight">Beymax</div><div className="text-xs text-slate-500">Desk Companion</div></div>
        </div>
        <nav className="flex md:flex-col gap-1 overflow-x-auto">
          {NAV.map((n) => (
            <button key={n.id} onClick={() => setPage(n.id)}
              className={`px-3 py-2 rounded-lg text-sm text-left whitespace-nowrap transition ${page === n.id ? 'bg-sky-500/20 text-sky-300' : 'text-slate-400 hover:bg-slate-800 hover:text-slate-200'}`}>
              {n.label}
            </button>
          ))}
        </nav>
        <div className="mt-auto pt-4 hidden md:block">
          <div className={`flex items-center gap-2 text-xs ${online ? 'text-emerald-400' : 'text-rose-400'}`}>
            <span className={`h-2 w-2 rounded-full ${online ? 'bg-emerald-400' : 'bg-rose-400'}`} />
            {online ? 'Live (WebSocket)' : 'Disconnected'}
          </div>
          {error && <div className="text-xs text-rose-400 mt-2 break-words">{error}</div>}
        </div>
      </aside>
      <main className="flex-1 p-5 md:p-8 max-w-6xl w-full mx-auto">
        <header className="flex items-center justify-between mb-6">
          <h1 className="text-xl font-semibold">{NAV.find((n) => n.id === page)?.label}</h1>
          <span className={`text-xs px-3 py-1 rounded-full border ${online ? 'border-emerald-500/40 bg-emerald-500/10 text-emerald-400' : 'border-rose-500/40 bg-rose-500/10 text-rose-400'}`}>
            {online ? 'Online' : 'Offline'}
          </span>
        </header>
        {loading ? <div className="text-slate-400">Loading device...</div> : !settings
          ? <div className="rounded-2xl bg-slate-900 border border-rose-900/50 p-6 text-slate-300">
              Cannot reach Beymax. Connect to the <b>Beymax-Setup</b> AP or check the device IP.
              <div className="text-xs text-rose-400 mt-2">{error}</div>
              <div className="mt-4"><button onClick={refresh} className="px-4 py-2 rounded-lg bg-sky-600 text-sm">Retry</button></div>
            </div>
          : (
            <>
              {page === 'dashboard' && <Dashboard status={status} />}
              {page === 'reactions' && <ReactionManager settings={settings} onSave={saveSettings} />}
              {page === 'personality' && <Personality settings={settings} onSave={saveSettings} />}
              {page === 'time' && <TimeDate settings={settings} status={status} onSave={saveSettings} />}
              {page === 'device' && <DeviceSettings settings={settings} status={status} onSave={saveSettings} />}
              {page === 'ota' && <Ota wsEvents={events} />}
            </>
          )}
      </main>
    </div>
  );
}
