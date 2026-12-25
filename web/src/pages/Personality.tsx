import type { Settings } from '../types';
import { Card, Slider } from '../components/UI';

export function Personality({ settings, onSave }: { settings: Settings; onSave: (s: Partial<Settings>) => Promise<void> }) {
  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card title="Idle Behavior">
        <Slider label="Sleepy timeout" value={Math.round(settings.idleSleepyMs / 1000)} min={5} max={180} unit="s"
          onChange={(v) => onSave({ idleSleepyMs: v * 1000 })} />
        <Slider label="Sleep timeout" value={Math.round(settings.idleSleepMs / 1000)} min={30} max={600} unit="s"
          onChange={(v) => onSave({ idleSleepMs: v * 1000 })} />
        <Slider label="Animation speed" value={settings.animSpeed} min={20} max={200} unit="%"
          onChange={(v) => onSave({ animSpeed: v })} />
      </Card>
      <Card title="Personality Notes">
        <p className="text-sm text-slate-400 leading-relaxed">
          The device tracks happiness, energy, curiosity and sleepiness internally, shifting naturally with
          interactions and idle time. Idle thresholds and animation pacing above shape that behavior.
          Higher animation speed makes reactions feel more energetic.
        </p>
      </Card>
    </div>
  );
}
