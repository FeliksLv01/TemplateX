import type { JSONValue } from './expression';

export const webOverlayStyleNames = ['display', 'position', 'top', 'right', 'bottom', 'left', 'opacity'];

export function validateWebOverlayStyle(name: string, value: JSONValue): JSONValue {
  if (!webOverlayStyleNames.includes(name)) return value;
  const valid =
    name === 'display'
      ? value === 'flex' || value === 'none'
      : name === 'position'
        ? value === 'relative' || value === 'absolute'
        : typeof value === 'number' &&
          Number.isFinite(value) &&
          (name === 'opacity' ? value >= 0 && value <= 1 : value >= -10000 && value <= 10000);
  if (!valid) throw Error(`style.${name} has an invalid overlay value`);
  return value;
}
