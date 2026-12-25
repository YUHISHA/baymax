import { useState } from 'react';
import type { Settings, Status } from '../types';
import { api } from '../api';
import { Button, Card, Slider, Stat } from '../components/UI';

export function DeviceSettings({ settings, status, onSave }: {
  settings: Settings; status: Status | null; onSave: (s: Partial<Settings>) => Promise<void>;
}) {
  const [name, setName] = useState(settings.deviceName);
  const [msg, setMsg] = useState('');

  const apply = async () => {
    await onSave({ deviceName: name.trim() || 'Beymax' });
    setMsg('Settings saved');
  };

  const restart = async () => {
    if (!confirm('Restart Beymax now?')) return;
    try { await api.restart(); setMsg('Restart command sent'); }
    catch (e) { setMsg(String(e)); }
  };

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card title="Device">
        <div className="flex gap-2">
          <input value={name} maxLength={31} onChange={(e) => setName(e.target.value)}
            className="flex-1 rounded-lg bg-slate-800 border border-slate-700 px-3 py-2 text-sm" />
          <Button onClick={apply}>Save Name</Button>
        </div>
        <Slider label="Display brightness" value={settings.brightness} min={20} max={255}
          onChange={(v) => onSave({ brightness: v })} />
        <Slider label="Sensor sensitivity" value={settings.sensorSensitivity} min={20} max={200} unit="%"
          onChange={(v) => onSave({ sensorSensitivity: v })} />
      </Card>
      <Card title="Network & Actions">
        <div className="grid grid-cols-2 gap-3 mb-4">
          <Stat label="SSID" value={status?.wifi.ssid || '—'} />
          <Stat label="IP" value={status?.wifi.ip || '—'} />
        </div>
        <div className="flex flex-wrap gap-2">
          <Button variant="danger" onClick={restart}>Restart Device</Button>
        </div>
        {msg && <div className="text-xs text-sky-400 mt-3">{msg}</div>}
        <p className="text-xs text-slate-500 mt-4">
          To change Wi-Fi credentials, connect to the <span className="text-slate-300">Beymax-Setup</span>
          access point, or clear saved credentials in NVS.
        </p>
      </Card>
    </div>
  );
}
