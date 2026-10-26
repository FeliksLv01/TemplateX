import themeSample from '../../shared/theme.json';
import exampleThemes from '../../shared/example-theme.json';
import { DocumentRuntime } from '../../../platform/web/document_runtime';
import card from '../../shared/card.json';
import typedList from '../../shared/typed-list.json';

export function runIncrementalTests() {
  let assertions = 0;
  const check = (condition: unknown, message: string) => {
    assertions++;
    if (!condition) throw Error(message);
  };
  const runtime = new DocumentRuntime();
  runtime.load(card);
  const internal = runtime as unknown as {
    buildDocument: (preserve: boolean, rebuild?: Set<string>) => unknown;
    nodes: Map<string, object>;
  };
  const original = internal.buildDocument;
  internal.buildDocument = () => {
    throw Error('ordinary data patch rebuilt the document');
  };
  try {
    const change = runtime.update({ headline: 'Only the headline changed' });
    check(
      change.length === 1 && change[0].op === 'property' && change[0].id === 'headline',
      'single binding emits one property mutation',
    );
    check(
      runtime.snapshot().nodes.find((node) => node.id === 'headline')?.text === 'Only the headline changed',
      'bound value updates',
    );
    check(runtime.update({ unrelated: 1 }).length === 0, 'unrelated data has no node mutations');
    let rejected = false;
    try {
      runtime.update({ headline: 123 });
    } catch {
      rejected = true;
    }
    check(
      rejected && runtime.snapshot().nodes.find((node) => node.id === 'headline')?.text === 'Only the headline changed',
      'invalid patch rolls back',
    );
    check(runtime.update({ headline: 'Recovered' }).length === 1, 'valid patch works after rejection');
  } finally {
    internal.buildDocument = original;
  }
  const sibling = internal.nodes.get('eyebrow');
  const listChange = runtime.update({ items: [{ id: 'design', title: 'Updated', detail: 'One' }] });
  check(
    listChange.some((change) => change.op === 'delete'),
    'list change emits structural mutations',
  );
  check(internal.nodes.get('eyebrow') === sibling, 'list change reuses unaffected sibling subtree');
  check(runtime.update({ headline: 'After list' }).length === 1, 'unrelated binding survives subtree rebuild');
  check(
    runtime
      .update({ items: [{ id: 'design', title: 'Again', detail: 'Two' }] })
      .some((change) => change.op === 'property'),
    'list binding survives repeated structural updates',
  );
  const optional = new DocumentRuntime();
  optional.load({
    template: { root: { id: 'value', type: 'Text', props: { text: '${data.user?.name ?? "none"}' } } },
    data: {},
  });
  check(optional.update({ other: 1 }).length === 0, 'unrelated path skips optional binding');
  check(optional.update({ user: { name: 'Ada' } }).length === 1, 'missing optional path recovers when data appears');
  check(optional.update({ user: { name: 'Grace' } }).length === 1, 'nested dependency follows later replacements');
  const conditional = new DocumentRuntime();
  conditional.load({
    template: { root: { id: 'value', type: 'Text', props: { text: '${data.flag ? data.a : data.b}' } } },
    data: { flag: false, a: 'A', b: 'B' },
  });
  check(conditional.update({ a: 'A2' }).length === 0, 'inactive branch is not subscribed');
  check(conditional.update({ flag: true }).length === 1, 'condition change replaces value and dependencies');
  check(conditional.update({ b: 'B2' }).length === 0, 'old branch is unsubscribed');
  check(conditional.update({ a: 'A3' }).length === 1, 'new branch is subscribed');
  const cells = new DocumentRuntime();
  cells.load(typedList);
  check(
    cells.snapshot().nodes.some((node) => node.id === 'feed/a/title/cell/root' && node.text === 'First title'),
    'row type selects a reusable component',
  );
  const reordered = cells.update({
    rows: [
      { key: 'c', type: 'title', title: 'Second title' },
      { key: 'a', type: 'title', title: 'Updated title' },
      { key: 'b', type: 'note', note: 'A reusable note' },
    ],
  });
  check(
    reordered.some((change) => change.op === 'insert'),
    'reorder emits structural mutations',
  );
  check(
    cells.snapshot().nodes.some((node) => node.id === 'feed/a/title/cell/root' && node.text === 'Updated title'),
    'retained key receives new component inputs',
  );
  const stableCells = JSON.stringify(cells.snapshot());
  let duplicateRejected = false;
  try {
    cells.update({
      rows: [
        { key: 'a', type: 'title', title: 'One' },
        { key: 'a', type: 'note', note: 'Two' },
      ],
    });
  } catch {
    duplicateRejected = true;
  }
  check(duplicateRejected && JSON.stringify(cells.snapshot()) === stableCells, 'duplicate key rolls back');
  cells.update({ rows: [{ key: 'a', type: 'note', note: 'Changed shape' }] });
  check(
    cells.snapshot().nodes.some((node) => node.id === 'feed/a/note/cell/root' && node.text === 'Changed shape') &&
      !cells.snapshot().nodes.some((node) => node.id === 'feed/a/title/cell/root'),
    'same key changing type replaces cell shape',
  );
  const themed = new DocumentRuntime();
  themed.updateTheme(exampleThemes.light);
  themed.load(themeSample);
  const themeNodes = (themed as unknown as { nodes: Map<string, object> }).nodes;
  const originalTitle = themeNodes.get('theme-title');
  const changes = themed.updateTheme(exampleThemes.dark);
  check(
    changes.length > 0 && changes.every((operation) => operation.op === 'property'),
    'theme uses property mutations',
  );
  check(themeNodes.get('theme-title') === originalTitle, 'theme retains node identity');
  check(themed.updateTheme(exampleThemes.dark).length === 0, 'equal theme emits no mutations');
  const themedBefore = JSON.stringify(themed.snapshot());
  let missingToken = false;
  try {
    themed.updateTheme({ color: {}, font: {} });
  } catch {
    missingToken = true;
  }
  check(missingToken && JSON.stringify(themed.snapshot()) === themedBefore, 'missing token preserves theme and tree');
  themed.update({ clicks: 5 });
  check(
    themed.snapshot().nodes.some((node) => node.id === 'theme-counter' && node.text === '已点击，状态保留'),
    'data updates after failed theme',
  );

  const direct = new DocumentRuntime();
  direct.updateTheme(exampleThemes.light);
  direct.load({
    template: {
      root: {
        id: 'direct',
        type: 'Text',
        props: { text: '${theme.color.primaryDefault}' },
        style: {
          color: '${theme.color.primaryDefault}',
          borderColor: "${ theme['color']['primaryDefault'] }",
          fontSize: '${theme.font.body.fontSize}',
          width: '${theme.font.body.fontSize}',
          backgroundColor: '${data.active ? theme.color.primaryDefault : theme.color.successDefault}',
        },
      },
    },
    data: { active: true },
  });
  // Instrument the general evaluator to prove known fields bypass it, while other fields still use it.
  const compiled = (direct as unknown as { compiled: Map<string, (...args: any[]) => any> }).compiled;
  const sources: string[] = [];
  for (const [source, evaluate] of compiled)
    compiled.set(source, (...args) => {
      sources.push(source);
      return evaluate(...args);
    });
  direct.updateTheme(exampleThemes.dark);
  check(
    sources.filter((source) => source === 'theme.color.primaryDefault').length === 1,
    'only text evaluates pure color expression',
  );
  check(!sources.includes(" theme['color']['primaryDefault'] "), 'static bracket AST path bypasses evaluator');
  const large = structuredClone(exampleThemes.dark);
  large.font.body.fontSize += 2;
  sources.length = 0;
  direct.updateTheme(large);
  check(
    sources.filter((source) => source === 'theme.font.body.fontSize').length === 1,
    'only width evaluates pure font expression',
  );
  direct.update({ active: false });
  check(
    direct.snapshot().nodes[0].style.backgroundColor === exampleThemes.dark.color.successDefault,
    'complex color expression keeps evaluator',
  );
  return assertions;
}
