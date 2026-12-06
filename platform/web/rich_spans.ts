import type { RichSpan, RichSpans } from '../../catalog/shared/types';
export type { RichSpans };
const textFields = new Set([
  'type',
  'text',
  'color',
  'backgroundColor',
  'fontSize',
  'fontWeight',
  'borderRadius',
  'italic',
  'underline',
  'strikethrough',
  'action',
]);
const imageFields = new Set(['type', 'url', 'width', 'height', 'align', 'marginLeft', 'marginRight', 'action']);
function valid(span: unknown): span is RichSpan {
  if (!span || typeof span !== 'object') return false;
  const s = span as Record<string, unknown>;
  const image = s.type === 'image';
  if (
    image
      ? typeof s.url !== 'string' || s.width === undefined || s.height === undefined
      : s.type !== 'text' || typeof s.text !== 'string'
  )
    return false;
  return Object.entries(s).every(([key, value]) => {
    if (!(image ? imageFields : textFields).has(key)) return false;
    if (['italic', 'underline', 'strikethrough'].includes(key)) return typeof value === 'boolean';
    if (key === 'align') return typeof value === 'string' && ['baseline', 'center', 'top', 'bottom'].includes(value);
    if (['color', 'backgroundColor'].includes(key))
      return typeof value === 'string' && /^#([0-9a-f]{6}|[0-9a-f]{8})$/i.test(value);
    if (key === 'fontWeight') return typeof value === 'number' && value >= 100 && value <= 900 && value % 100 === 0;
    if (['width', 'height', 'fontSize', 'marginLeft', 'marginRight', 'borderRadius'].includes(key))
      return (
        typeof value === 'number' &&
        Number.isFinite(value) &&
        value >= 0 &&
        value <= 10000 &&
        (key !== 'fontSize' || (value >= 1 && value <= 256))
      );
    return typeof value === 'string';
  });
}
export function parseRichSpans(value: unknown): RichSpans | null {
  return Array.isArray(value) && value.every(valid) ? value : null;
}
