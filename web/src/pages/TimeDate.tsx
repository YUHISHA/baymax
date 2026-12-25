import { useState } from 'react';
import type { Settings, Status } from '../types';
import { api } from '../api';
import { Button, Card, Select, Toggle } from '../components/UI';

const TIMEZONES = [
  { value: 'NPT-5:45|Asia/Kathmandu', label: 'Asia/Kathmandu (UTC+5:45)' },
  { value: 'UTC0|UTC', label: 'UTC (UTC+0)' },
  { value: 'IST-5:30|Asia/Kolkata', label: 'Asia/Kolkata (UTC+5:30)' },
  { value: 'EST5EDT,M3.2.0,M11.1.0|America/New_York', label: 'America/New_York' },
  { value: 'CET-1CEST,M3.5.0,M10.5.0/3|Europe/Berlin', label: 'Europe/Berlin' },
  { value: 'JST-9|Asia/Tokyo', label: 'Asia/Tokyo (UTC+9)' },
];

export function TimeDate({ settings, status, onSave }: {
  settings: Settings; status: Status | null; onSave: (s: Partial<Settings>) => Promise<void>;
}) {
  const [msg, setMsg] = useState('');
  const [busy, setBusy] = useState(false);
  const tzValue = `${settings.timezonePosix}|${settings.timezoneName}`;

  const sync = async () => {
    setBusy(true);
    try { const r = await api.syncTime(); setMsg(r.synced ? 'Time synchronized via NTP' : 'Sync failed (check Wi-Fi)'); }
    catch (e) { setMsg(String(e)); }
    finally { setBusy(false); }
  };

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card title="Clock Settings">
        <Select label="Timezone" value={TIMEZONES.some((t) => t.value === tzValue) ? tzValue : 'custom'}
          options={[...TIMEZONES, ...(TIMEZONES.some((t) => t.value === tzValue) ? [] : [{ value: 'custom', label: `${settings.timezoneName} (${settings.timezonePosix})` }])]}
          onChange={(v) => {
            if (v === 'custom') return;
            const [posix, name] = v.split('|');
            onSave({ timezonePosix: posix, timezoneName: name });
          }} />
        <Toggle label="24-hour format" hint={settings.use24Hour ? 'Currently HH:MM' : 'Currently hh:mm AM/PM'}
          checked={settings.use24Hour} onChange={(v) => onSave({ use24Hour: v })} />
        <Toggle label="Show clock on home screen" checked={settings.showClock}
          onChange={(v) => onSave({ showClock: v })} />
      </Card>
      <Card title="Synchronization">
        <div className="space-y-3 text-sm text-slate-300">
          <div>Device time: <span className="font-mono text-sky-400">{status?.time.time || '—'}</span></div>
          <div>Device date: <span className="font-mono text-sky-400">{status?.time.date || '—'}</span></div>
          <div>NTP status: <span className={status?.time.synced ? 'text-emerald-400' : 'text-amber-400'}>
            {status?.time.synced ? 'Synced' : 'Not synced'}</span></div>
          <Button disabled={busy} onClick={sync}>{busy ? 'Syncing...' : 'Sync Time Now'}</Button>
          {msg && <div className="text-xs text-sky-400">{msg}</div>}
        </div>
      </Card>
    </div>
  );
}
