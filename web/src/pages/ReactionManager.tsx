import type { Settings } from '../types';
import { EXPRESSIONS, GESTURES } from '../types';
import { api } from '../api';
import { Button, Card, Select, Toggle } from '../components/UI';
import { FacePreview } from '../components/FacePreview';
import { useState } from 'react';

export function ReactionManager({ settings, onSave }: { settings: Settings; onSave: (s: Partial<Settings>) => Promise<void> }) {
  const [preview, setPreview] = useState<(typeof EXPRESSIONS)[number]>('happy');
  const [busy, setBusy] = useState(false);
  const [msg, setMsg] = useState('');
  const [gesture, setGesture] = useState<string>(GESTURES[0]);

  const trigger = async (g: string) => {
    setBusy(true);
    try { await api.trigger(g); setMsg(`Triggered ${g}`); }
    catch (e) { setMsg(String(e)); }
    finally { setBusy(false); }
  };

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card title="Reaction Categories">
        <Toggle label="Touch reactions" hint="Single, double, long & repeated taps" checked={settings.enableTouch}
          onChange={(v) => onSave({ enableTouch: v })} />
        <Toggle label="Shake & sudden movement" checked={settings.enableShake}
          onChange={(v) => onSave({ enableShake: v })} />
        <Toggle label="Tilt reactions" checked={settings.enableTilt}
          onChange={(v) => onSave({ enableTilt: v })} />
        <Toggle label="Idle sleepy / sleep" checked={settings.enableIdle}
          onChange={(v) => onSave({ enableIdle: v })} />
        <div className="pt-3 text-xs text-slate-500">Individual gesture mappings are driven by these categories on the device.</div>
      </Card>

      <Card title="Manual Test">
        <div className="flex items-center gap-5">
          <FacePreview mood={preview} size={170} />
          <div className="flex-1 space-y-2">
            <Select label="Preview expression" value={preview}
              options={EXPRESSIONS.map((e) => ({ value: e, label: e }))}
              onChange={(v) => setPreview(v as typeof preview)} />
            <Select label="Trigger gesture on device" value={gesture}
              options={GESTURES.map((g) => ({ value: g, label: g }))}
              onChange={setGesture} />
            <Button disabled={busy} onClick={() => trigger(gesture)}>{busy ? 'Sending...' : 'Trigger Gesture'}</Button>
            {msg && <div className="text-xs text-sky-400">{msg}</div>}
          </div>
        </div>
      </Card>
    </div>
  );
}
