import type { Status } from '../types';
import { Card, Stat } from '../components/UI';
import { FacePreview } from '../components/FacePreview';

export function Dashboard({ status }: { status: Status | null }) {
  if (!status) return <div className="text-slate-400">Waiting for device data...</div>;
  const s = status.sensor;
  return (
    <div className="grid gap-5 lg:grid-cols-3">
      <Card title="Live Face" className="lg:col-span-1">
        <div className="flex flex-col items-center gap-3">
          <FacePreview mood={status.expression} />
          <div className="text-2xl font-semibold capitalize text-sky-300">{status.expression}</div>
          <div className="text-xs text-slate-500">Last event: {status.lastEvent || 'none'}</div>
        </div>
      </Card>
      <div className="space-y-5 lg:col-span-2">
        <Card title="Device Overview">
          <div className="grid grid-cols-2 sm:grid-cols-3 gap-3">
            <Stat label="Time" value={status.time.time} />
            <Stat label="Date" value={status.time.date} />
            <Stat label="Mood" value={<span className="capitalize">{status.mood}</span>} />
            <Stat label="Firmware" value={`v${status.version}`} />
            <Stat label="Wi-Fi" value={status.wifi.connected ? 'Connected' : status.wifi.apMode ? 'AP Mode' : 'Offline'}
              accent={status.wifi.connected ? 'text-emerald-400' : 'text-amber-400'} />
            <Stat label="Signal" value={status.wifi.connected ? `${status.wifi.rssi} dBm` : '—'} />
            <Stat label="IP" value={status.wifi.ip} />
            <Stat label="Uptime" value={`${(status.uptimeMs / 1000).toFixed(0)}s`} />
            <Stat label="NTP" value={status.time.synced ? 'Synced' : 'Unsynced'}
              accent={status.time.synced ? 'text-emerald-400' : 'text-amber-400'} />
          </div>
        </Card>
        <Card title="Live Sensor Activity">
          <div className="grid grid-cols-2 sm:grid-cols-4 gap-3">
            <Stat label="MPU6050" value={s.mpu ? 'OK' : 'Missing'} accent={s.mpu ? 'text-emerald-400' : 'text-rose-400'} />
            <Stat label="Touch" value={s.touch ? 'TOUCHED' : 'Idle'} accent={s.touch ? 'text-sky-400' : ''} />
            <Stat label="Pitch / Roll" value={`${s.pitch.toFixed(0)}° / ${s.roll.toFixed(0)}°`} />
            <Stat label="Accel X/Y/Z" value={`${s.ax.toFixed(1)} ${s.ay.toFixed(1)} ${s.az.toFixed(1)}`} />
          </div>
        </Card>
      </div>
    </div>
  );
}
