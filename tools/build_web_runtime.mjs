import { build } from '../examples/web/node_modules/vite/dist/node/index.js';
import ts from '../examples/web/node_modules/typescript/lib/typescript.js';
import { mkdir, writeFile, cp, mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';

// Produce a standalone consumable package; do not copy engine source into demos.
const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const output = process.argv[2];
if (!output) throw Error('Usage: node tools/build_web_runtime.mjs <output-directory>');
const destination = resolve(output);
const staging = await mkdtemp(resolve(tmpdir(), 'templatex-web-'));
try {
  await build({
    configFile: false,
    root,
    build: {
      outDir: staging,
      emptyOutDir: false,
      minify: true,
      lib: {
        entry: {
          index: resolve(root, 'tools/web-runtime-entry.ts'),
          expression: resolve(root, 'platform/web/expression.ts'),
        },
        formats: ['es'],
        fileName: (_format, name) => `${name}.js`,
        cssFileName: 'style',
      },
      rollupOptions: { external: (id) => /^(react|react-dom)(\/|$)/.test(id), output: { chunkFileNames: '[name].js' } },
    },
    esbuild: { jsx: 'automatic' },
  });
  const program = ts.createProgram([resolve(root, 'tools/web-runtime-entry.ts')], {
    target: ts.ScriptTarget.ES2022,
    module: ts.ModuleKind.ESNext,
    moduleResolution: ts.ModuleResolutionKind.Bundler,
    jsx: ts.JsxEmit.ReactJSX,
    strict: true,
    skipLibCheck: true,
    esModuleInterop: true,
    declaration: true,
    emitDeclarationOnly: true,
    rootDir: root,
    outDir: resolve(staging, 'types'),
    paths: {
      react: [resolve(root, 'examples/web/node_modules/@types/react')],
      'react/*': [resolve(root, 'examples/web/node_modules/@types/react/*')],
      'react-dom': [resolve(root, 'examples/web/node_modules/@types/react-dom')],
    },
  });
  const diagnostics = ts.getPreEmitDiagnostics(program);
  if (diagnostics.length)
    throw Error(
      ts.formatDiagnosticsWithColorAndContext(diagnostics, {
        getCanonicalFileName: (file) => file,
        getCurrentDirectory: () => root,
        getNewLine: () => '\n',
      }),
    );
  if (program.emit().emitSkipped) throw Error('Declaration generation failed');
  await cp(resolve(root, 'examples/shared'), resolve(staging, 'examples'), { recursive: true });
  await writeFile(
    resolve(staging, 'package.json'),
    JSON.stringify(
      {
        name: '@templatex/web-runtime',
        version: '0.1.0',
        private: true,
        type: 'module',
        main: './index.js',
        types: './types/tools/web-runtime-entry.d.ts',
        exports: {
          '.': { types: './types/tools/web-runtime-entry.d.ts', import: './index.js' },
          './expression': { types: './types/platform/web/expression.d.ts', import: './expression.js' },
          './style.css': './style.css',
          './examples/*': './examples/*',
        },
        peerDependencies: { react: '>=18', 'react-dom': '>=18' },
        templatexSourceRevision: execFileSync('git', ['rev-parse', 'HEAD'], { cwd: root, encoding: 'utf8' }).trim(),
        templatexSourceDirty:
          execFileSync('git', ['status', '--porcelain', '--', 'platform/web', 'tools/web-runtime-entry.ts'], {
            cwd: root,
            encoding: 'utf8',
          }).trim().length > 0,
      },
      null,
      2,
    ) + '\n',
  );
  await mkdir(destination, { recursive: true });
  await cp(staging, destination, { recursive: true });
  console.log(`Web runtime package exported to ${destination}`);
} finally {
  await rm(staging, { recursive: true, force: true });
}
