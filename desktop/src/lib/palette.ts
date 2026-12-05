export interface Palette {
  tone: string;
  toneInk: string;
  mid: string;
  midInk: string;
  deep: string;
  deepInk: string;
  accent: string;
  accentInk: string;
}

type Rgb = [number, number, number];

interface Cluster {
  rgb: Rgb;
  count: number;
  s: number;
  l: number;
}

const INK: Rgb = [22, 19, 16];
const PAPER: Rgb = [244, 239, 227];
const SAMPLE_W = 64;
const SAMPLE_H = 48;
const FRAME_RATIO = 4 / 3;

function clamp(value: number, low: number, high: number): number {
  return Math.min(high, Math.max(low, value));
}

function toHsl([r, g, b]: Rgb): [number, number, number] {
  const [rn, gn, bn] = [r / 255, g / 255, b / 255];
  const max = Math.max(rn, gn, bn);
  const min = Math.min(rn, gn, bn);
  const l = (max + min) / 2;
  if (max === min) {
    return [0, 0, l];
  }
  const d = max - min;
  const s = l > 0.5 ? d / (2 - max - min) : d / (max + min);
  let h = (rn - gn) / d + 4;
  if (max === rn) {
    h = (gn - bn) / d + (gn < bn ? 6 : 0);
  } else if (max === gn) {
    h = (bn - rn) / d + 2;
  }
  return [h * 60, s, l];
}

function fromHsl(h: number, s: number, l: number): Rgb {
  const a = s * Math.min(l, 1 - l);
  const f = (n: number) => {
    const k = (n + h / 30) % 12;
    return Math.round((l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1))) * 255);
  };
  return [f(0), f(8), f(4)];
}

function tune(rgb: Rgb, saturation: [number, number], lightness: [number, number]): Rgb {
  const [h, s, l] = toHsl(rgb);
  return fromHsl(h, clamp(s, saturation[0], saturation[1]), clamp(l, lightness[0], lightness[1]));
}

function luminance(rgb: Rgb): number {
  const channel = (v: number) => {
    const c = v / 255;
    return c <= 0.03928 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4;
  };
  return 0.2126 * channel(rgb[0]) + 0.7152 * channel(rgb[1]) + 0.0722 * channel(rgb[2]);
}

function contrast(a: Rgb, b: Rgb): number {
  const [hi, lo] = [luminance(a), luminance(b)].sort((x, y) => y - x);
  return (hi + 0.05) / (lo + 0.05);
}

function inkFor(background: Rgb): Rgb {
  return contrast(background, INK) >= contrast(background, PAPER) ? INK : PAPER;
}

function css([r, g, b]: Rgb): string {
  return `rgb(${r} ${g} ${b})`;
}

function distance(a: Rgb, b: Rgb): number {
  return Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

function clusters(data: Uint8ClampedArray): Cluster[] {
  const bins = new Map<number, { count: number; r: number; g: number; b: number }>();
  for (let i = 0; i < data.length; i += 4) {
    if (data[i + 3] < 128) {
      continue;
    }
    const key = ((data[i] >> 4) << 8) | ((data[i + 1] >> 4) << 4) | (data[i + 2] >> 4);
    const bin = bins.get(key) ?? { count: 0, r: 0, g: 0, b: 0 };
    bin.count += 1;
    bin.r += data[i];
    bin.g += data[i + 1];
    bin.b += data[i + 2];
    bins.set(key, bin);
  }

  const merged: { rgb: Rgb; count: number }[] = [];
  for (const bin of [...bins.values()].sort((a, b) => b.count - a.count)) {
    const rgb: Rgb = [bin.r / bin.count, bin.g / bin.count, bin.b / bin.count];
    const near = merged.find((m) => distance(m.rgb, rgb) < 26);
    if (!near) {
      merged.push({ rgb, count: bin.count });
      continue;
    }
    const total = near.count + bin.count;
    near.rgb = [0, 1, 2].map((i) => (near.rgb[i] * near.count + rgb[i] * bin.count) / total) as Rgb;
    near.count = total;
  }

  return merged
    .sort((a, b) => b.count - a.count)
    .map(({ rgb, count }) => {
      const rounded = rgb.map(Math.round) as Rgb;
      const [, s, l] = toHsl(rounded);
      return { rgb: rounded, count, s, l };
    });
}

function build(tone: Rgb, mid: Rgb, deep: Rgb, accent: Rgb): Palette {
  return {
    tone: css(tone),
    toneInk: css(inkFor(tone)),
    mid: css(mid),
    midInk: css(inkFor(mid)),
    deep: css(deep),
    deepInk: css(inkFor(deep)),
    accent: css(accent),
    accentInk: css(inkFor(accent)),
  };
}

const SAND: Rgb = [217, 204, 171];
const SAGE: Rgb = [140, 152, 128];
const ASPHALT: Rgb = [44, 42, 36];
const LOWRIDER: Rgb = [200, 100, 44];

export const DEFAULT_PALETTE: Palette = build(SAND, SAGE, ASPHALT, LOWRIDER);

export function paletteFrom(data: Uint8ClampedArray): Palette {
  const all = clusters(data);
  const total = all.reduce((sum, c) => sum + c.count, 0);
  if (total === 0) {
    return DEFAULT_PALETTE;
  }
  const share = (c: Cluster) => c.count / total;

  const tone = all.find((c) => c.l > 0.45 && c.s < 0.55) ?? all[0];
  const accent = all
    .filter((c) => c.s > 0.3 && c.l > 0.18 && c.l < 0.82 && share(c) > 0.004 && distance(c.rgb, tone.rgb) > 70)
    .sort((a, b) => b.count * b.s ** 2 - a.count * a.s ** 2)[0];
  const mid = all.find(
    (c) =>
      c !== tone &&
      c.s < 0.5 &&
      c.l > 0.22 &&
      c.l < 0.8 &&
      share(c) > 0.03 &&
      distance(c.rgb, tone.rgb) > 50 &&
      (!accent || distance(c.rgb, accent.rgb) > 70),
  );
  const deep = all.find((c) => c.l < 0.3 && share(c) > 0.01);

  const toneRgb = tune(tone.rgb, [0, 0.45], [0.66, 0.86]);
  const toneL = toHsl(toneRgb)[2];
  const midBase = mid?.rgb ?? tone.rgb;
  let midRgb = tune(midBase, [0.08, 0.5], [0.36, 0.62]);
  if (Math.abs(toHsl(midRgb)[2] - toneL) < 0.16) {
    const target = toneL - 0.26;
    midRgb = tune(midBase, [0.08, 0.5], [target, target]);
  }
  const deepRgb = tune(deep?.rgb ?? tone.rgb, [0, 0.3], [0.1, 0.17]);
  const accentRgb = accent ? tune(accent.rgb, [0.5, 0.85], [0.42, 0.56]) : LOWRIDER;
  return build(toneRgb, midRgb, deepRgb, accentRgb);
}

export async function extractPalette(url: string): Promise<Palette> {
  const image = new Image();
  image.src = url;
  await image.decode();
  const canvas = document.createElement("canvas");
  canvas.width = SAMPLE_W;
  canvas.height = SAMPLE_H;
  const context = canvas.getContext("2d", { willReadFrequently: true });
  if (!context) {
    return DEFAULT_PALETTE;
  }
  const { naturalWidth: w, naturalHeight: h } = image;
  const sw = w / h > FRAME_RATIO ? h * FRAME_RATIO : w;
  const sh = w / h > FRAME_RATIO ? h : w / FRAME_RATIO;
  context.drawImage(image, (w - sw) / 2, (h - sh) / 2, sw, sh, 0, 0, SAMPLE_W, SAMPLE_H);
  return paletteFrom(context.getImageData(0, 0, SAMPLE_W, SAMPLE_H).data);
}
