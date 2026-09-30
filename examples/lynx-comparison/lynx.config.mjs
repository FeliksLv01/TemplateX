import { defineConfig } from '@lynx-js/rspeedy';
import { pluginReactLynx } from '@lynx-js/react-rsbuild-plugin';
import { pluginQRCode } from '@lynx-js/qrcode-rsbuild-plugin';

export default defineConfig({
  source: { entry: './index.tsx' },
  plugins: [pluginReactLynx(), pluginQRCode()],
});
