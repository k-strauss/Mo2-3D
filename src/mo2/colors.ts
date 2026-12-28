import type { RGB } from './types';

let colorCanvasCtx: CanvasRenderingContext2D | null = null;

function getCtx(): CanvasRenderingContext2D | null {
  if (typeof document === 'undefined') return null;
  if (!colorCanvasCtx) {
    const c = document.createElement('canvas');
    c.width = 1;
    c.height = 1;
    colorCanvasCtx = c.getContext('2d');
  }
  return colorCanvasCtx;
}

const FALLBACK_COLORS: Record<string, RGB> = {
  black: [0, 0, 0],
  white: [255, 255, 255],
  red: [255, 0, 0],
  green: [0, 128, 0],
  blue: [0, 0, 255],
  yellow: [255, 255, 0],
  orange: [255, 165, 0],
  purple: [128, 0, 128],
  pink: [255, 192, 203],
  gray: [128, 128, 128],
  grey: [128, 128, 128],
  cyan: [0, 255, 255],
  magenta: [255, 0, 255],
  tan: [210, 180, 140],
  deepskyblue: [0, 191, 255],
  brown: [165, 42, 42],
  gold: [255, 215, 0],
  silver: [192, 192, 192],
  navy: [0, 0, 128],
  lime: [0, 255, 0],
  teal: [0, 128, 128],
  violet: [238, 130, 238],
  indigo: [75, 0, 130],
  coral: [255, 127, 80],
  salmon: [250, 128, 114],
  skyblue: [135, 206, 235],
};

export function parseColor(value: string): RGB {
  const raw = value.trim().replace(/^"(.*)"$/, '$1');
  if (!raw) throw new Error('couleur inconnue : ' + value);

  const rgbMatch = /^rgb\s*\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)$/i.exec(raw);
  if (rgbMatch) {
    const r = Number(rgbMatch[1]);
    const g = Number(rgbMatch[2]);
    const b = Number(rgbMatch[3]);
    if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
      return [r, g, b];
    }
    throw new Error('chaque valeur RGB doit etre entre 0 et 255');
  }

  const hex3 = /^#([0-9a-f]{3})$/i.exec(raw);
  if (hex3) {
    const [r, g, b] = hex3[1].split('').map((ch) => parseInt(ch + ch, 16));
    return [r, g, b];
  }

  const hex6 = /^#([0-9a-f]{6})$/i.exec(raw);
  if (hex6) {
    const v = hex6[1];
    return [parseInt(v.slice(0, 2), 16), parseInt(v.slice(2, 4), 16), parseInt(v.slice(4, 6), 16)];
  }

  const lower = raw.toLowerCase();
  if (lower in FALLBACK_COLORS) {
    return [...FALLBACK_COLORS[lower]] as RGB;
  }

  const ctx = getCtx();
  if (ctx) {
    const sentinel = '#010203';
    ctx.fillStyle = sentinel;
    ctx.fillStyle = raw;
    if (ctx.fillStyle !== sentinel || lower === sentinel) {
      const normalized = ctx.fillStyle;
      const m6 = /^#([0-9a-f]{6})$/i.exec(normalized);
      if (m6) {
        const v = m6[1];
        return [parseInt(v.slice(0, 2), 16), parseInt(v.slice(2, 4), 16), parseInt(v.slice(4, 6), 16)];
      }
      const mRgb = /^rgba?\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)/i.exec(normalized);
      if (mRgb) {
        return [Number(mRgb[1]), Number(mRgb[2]), Number(mRgb[3])];
      }
    }
  }

  throw new Error('couleur inconnue : ' + value);
}

export function rgbToCss(rgb: RGB, alpha = 1): string {
  const [r, g, b] = rgb;
  if (alpha >= 1) return `rgb(${r}, ${g}, ${b})`;
  return `rgba(${r}, ${g}, ${b}, ${Math.max(0, Math.min(1, alpha))})`;
}

export function rgbToHex(rgb: RGB): string {
  return (
    '#' +
    rgb
      .map((c) =>
        Math.max(0, Math.min(255, Math.round(c)))
          .toString(16)
          .padStart(2, '0')
      )
      .join('')
  );
}

export function tintColor(rgb: RGB, factor: number): RGB {
  return [
    Math.max(0, Math.min(255, Math.round(rgb[0] * factor))),
    Math.max(0, Math.min(255, Math.round(rgb[1] * factor))),
    Math.max(0, Math.min(255, Math.round(rgb[2] * factor))),
  ];
}
