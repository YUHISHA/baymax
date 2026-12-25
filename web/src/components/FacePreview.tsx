import { useEffect, useState } from 'react';
import type { Mood } from '../types';
import { faceParams } from '../face';

interface Props { mood: Mood; size?: number; }

export function FacePreview({ mood, size = 220 }: Props) {
  const [t, setT] = useState(0);
  useEffect(() => {
    let raf = 0;
    const start = performance.now();
    const tick = () => { setT((performance.now() - start) / 1000); raf = requestAnimationFrame(tick); };
    raf = requestAnimationFrame(tick);
    return () => cancelAnimationFrame(raf);
  }, []);

  const p = faceParams(mood, t);
  const bob = p.dizzy ? Math.sin(t * 10) * 2 : Math.sin(t * 2) * 2;
  const eyeX = [42, 86];
  const cx = 64;

  return (
    <svg viewBox="0 0 128 68" width={size} height={size * 0.53}
      className="rounded-xl bg-black border border-slate-700 shadow-inner">
      <g transform={`translate(0 ${bob})`}>
        {p.heartEyes && eyeX.map((x) => <text key={x} x={x} y="31" textAnchor="middle" fontSize="20" fill="#f43f5e">♥</text>)}
        {p.dizzy && eyeX.map((x) => (
          <g key={x} transform={`translate(${x} 26) rotate(${(t * 180) % 360})`} stroke="#38bdf8" strokeWidth="2" fill="none">
            <path d="M0 0 C2 -2 4 0 3 3 C1 6 -4 5 -5 1 C-6 -4 0 -8 5 -6 C10 -4 11 3 7 8" />
          </g>
        ))}
        {!p.heartEyes && !p.dizzy && eyeX.map((x) => {
          const h = Math.max(2, 14 * p.eyeOpen);
          const y = 26;
          return (
            <g key={x}>
              {p.eyeCurve > 0 && p.eyeOpen < 0.9
                ? <path d={`M${x - 9} ${y + 2} Q${x} ${y - 7} ${x + 9} ${y + 2}`} stroke="#e2e8f0" strokeWidth="2.5" fill="none" />
                : <rect x={x - 9} y={y - h / 2} width="18" height={h} rx="4" fill="none" stroke="#e2e8f0" strokeWidth="2" />}
              {p.eyeOpen > 0.3 && <circle cx={x} cy={y} r="4" fill="#e2e8f0" />}
              {p.browTilt !== 0 && (
                <line x1={x - 9} y1={y - h / 2 - (p.browTilt > 0 ? 3 : -3)}
                  x2={x + 9} y2={y - h / 2 - (p.browTilt > 0 ? -3 : 3)}
                  stroke="#e2e8f0" strokeWidth="2" />
              )}
            </g>
          );
        })}
        {p.mouthOpen
          ? <ellipse cx={cx} cy="49" rx="7" ry="5" fill="none" stroke="#e2e8f0" strokeWidth="2" />
          : <path d={`M${cx - 10} 48 Q${cx} ${48 - p.mouthCurve * 9} ${cx + 10} 48`}
              stroke="#e2e8f0" strokeWidth="2" fill="none" />}
        {p.question && <text x="108" y="20" fill="#e2e8f0" fontSize="12">?</text>}
        {p.zzz && <text x="104" y="18" fill="#94a3b8" fontSize="10">Zzz</text>}
        {p.sparkles && <text x="14" y="16" fill="#fbbf24" fontSize="10">✦</text>}
      </g>
    </svg>
  );
}
