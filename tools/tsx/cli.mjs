import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { basename, join, resolve } from 'node:path';
import { parseArgs } from 'node:util';
import { compile } from './src/compiler.mjs';

const here = import.meta.dirname;
function check(input, temp, rootDir = resolve(input, '..')) {
  const project = join(temp, 'tsconfig.json');
  writeFileSync(
    project,
    JSON.stringify({
      extends: join(here, 'tsconfig.json'),
      files: [join(here, 'types/templatex.d.ts'), input],
      include: [],
      compilerOptions: { rootDir },
    }),
  );
  execFileSync(join(here, 'node_modules/.bin/tsc'), ['-p', project, '--pretty', 'false'], { stdio: 'inherit' });
}

function run() {
  const { values, positionals } = parseArgs({
    allowPositionals: true,
    options: {
      output: { type: 'string', short: 'o' },
      txb: { type: 'string' },
      'emit-manifest': { type: 'string' },
      compiler: { type: 'string' },
      'no-typecheck': { type: 'boolean' },
    },
  });
  if (positionals.length !== 1 || !values.output || (values.compiler && !values.txb)) {
    throw Error(
      'Usage: node cli.mjs <input.tsx> -o <output.json> [--txb <output.txb>] [--emit-manifest <manifest.json>] [--compiler <path>] [--no-typecheck]',
    );
  }
  const input = resolve(positionals[0]);
  const paths = [
    input,
    values.output,
    ...(values.txb ? [values.txb] : []),
    ...(values['emit-manifest'] ? [values['emit-manifest']] : []),
  ].map((p) => resolve(p));
  if (new Set(paths).size !== paths.length) throw Error('Input and output paths must be distinct');
  const temp = mkdtempSync(join(tmpdir(), 'templatex-tsx-'));
  try {
    if (!values['no-typecheck']) check(input, temp);
    let source = readFileSync(input, 'utf8');
    const checks = new Map();
    let externalManifests = [];
    const compiled = compile(source, input, {
      interpolation(n) {
        checks.set(n.start, n.end);
      },
      onExternalManifests(manifests) {
        externalManifests = manifests;
      },
    });
    // Core concat accepts strings only. Check each dynamic substitution in its lexical scope.
    if (!values['no-typecheck'] && checks.size) {
      const edits = [];
      for (const [start, end] of checks) edits.push([start, '(('], [end, ') satisfies string)']);
      for (const [offset, text] of edits.sort((a, b) => b[0] - a[0]))
        source = source.slice(0, offset) + text + source.slice(offset);
      const copy = join(temp, basename(input));
      writeFileSync(copy, source);
      try {
        check(copy, temp);
      } catch {
        throw Error(
          input + ': Dynamic template string substitutions must be strings. Format numeric data in the host.',
        );
      }
    }
    const json = JSON.stringify(compiled, null, 2) + '\n';
    if (values.txb) {
      const staged = join(temp, 'template.json');
      writeFileSync(staged, json);
      execFileSync(
        resolve(values.compiler ?? join(here, '../../out/cmake/host/bin/templatex_compiler')),
        [staged, values.txb],
        { stdio: 'inherit' },
      );
    }
    if (values['emit-manifest']) {
      writeFileSync(values['emit-manifest'], JSON.stringify(externalManifests, null, 2) + '\n');
    }
    writeFileSync(values.output, json);
  } finally {
    rmSync(temp, { recursive: true, force: true });
  }
}
try {
  run();
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
