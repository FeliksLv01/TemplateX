import themes from '../../shared/example-theme.json';
import { TemplateXConfiguration, type ThemeTokenProvider, type ThemeTokens } from '../../../platform/web/theme';
export const exampleThemeTokenProvider: ThemeTokenProvider & { dark: boolean; scale: number } = {
  dark: false,
  scale: 1,
  snapshot(): ThemeTokens {
    const base = this.dark ? themes.dark : themes.light;
    return {
      color: { ...base.color },
      font: Object.fromEntries(
        Object.entries(base.font).map(([key, font]) => [
          key,
          {
            ...font,
            fontSize: font.fontSize * this.scale,
            lineHeight: font.lineHeight * this.scale,
          },
        ]),
      ),
    };
  },
};
TemplateXConfiguration.configure({ themeTokenProvider: exampleThemeTokenProvider });
export function toggleExampleTheme() {
  exampleThemeTokenProvider.dark = !exampleThemeTokenProvider.dark;
  TemplateXConfiguration.refreshTheme();
}
export function toggleExampleFontSize() {
  exampleThemeTokenProvider.scale = exampleThemeTokenProvider.scale === 1 ? 1.25 : 1;
  TemplateXConfiguration.refreshTheme();
}
