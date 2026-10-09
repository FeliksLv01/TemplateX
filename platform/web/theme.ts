export interface ThemeFont {
  fontSize: number;
  fontWeight: number;
  lineHeight?: number;
}
export interface ThemeTokens {
  color: Record<string, string>;
  font: Record<string, ThemeFont>;
}
export interface ThemeTokenProvider {
  snapshot(): ThemeTokens;
}
const object = (v: unknown): v is Record<string, any> => !!v && typeof v === 'object' && !Array.isArray(v);
export function validateThemeTokens(value: unknown): asserts value is ThemeTokens {
  if (!object(value) || Object.keys(value).some((key) => !['color', 'font'].includes(key)))
    throw Error('theme requires color and font maps');
  for (const group of ['color', 'font']) {
    if (!object(value[group]) || Object.keys(value[group]).length > 256) throw Error('invalid theme token map');
    for (const [name, token] of Object.entries(value[group])) {
      if (!name || name.length > 64) throw Error('invalid theme token name');
      if (group === 'color') {
        if (typeof token !== 'string' || !/^#[0-9a-f]{6}([0-9a-f]{2})?$/i.test(token))
          throw Error('invalid theme color');
      } else {
        if (!object(token) || Object.keys(token).some((key) => !['fontSize', 'fontWeight', 'lineHeight'].includes(key)))
          throw Error('invalid theme font');
        if (
          !Number.isFinite(token.fontSize) ||
          token.fontSize < 1 ||
          token.fontSize > 256 ||
          !Number.isInteger(token.fontWeight) ||
          token.fontWeight < 100 ||
          token.fontWeight > 900 ||
          token.fontWeight % 100 !== 0 ||
          (token.lineHeight !== undefined &&
            (!Number.isFinite(token.lineHeight) || token.lineHeight < 0 || token.lineHeight > 512))
        )
          throw Error('invalid theme font metrics');
      }
    }
  }
}
let provider: ThemeTokenProvider | null = null;
let tokens: ThemeTokens = { color: {}, font: {} };
const listeners = new Set<(tokens: ThemeTokens) => void>();
/** One configuration per JS realm. Hosts synchronize Electron renderer processes. */
export const TemplateXConfiguration = {
  configure(configuration: { themeTokenProvider: ThemeTokenProvider | null }) {
    const next = configuration.themeTokenProvider?.snapshot() ?? { color: {}, font: {} };
    validateThemeTokens(next);
    const copy = structuredClone(next);
    provider = configuration.themeTokenProvider;
    tokens = copy;
    for (const listener of [...listeners]) listener(structuredClone(tokens));
  },
  refreshTheme() {
    this.configure({ themeTokenProvider: provider });
  },
};
export function currentTheme(): ThemeTokens {
  return structuredClone(tokens);
}
export function observeTheme(listener: (tokens: ThemeTokens) => void): () => void {
  listeners.add(listener);
  return () => listeners.delete(listener);
}
