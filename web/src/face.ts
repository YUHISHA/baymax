import type { Mood } from './types';

export interface FaceParams {
  eyeOpen: number;
  eyeCurve: number;
  mouthCurve: number;
  mouthOpen: boolean;
  browTilt: number;
  heartEyes: boolean;
  dizzy: boolean;
  zzz: boolean;
  question: boolean;
  sparkles: boolean;
}

export function faceParams(mood: Mood, t: number): FaceParams {
  const base: FaceParams = {
    eyeOpen: 1, eyeCurve: 0, mouthCurve: 0, mouthOpen: false,
    browTilt: 0, heartEyes: false, dizzy: false, zzz: false,
    question: false, sparkles: false,
  };
  const blink = (t % 3.6) < 0.13 ? 0.08 : 1;
  const bob = Math.sin(t * 2) * 2;

  switch (mood) {
    case 'happy': return { ...base, eyeOpen: 0.7 * blink, eyeCurve: 1, mouthCurve: 1 };
    case 'sad': return { ...base, eyeOpen: 0.8 * blink, browTilt: -1, mouthCurve: -0.8 };
    case 'angry': return { ...base, eyeOpen: 0.9 * blink, browTilt: 1, mouthCurve: -0.6 };
    case 'surprised': return { ...base, eyeOpen: 1.2, mouthOpen: true };
    case 'confused': return { ...base, eyeOpen: 0.9 * blink, browTilt: 0.5, mouthCurve: -0.2, question: true };
    case 'sleepy': return { ...base, eyeOpen: 0.35, mouthCurve: 0, zzz: (Math.floor(t / 1.5) % 2) === 0 };
    case 'excited': return { ...base, eyeOpen: 1.1 * blink, mouthCurve: 1, mouthOpen: true, sparkles: true };
    case 'dizzy': return { ...base, dizzy: true, mouthCurve: -0.3 };
    case 'curious': return { ...base, eyeOpen: blink, question: false, mouthCurve: 0.2 };
    case 'affectionate': return { ...base, heartEyes: true, mouthCurve: 0.8 };
    case 'sleeping': return { ...base, eyeOpen: 0.05, zzz: true };
    default: return { ...base, eyeOpen: blink, mouthCurve: 0.1 };
  }
  void bob;
}
