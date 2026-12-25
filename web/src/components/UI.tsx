import type { ReactNode } from 'react';

export function Card({ title, children, className = '' }: { title: string; children: ReactNode; className?: string }) {
  return (
    <section className={`rounded-2xl bg-slate-900/80 border border-slate-800 p-5 ${className}`}>
      <h2 className="text-sm font-semibold uppercase tracking-wider text-sky-400 mb-4">{title}</h2>
      {children}
    </section>
  );
}

export function Stat({ label, value, accent = '' }: { label: string; value: ReactNode; accent?: string }) {
  return (
    <div className="rounded-xl bg-slate-800/60 border border-slate-700/50 p-3">
      <div className="text-xs text-slate-400">{label}</div>
      <div className={`text-lg font-mono mt-1 ${accent || 'text-slate-100'}`}>{value}</div>
    </div>
  );
}

export function Toggle({ label, checked, onChange, hint }: { label: string; checked: boolean; onChange: (v: boolean) => void; hint?: string }) {
  return (
    <label className="flex items-center justify-between gap-4 py-2 cursor-pointer">
      <span><span className="text-sm text-slate-200">{label}</span>{hint && <span className="block text-xs text-slate-500">{hint}</span>}</span>
      <input type="checkbox" checked={checked} onChange={(e) => onChange(e.target.checked)}
        className="h-5 w-5 accent-sky-500 rounded cursor-pointer" />
    </label>
  );
}

export function Slider({ label, value, min, max, step = 1, unit = '', onChange }: {
  label: string; value: number; min: number; max: number; step?: number; unit?: string; onChange: (v: number) => void;
}) {
  return (
    <div className="py-2">
      <div className="flex justify-between text-sm mb-1">
        <span className="text-slate-200">{label}</span>
        <span className="font-mono text-sky-400">{value}{unit}</span>
      </div>
      <input type="range" min={min} max={max} step={step} value={value}
        onChange={(e) => onChange(Number(e.target.value))} className="w-full accent-sky-500" />
    </div>
  );
}

export function Select({ label, value, options, onChange }: {
  label: string; value: string; options: { value: string; label: string }[]; onChange: (v: string) => void;
}) {
  return (
    <label className="block py-2">
      <span className="text-sm text-slate-200 block mb-1">{label}</span>
      <select value={value} onChange={(e) => onChange(e.target.value)}
        className="w-full rounded-lg bg-slate-800 border border-slate-700 px-3 py-2 text-sm text-slate-100">
        {options.map((o) => <option key={o.value} value={o.value}>{o.label}</option>)}
      </select>
    </label>
  );
}

export function Button({ children, onClick, disabled, variant = 'primary' }: {
  children: ReactNode; onClick?: () => void; disabled?: boolean; variant?: 'primary' | 'ghost' | 'danger';
}) {
  const styles = {
    primary: 'bg-sky-600 hover:bg-sky-500 text-white',
    ghost: 'bg-slate-800 hover:bg-slate-700 text-slate-200',
    danger: 'bg-rose-600 hover:bg-rose-500 text-white',
  }[variant];
  return (
    <button onClick={onClick} disabled={disabled}
      className={`px-4 py-2 rounded-lg text-sm font-medium transition disabled:opacity-40 disabled:cursor-not-allowed ${styles}`}>
      {children}
    </button>
  );
}
