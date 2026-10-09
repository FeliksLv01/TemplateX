import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const root = resolve(dirname(fileURLToPath(import.meta.url)), '../..');
const { build } = await import(resolve(root, 'examples/web/node_modules/vite/dist/node/index.js'));
const { default: react } = await import(resolve(root, 'examples/web/node_modules/@vitejs/plugin-react/dist/index.js'));
await build({
  configFile: false,
  root: resolve(root, 'examples/web'),
  plugins: [react()],
  resolve: { dedupe: ['react', 'react-dom'] },
  build: {
    outDir: resolve(root, 'out/theme-benchmark-web'),
    emptyOutDir: true,
    rollupOptions: { input: resolve(root, 'examples/web/theme-benchmark.html') },
  },
});
