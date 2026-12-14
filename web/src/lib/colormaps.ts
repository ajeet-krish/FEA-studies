export type ColormapKey = 'turbo' | 'viridis' | 'coolwarm';

type RGB = [number, number, number];

const TURBO_STOPS: RGB[] = [
  [0.18995, 0.07176, 0.23217],
  [0.27628, 0.42118, 0.89123],
  [0.13374, 0.72049, 0.85889],
  [0.26473, 0.90392, 0.52560],
  [0.68083, 0.96069, 0.22897],
  [0.97605, 0.78509, 0.14560],
  [0.95870, 0.40988, 0.08824],
  [0.64015, 0.06805, 0.00865],
];

const VIRIDIS_STOPS: RGB[] = [
  [0.26700, 0.00487, 0.32942],
  [0.28233, 0.14093, 0.45752],
  [0.22974, 0.32236, 0.54571],
  [0.16512, 0.47122, 0.55814],
  [0.12873, 0.56327, 0.55123],
  [0.26694, 0.74875, 0.44057],
  [0.62658, 0.85465, 0.22335],
  [0.99325, 0.90616, 0.14394],
];

const COOLWARM_STOPS: RGB[] = [
  [0.22981, 0.29872, 0.75368],
  [0.38300, 0.50900, 0.91700],
  [0.55295, 0.69089, 0.99608],
  [0.86540, 0.86540, 0.86540],
  [0.95665, 0.60383, 0.48499],
  [0.84000, 0.33000, 0.27000],
  [0.70567, 0.01556, 0.15023],
];

function sampleStops(stops: RGB[], tRaw: number): RGB {
  const t = Math.max(0, Math.min(1, Number.isFinite(tRaw) ? tRaw : 0));
  const scaled = t * (stops.length - 1);
  const idx = Math.min(stops.length - 2, Math.floor(scaled));
  const f = scaled - idx;
  const a = stops[idx];
  const b = stops[idx + 1];
  return [
    a[0] + (b[0] - a[0]) * f,
    a[1] + (b[1] - a[1]) * f,
    a[2] + (b[2] - a[2]) * f,
  ];
}

export function sampleColormap(map: ColormapKey, t: number): RGB {
  if (map === 'viridis') return sampleStops(VIRIDIS_STOPS, t);
  if (map === 'coolwarm') return sampleStops(COOLWARM_STOPS, t);
  return sampleStops(TURBO_STOPS, t);
}

export function colormapGradientCss(map: ColormapKey): string {
  const steps = 12;
  const parts: string[] = [];
  for (let i = 0; i <= steps; i++) {
    const t = i / steps;
    const [r, g, b] = sampleColormap(map, t);
    parts.push(`rgb(${Math.round(r * 255)}, ${Math.round(g * 255)}, ${Math.round(b * 255)}) ${(t * 100).toFixed(1)}%`);
  }
  return `linear-gradient(90deg, ${parts.join(', ')})`;
}
