import { compileExpression } from '../../../platform/web/expression';

export function runExpressionTests() {
  const context = { data: { count: 2, items: [{ name: 'one' }, { name: 'two' }], empty: null, unicode: '😀' } };
  const cases: [string, unknown][] = [
    ['data.count + 1', 3],
    ['data.missing ?? 7', 7],
    ['data.empty ?? 9', 9],
    ['data.items[1].name', 'two'],
    ['data.items?.[0].name', 'one'],
    ['data.missing?.name ?? "fallback"', 'fallback'],
    ['len(data.unicode)', 1],
    ['concat("a", "b", "c")', 'abc'],
    ['max(1, 3, 2)', 3],
    ['data.count > 1 ? {"ok": true} : {"ok": false}', { ok: true }],
    ['[1, 2, data.count]', [1, 2, 2]],
    ['false && data.missing.value', false],
  ];
  for (const [source, expected] of cases) {
    const actual = compileExpression(source)(context).value;
    if (JSON.stringify(actual) !== JSON.stringify(expected))
      throw Error(`${source}: ${JSON.stringify(actual)} != ${JSON.stringify(expected)}`);
  }
  const errors = ['1 / 0', 'data.missing.value', 'unknown(1)', '1 + "x"', '{"x": 1, "x": 2}'];
  for (const source of errors) {
    let rejected = false;
    try {
      compileExpression(source)(context);
    } catch {
      rejected = true;
    }
    if (!rejected) throw Error(`expected expression rejection: ${source}`);
  }
  const paths: [string, string[]][] = [
    ['theme.color.primaryDefault', ['theme', 'color', 'primaryDefault']],
    [' theme . color . primaryDefault ', ['theme', 'color', 'primaryDefault']],
    ['(theme.color).primaryDefault', ['theme', 'color', 'primaryDefault']],
    ["theme['color']['primaryDefault']", ['theme', 'color', 'primaryDefault']],
    ['theme.color?.primaryDefault', []],
    ['(theme?.color).primaryDefault', []],
    ['theme.color[data.key]', []],
    ["theme.color[concat('primary', 'Default')]", []],
    ["theme.color.primaryDefault ?? '#000000'", []],
    ['data.active ? theme.color.primaryDefault : theme.color.other', []],
  ];
  for (const [source, expected] of paths) {
    const compiled = compileExpression(source);
    if (JSON.stringify(compiled.staticMemberPath) !== JSON.stringify(expected)) throw Error(`AST path: ${source}`);
    if (!Object.isFrozen(compiled.staticMemberPath)) throw Error('static member path must be immutable');
  }
  const reads = compileExpression('data.count + 1')(context).reads;
  if (!reads.has('/data/count')) throw Error('dependency read was not recorded');
  return cases.length + errors.length + paths.length + 1;
}
