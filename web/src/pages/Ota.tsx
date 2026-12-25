import { useEffect, useRef, useState } from 'react';
import type { OtaInfo } from '../types';
import { api } from '../api';
import { Button, Card, Stat } from '../components/UI';

export function Ota({ wsEvents }: { wsEvents: { kind: string; data?: string }[] }) {
  const [info, setInfo] = useState<OtaInfo | null>(null);
  const [file, setFile] = useState<File | null>(null);
  const [progress, setProgress] = useState(0);
  const [busy, setBusy] = useState(false);
  const [msg, setMsg] = useState('');
  const [err, setErr] = useState('');
  const inputRef = useRef<HTMLInputElement>(null);

  useEffect(() => {
    api.otaInfo().then(setInfo).catch((e) => setErr(String(e)));
  }, []);

  useEffect(() => {
    const last = wsEvents[wsEvents.length - 1];
    if (!last) return;
    if (last.kind === 'ota_progress') setProgress(Number(last.data || 0));
    if (last.kind === 'ota_start') { setBusy(true); setMsg('Update started'); }
    if (last.kind === 'ota_success') setMsg('Update complete, rebooting...');
    if (last.kind === 'ota_error') { setErr(last.data || 'OTA error'); setBusy(false); }
  }, [wsEvents]);

  const upload = async () => {
    if (!file) { setErr('Select a .bin firmware file first'); return; }
    if (!file.name.toLowerCase().endsWith('.bin')) { setErr('Firmware must be a .bin file'); return; }
    setErr(''); setMsg(''); setProgress(0); setBusy(true);
    try {
      const res = await api.otaUpload(file, setProgress);
      setMsg(res.message || 'Update complete, rebooting...');
    } catch (e) { setErr(String(e)); setBusy(false); }
  };

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card title="Firmware Update (OTA)">
        <div className="grid grid-cols-2 gap-3 mb-5">
          <Stat label="Installed Version" value={`v${info?.version || '—'}`} />
          <Stat label="Partition" value={info?.partition || '—'} />
        </div>
        <input ref={inputRef} type="file" accept=".bin,application/octet-stream"
          onChange={(e) => setFile(e.target.files?.[0] || null)}
          className="block w-full text-sm text-slate-300 file:mr-3 file:py-2 file:px-3 file:rounded-lg file:border-0 file:bg-slate-800 file:text-sky-400 hover:file:bg-slate-700" />
        <div className="mt-4">
          <Button disabled={busy || !file} onClick={upload}>{busy ? 'Uploading...' : 'Upload & Update'}</Button>
        </div>
        {busy && (
          <div className="mt-4">
            <div className="h-2 rounded-full bg-slate-800 overflow-hidden">
              <div className="h-full bg-sky-500 transition-all" style={{ width: `${progress}%` }} />
            </div>
            <div className="text-xs text-slate-400 mt-1">{progress}% (browser upload)</div>
          </div>
        )}
        {msg && <div className="mt-3 text-sm text-emerald-400">{msg}</div>}
        {err && <div className="mt-3 text-sm text-rose-400">{err}</div>}
      </Card>
      <Card title="Instructions & Recovery">
        <ol className="list-decimal list-inside space-y-2 text-sm text-slate-400">
          <li>Build firmware with <code className="text-sky-400">pio run</code>.</li>
          <li>Use <code className="text-sky-400">.pio/build/esp32-c3-devkitm-1/firmware.bin</code>.</li>
          <li>Upload over Wi-Fi; device validates size and reboots automatically.</li>
          <li>Two OTA app partitions allow automatic rollback if a new image fails to boot.</li>
          <li>Keep power stable during the update.</li>
        </ol>
      </Card>
    </div>
  );
}
