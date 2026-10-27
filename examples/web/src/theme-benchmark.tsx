import { createRoot } from 'react-dom/client';
import { flushSync } from 'react-dom';
import { TemplateEngine, ComponentRegistry, type RenderNode } from '../../../platform/web/template_engine';
import { DOMRenderer } from '../../../platform/web/dom_renderer';
import { TemplateAssembler } from '../../../platform/web/template_assembler';
import { compileExpression, type JSONValue } from '../../../platform/web/expression';
import { Configuration } from '../../../platform/web/configuration';
import { exampleThemeTokenProvider as provider } from './example-theme';
import fixture from '../../shared/theme.json';
import type { ComponentType } from 'react';
import '../../../platform/web/card.css';

const samples: Record<string, number[]> = {};
const now = () => performance.now();
const frame = () => new Promise<void>((resolve) => requestAnimationFrame(() => resolve()));
const record = (name: string, elapsed: number, i: number) => {
  if (i >= 10) (samples[name] ??= []).push(elapsed);
};
const host = window.document.getElementById('preview')!;
const result = window.document.getElementById('results')!;
const registry = new ComponentRegistry<ComponentType<{ node: RenderNode }>>();
const expressions: string[] = [];

async function run() {
  provider.dark = true;
  provider.scale = 1.25;
  Configuration.refreshTheme();
  const tokens = provider.snapshot();
  function resolve(value: unknown): unknown {
    if (typeof value === 'string' && value.startsWith('${theme.') && value.endsWith('}')) {
      expressions.push(value.slice(2, -1));
      return value
        .slice(8, -1)
        .split('.')
        .reduce((base, key) => (base as Record<string, unknown>)[key], tokens as unknown);
    }
    if (Array.isArray(value)) return value.map(resolve);
    if (value && typeof value === 'object')
      return Object.fromEntries(Object.entries(value).map(([key, v]) => [key, resolve(v)]));
    return value;
  }
  const literal = resolve(fixture);
  const unique = [...new Set(expressions)];
  const compiled = expressions.map(compileExpression);
  for (let i = 0; i < 70; i++) {
    const start = now();
    const functions = unique.map(compileExpression);
    record('compile_theme_unique', now() - start, i);
    if (functions.length !== unique.length) throw Error('compile mismatch');
    const evaluateStart = now();
    for (const evaluate of compiled) evaluate({ theme: tokens as unknown as JSONValue, data: fixture.data });
    record('evaluate_theme_occurrences', now() - evaluateStart, i);
  }
  for (let i = 0; i < 70; i++) {
    for (const [name, source] of (i % 2 === 0
      ? [
          ['expression', fixture],
          ['literal', literal],
        ]
      : [
          ['literal', literal],
          ['expression', fixture],
        ]) as [string, unknown][]) {
      const runtime = new TemplateAssembler();
      runtime.updateTheme(tokens);
      const loadStart = now();
      runtime.load(source);
      record('load_' + name, now() - loadStart, i);
      await frame();
      const root = createRoot(host);
      const start = now();
      let complete = () => {};
      let failure: string | undefined;
      const engine = await new TemplateEngine(
        (store) => {
          const applyStart = now();
          flushSync(() =>
            root.render(
              <DOMRenderer
                store={store}
                registry={registry}
                onAction={() => {}}
                onListWindow={() => {}}
                onError={(error) => {
                  failure = String(error);
                }}
              />,
            ),
          );
          void host.offsetHeight;
          record('apply_layout_' + name, now() - applyStart, i);
          record('ready_' + name, now() - start, i);
          complete();
        },
        (error) => {
          failure = error;
          complete();
        },
      );
      await new Promise<void>((resolve) => {
        complete = resolve;
        engine.load(source, 390);
      });
      if (failure || !host.querySelector('[data-id="theme-title"]')) throw Error(failure ?? 'missing title');
      engine.close();
      flushSync(() => root.unmount());
    }
  }
  const root = createRoot(host);
  let complete = () => {};
  let start = 0,
    iteration = -1,
    phase = '';
  let engine: TemplateEngine;
  engine = await new TemplateEngine(
    (store) => {
      const apply = now();
      flushSync(() =>
        root.render(
          <DOMRenderer
            store={store}
            registry={registry}
            onAction={(handle) => engine.dispatch(handle)}
            onListWindow={() => {}}
            onError={(error) => {
              throw error;
            }}
          />,
        ),
      );
      void host.offsetHeight;
      if (phase) {
        record('apply_layout_' + phase, now() - apply, iteration);
        record('ready_' + phase, now() - start, iteration);
      }
      complete();
    },
    (error) => {
      throw Error(error);
    },
  );
  await new Promise<void>((resolve) => {
    complete = resolve;
    engine.load(fixture, 390);
  });
  await new Promise<void>((resolve) => {
    complete = resolve;
    engine.dispatch(engine.store.get('theme-action')!.value.event!);
  });
  for (const name of ['color', 'font']) {
    phase = name;
    for (let i = 0; i < 70; i++) {
      await frame();
      iteration = i;
      await new Promise<void>((resolve) => {
        complete = resolve;
        start = now();
        if (name === 'color') provider.dark = !provider.dark;
        else provider.scale = provider.scale === 1 ? 1.25 : 1;
        Configuration.refreshTheme();
      });
    }
  }
  if (engine.store.get('theme-counter')!.value.props.text !== '已点击，状态保留') throw Error('lost state');
  const summary = Object.fromEntries(
    Object.entries(samples).map(([name, values]) => {
      const sorted = [...values].sort((a, b) => a - b);
      return [
        name,
        {
          n: values.length,
          p50_ms: sorted[Math.floor(sorted.length / 2)],
          p95_ms: sorted[Math.floor((sorted.length - 1) * 0.95)],
          mean_ms: values.reduce((a, b) => a + b) / values.length,
        },
      ];
    }),
  );
  result.textContent = JSON.stringify(
    {
      platform: navigator.userAgent,
      themeReferences: expressions.length,
      uniqueThemeExpressions: unique.length,
      width: 390,
      ...summary,
    },
    null,
    2,
  );
  result.dataset.complete = 'true';
}
run().catch((error) => {
  result.textContent = String(error.stack ?? error);
  result.dataset.complete = 'error';
});
