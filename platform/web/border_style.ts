import type { CornerRadius, RadiusLength } from './appearance_values';
import type { GeneratedNodeProperties } from './generated_node_properties';

const px = (value: RadiusLength) => (value.percent ? `${value.value}%` : `${value.value}px`);
const corner = (value: CornerRadius) =>
  value.horizontal.value === value.vertical.value && value.horizontal.percent === value.vertical.percent
    ? px(value.horizontal)
    : `${px(value.horizontal)} ${px(value.vertical)}`;
const cssList = (values: (number | string)[], format: (value: number | string) => string) =>
  values.map(format).join(' ');

export function applyBorderStyle(host: HTMLElement, style: GeneratedNodeProperties) {
  if (style.borderRadius) {
    const horizontal = style.borderRadius.map((value) => px(value.horizontal));
    const vertical = style.borderRadius.map((value) => px(value.vertical));
    host.style.borderRadius =
      horizontal.join(' ') +
      (horizontal.some((value, index) => value !== vertical[index]) ? ` / ${vertical.join(' ')}` : '');
  }
  const corners: [string, CornerRadius | null][] = [
    ['borderTopLeftRadius', style.borderTopLeftRadius],
    ['borderTopRightRadius', style.borderTopRightRadius],
    ['borderBottomRightRadius', style.borderBottomRightRadius],
    ['borderBottomLeftRadius', style.borderBottomLeftRadius],
  ];
  for (const [name, value] of corners)
    if (value)
      host.style.setProperty(
        name.replace(/[A-Z]/g, (letter) => '-' + letter.toLowerCase()),
        corner(value),
      );
  if (style.borderWidth) host.style.borderWidth = cssList(style.borderWidth, (value) => `${value}px`);
  if (style.borderColor) host.style.borderColor = style.borderColor.join(' ');
  if (style.borderStyle) host.style.borderStyle = style.borderStyle.join(' ');
  else if (
    style.borderWidth ||
    [style.borderTopWidth, style.borderRightWidth, style.borderBottomWidth, style.borderLeftWidth].some(
      (value) => value !== null,
    )
  )
    host.style.borderStyle = 'solid';
  const sides: [string, number | null, string | null, string | null][] = [
    ['top', style.borderTopWidth, style.borderTopColor, style.borderTopStyle],
    ['right', style.borderRightWidth, style.borderRightColor, style.borderRightStyle],
    ['bottom', style.borderBottomWidth, style.borderBottomColor, style.borderBottomStyle],
    ['left', style.borderLeftWidth, style.borderLeftColor, style.borderLeftStyle],
  ];
  for (const [side, width, color, line] of sides) {
    if (width !== null) host.style.setProperty(`border-${side}-width`, `${width}px`);
    if (color !== null) host.style.setProperty(`border-${side}-color`, color);
    if (line !== null) host.style.setProperty(`border-${side}-style`, line);
  }
}

export function isBorderStyleKey(key: string) {
  return (
    key === 'borderRadius' ||
    key === 'borderWidth' ||
    key === 'borderColor' ||
    key === 'borderStyle' ||
    /^border(Top|Right|Bottom|Left)(Radius|Width|Color|Style)$/.test(key) ||
    /^border(TopLeft|TopRight|BottomRight|BottomLeft)Radius$/.test(key)
  );
}
