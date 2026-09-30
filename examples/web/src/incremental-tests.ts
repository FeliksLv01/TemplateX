import { DocumentRuntime } from '../../../platform/web/document_runtime';
import card from '../../shared/card.json';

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
  return assertions;
}
