import assert from 'node:assert/strict';
import { cp, mkdir, mkdtemp, readFile, realpath, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { resolve, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { execFileSync } from 'node:child_process';
import { build, preview } from '../examples/web/node_modules/vite/dist/node/index.js';
import { chromium } from '../examples/web/node_modules/playwright/index.mjs';

const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
if (!process.argv[2]) throw Error('Usage: node tools/test_web_package.mjs <exported-package-directory>');
const output = resolve(process.argv[2]);
const consumer = await realpath(await mkdtemp(resolve(tmpdir(), 'templatex-web-consumer-')));
let server, browser;
try {
  const modules = resolve(consumer, 'node_modules');
  await mkdir(resolve(modules, '@templatex'), { recursive: true });
  await cp(output, resolve(modules, '@templatex/web-runtime'), { recursive: true });
  // Copy only peer/type dependencies, never TemplateX source or source aliases.
  for (const name of ['react', 'react-dom', 'scheduler', '@types/react', '@types/react-dom', 'csstype']) {
    await cp(resolve(root, 'examples/web/node_modules', name), resolve(modules, name), { recursive: true });
  }
  await writeFile(resolve(consumer, 'package.json'), '{"private":true,"type":"module"}');
  await writeFile(
    resolve(consumer, 'index.html'),
    '<div id="root"></div><script type="module" src="/main.tsx"></script>',
  );
  await writeFile(
    resolve(consumer, 'main.tsx'),
    `
import { StrictMode, createRef } from 'react';
import { createRoot } from 'react-dom/client';
import { TemplateView, TemplateEngine, A2UIAdapter, ComponentRegistry, Configuration, browserImageLoader, type TemplateViewHandle, type ThemeTokenProvider, type ImageLoader, type LogCallback, type RenderNode, type RenderSnapshot } from '@templatex/web-runtime';
import { compileExpression, type JSONValue, type ExpressionResult } from '@templatex/web-runtime/expression';
import '@templatex/web-runtime/style.css';
const theme: ThemeTokenProvider = {snapshot:()=>({color:{},font:{body:{fontSize:14,fontWeight:400}}})};
Configuration.configure({themeTokenProvider:theme});
const loader: ImageLoader = browserImageLoader;
const logger: LogCallback = () => {};
const inspect = (snapshot: RenderSnapshot): RenderNode => snapshot.root;
const value: JSONValue = {data:{title:'Expression'}};
const evaluated: ExpressionResult = compileExpression('data.title')(value as Record<string,JSONValue>);
const isolated = new TemplateEngine(()=>{},message=>{throw Error(message);});
isolated.setLogCallback(logger); isolated.close();
void loader; void inspect; void evaluated;
const view = createRef<TemplateViewHandle>();
const template = {template:{root:{id:'root',type:'Column',children:[
  {id:'title',type:'Text',props:{text:'\u0024{data.title}'}},
  {id:'button',type:'Button',props:{text:'Change'},events:{press:{action:'set',params:{title:'Tapped'}}}}
]}},data:{title:'Standalone'}};
createRoot(document.getElementById('root')!).render(<StrictMode><TemplateView ref={view} template={template}
  onError={message=>{document.body.dataset.error=message;}} /></StrictMode>);
Object.assign(window,{view});
void TemplateEngine; void A2UIAdapter; void ComponentRegistry;
`,
  );
  await writeFile(
    resolve(consumer, 'tsconfig.json'),
    JSON.stringify({
      compilerOptions: {
        target: 'ES2022',
        module: 'ESNext',
        moduleResolution: 'Bundler',
        jsx: 'react-jsx',
        strict: true,
        skipLibCheck: false,
        noEmit: true,
        lib: ['ES2022', 'DOM'],
        esModuleInterop: true,
      },
      include: ['main.tsx'],
    }),
  );
  execFileSync(process.execPath, [resolve(root, 'examples/web/node_modules/typescript/bin/tsc'), '-p', consumer], {
    stdio: 'inherit',
  });
  const entry = await import(pathToFileURL(resolve(modules, '@templatex/web-runtime/index.js')));
  for (const key of ['TemplateView', 'TemplateEngine', 'DOMRenderer', 'A2UIAdapter', 'ComponentRegistry'])
    assert.ok(key in entry, key);
  for (const key of [
    'createEngine',
    'Engine',
    'TXView',
    'TXTemplateEngine',
    'TXDOMRenderer',
    'TXComponentRegistry',
    'TXConfiguration',
    'TemplateRender',
  ])
    assert.ok(!(key in entry), key);
  const manifest = JSON.parse(await readFile(resolve(modules, '@templatex/web-runtime/package.json'), 'utf8'));
  assert.ok(manifest.exports['.'].types.includes('platform/web/index.d.ts'));
  await build({ configFile: false, root: consumer, esbuild: { jsx: 'automatic' }, build: { outDir: 'dist' } });
  server = await preview({ configFile: false, root: consumer, preview: { host: '127.0.0.1', port: 0 } });
  browser = await chromium.launch({ channel: 'chrome' });
  const page = await browser.newPage();
  const errors = [];
  page.on('pageerror', (error) => errors.push(error.message));
  await page.goto(server.resolvedUrls.local[0]);
  await page.locator('[data-id="title"]').filter({ hasText: 'Standalone' }).waitFor();
  await page.locator('[data-id="button"]').click();
  await page.locator('[data-id="title"]').filter({ hasText: 'Tapped' }).waitFor();
  await page.evaluate(() => window.view.current.updateData({ title: 'Updated' }));
  await page.locator('[data-id="title"]').filter({ hasText: 'Updated' }).waitFor();
  await page.evaluate(() => window.view.current.close());
  await page.locator('[data-id="title"]').waitFor({ state: 'detached' });
  assert.equal(await page.evaluate(() => window.view.current.isClosed), true);
  assert.equal(await page.evaluate(() => document.body.dataset.error), undefined);
  assert.deepEqual(errors, []);
  console.log(
    'PASS isolated Web package: declarations, exports, production bundle, StrictMode, render, click, update and close',
  );
} finally {
  await browser?.close();
  await new Promise((resolve) => (server ? server.httpServer.close(resolve) : resolve()));
  await rm(consumer, { recursive: true, force: true });
}
