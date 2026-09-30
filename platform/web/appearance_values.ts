export interface RadiusLength {
  value: number;
  percent: boolean;
}
export interface CornerRadius {
  horizontal: RadiusLength;
  vertical: RadiusLength;
}
export interface ShadowLayer {
  x: number;
  y: number;
  blur: number;
  spread: number;
  inset: boolean;
  color: string;
}

const items = (value: unknown): unknown[] | null => (value == null ? null : Array.isArray(value) ? value : [value]);
const expand = <T>(values: T[]): T[] | null => {
  if (values.length < 1 || values.length > 4) return null;
  if (values.length === 1) return [values[0], values[0], values[0], values[0]];
  if (values.length === 2) return [values[0], values[1], values[0], values[1]];
  if (values.length === 3) return [values[0], values[1], values[2], values[1]];
  return values;
};
const length = (value: unknown): RadiusLength | null => {
  if (typeof value === 'number' && Number.isFinite(value)) return { value, percent: false };
  if (typeof value === 'string' && /^-?\d+(\.\d+)?%$/.test(value))
    return { value: Number(value.slice(0, -1)), percent: true };
  return null;
};
export function parseCornerRadius(value: unknown): CornerRadius | null {
  if (Array.isArray(value) && value.length === 2) {
    const horizontal = length(value[0]),
      vertical = length(value[1]);
    return horizontal && vertical ? { horizontal, vertical } : null;
  }
  const radius = length(value);
  return radius ? { horizontal: radius, vertical: radius } : null;
}
export function parseCornerRadii(value: unknown): CornerRadius[] | null {
  const values = items(value);
  if (!values) return null;
  const parsed = values.map(parseCornerRadius);
  return parsed.every(Boolean) ? expand(parsed as CornerRadius[]) : null;
}
export function parseEdgeNumbers(value: unknown): number[] | null {
  const values = items(value);
  return values?.every((item) => typeof item === 'number' && Number.isFinite(item)) ? expand(values as number[]) : null;
}
export function parseEdgeStrings(value: unknown): string[] | null {
  const values = items(value);
  return values?.every((item) => typeof item === 'string') ? expand(values as string[]) : null;
}
export const parseOptionalNumber = (value: unknown): number | null =>
  typeof value === 'number' && Number.isFinite(value) ? value : null;
export const parseOptionalString = (value: unknown): string | null => (typeof value === 'string' ? value : null);
export function parseShadowLayers(value: unknown): ShadowLayer[] | null {
  if (!Array.isArray(value)) return null;
  const parsed = value.map((item) => {
    if (
      !Array.isArray(item) ||
      item.length !== 6 ||
      !item.slice(0, 5).every((v) => typeof v === 'number' && Number.isFinite(v)) ||
      typeof item[5] !== 'string'
    )
      return null;
    return {
      x: item[0] as number,
      y: item[1] as number,
      blur: item[2] as number,
      spread: item[3] as number,
      inset: item[4] === 1,
      color: item[5] as string,
    };
  });
  return parsed.every(Boolean) ? (parsed as ShadowLayer[]) : null;
}
