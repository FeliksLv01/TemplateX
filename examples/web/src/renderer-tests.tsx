import { createRoot } from 'react-dom/client';
import { flushSync } from 'react-dom';
import { TXTemplateEngine, TXComponentRegistry, type FrameNode } from './templatex';
import { selectCatalogBadgeProperties } from '../../../platform/web/generated_node_properties';
import { TXDOMRenderer } from '../../../platform/web/tx_dom_renderer';
import { NodeStore } from '../../../platform/web/node_store';
import type { ComponentType } from 'react';

export async function runRendererTests() {
  let assertions = 0;
  const check = (condition: unknown, message: string) => {
    assertions++;
    if (!condition) throw new Error(message);
  };
  const store = new NodeStore();
  store.apply([
    { op: 'create', id: 'root', type: 'Column' },
    { op: 'create', id: 'text', type: 'Text' },
    { op: 'insert', parent: 'root', child: 'text', index: 0 },
    { op: 'root', id: 'root' },
  ]);
  const before = store.get('text')!.value;
  let notifications = 0,
    structures = 0;
  store.get('text')!.subscribe(() => notifications++);
  store.subscribe(() => structures++);
  try {
    store.apply([
      { op: 'property', id: 'text', domain: 'props', name: 'text', remove: false, value: 'bad' },
      { op: 'insert', parent: 'missing', child: 'text', index: 0 },
    ]);
  } catch {
    /* Expected rollback. */
  }
  check(store.get('text')!.value === before && notifications === 0, 'invalid batch must not publish');
  store.apply([{ op: 'property', id: 'text', domain: 'props', name: 'value', remove: false, value: null }]);
  check(
    store.get('text')!.value.props.value === null && structures === 0,
    'null is a value, property does not notify structure',
  );
  store.apply([{ op: 'property', id: 'text', domain: 'props', name: 'value', remove: true }]);
  check(!Object.hasOwn(store.get('text')!.value.props, 'value'), 'explicit removal');
  store.apply([
    { op: 'property', id: 'text', domain: 'style', name: 'fontSize', remove: false, value: 22 },
    { op: 'property', id: 'root', domain: 'style', name: 'fontSize', remove: false, value: 22 },
  ]);
  check(
    store.get('text')!.value.typed.fontSize === 22 && store.get('root')!.value.typed.fontSize === 15,
    'generated component applicability keeps unrelated typed fields at defaults',
  );
  store.apply([{ op: 'property', id: 'text', domain: 'style', name: 'fontSize', remove: true }]);
  check(store.get('text')!.value.typed.fontSize === 15, 'generated field resets on removal');
  let frameRejected = false;
  try {
    store.apply(JSON.parse('[{"op":"layout","id":"text","width":10}]'));
  } catch {
    frameRejected = true;
  }
  check(frameRejected, 'CSS renderer rejects Yoga frames');

  const errors: string[] = [],
    commits: number[] = [];
  const instance = await new TXTemplateEngine(
    (value) => commits.push(value.size),
    (error) => errors.push(error),
  );
  const registry = new TXComponentRegistry<ComponentType<{ node: FrameNode }>>();
  let customPaints = 0;
  registry.register(instance, { name: 'Badge', props: { label: 'string' } }, ({ node }) => {
    customPaints++;
    return <span>{String(node.props?.label)}</span>;
  });
  registry.registerCatalog(instance, 'CatalogBadge', ({ node }) => (
    <span>{selectCatalogBadgeProperties(node.typed!).label}</span>
  ));
  registry.registerCatalog(instance, 'CatalogContainer', () => <span data-decoration="catalog">decoration</span>);
  const container = document.createElement('div');
  document.body.appendChild(container);
  const root = createRoot(container);
  const actions: string[] = [];
  const onAction = (handle: string) => actions.push(handle);
  const settle = async () => {
    await new Promise((resolve) => setTimeout(resolve, 0));
    flushSync(() => {});
  };
  const text = { id: 'text', type: 'Text', props: { text: '${data.title}' } };
  const badge = { id: 'badge', type: 'Badge', props: { label: 'fixed' }, style: { height: 20 } };
  const catalogBadge = {
    id: 'catalog-badge',
    type: 'CatalogBadge',
    props: { label: '${data.title}' },
    style: { height: 20 },
  };
  const button = {
    id: 'button',
    type: 'Button',
    props: { text: 'Go' },
    events: { press: { action: 'set', params: { title: 'changed' } } },
  };
  const doc = (right = false, type = 'Text', width: number | undefined = 80) => ({
    template: {
      root: {
        id: 'root',
        type: 'Column',
        children: [
          { id: 'left', type: 'Column', children: right ? [] : [{ ...text, type, style: { width } }, button] },
          { id: 'right', type: 'Column', children: right ? [{ ...text, type, style: { width } }, button] : [] },
          badge,
          catalogBadge,
          {
            id: 'catalog-container',
            type: 'CatalogContainer',
            children: [{ id: 'nested', type: 'Text', props: { text: 'Nested' } }],
          },
        ],
      },
    },
    data: { title: 'one' },
  });
  try {
    instance.load(doc(), 200);
    await settle();
    flushSync(() =>
      root.render(
        <TXDOMRenderer
          store={instance.store}
          registry={registry}
          onAction={onAction}
          onError={(error) => {
            instance.close();
            errors.push(String(error));
          }}
        />,
      ),
    );
    const find = (id: string) => container.querySelector<HTMLElement>(`[data-id="${id}"]`)!;
    const original = find('text'),
      oldButton = find('button'),
      oldBadge = find('badge');
    check(original?.textContent === 'one', `WASM initial typed mount: ${errors.join(';')} ${container.innerHTML}`);
    check(getComputedStyle(oldButton).textAlign === 'center', 'Button title defaults to native-style center alignment');
    check(getComputedStyle(original).textAlign === 'left', 'Text retains its own left alignment default');
    const catalogHost = find('catalog-badge');
    check(catalogHost.textContent === 'one', 'TOML catalog platform component mounts with generated typed props');
    check(
      find('nested').parentElement === find('catalog-container') &&
        find('catalog-container').style.display === 'flex' &&
        !!find('catalog-container').querySelector('[data-decoration="catalog"]'),
      'TOML catalog container keeps component content separate from its child hosts',
    );
    const paintCount = customPaints;
    instance.updateData({ title: 'two' });
    instance.updateData({ title: 'three' });
    await settle();
    check(
      find('text') === original && original.textContent === 'three',
      'accumulate successive mutations without replacing DOM',
    );
    check(
      find('catalog-badge') === catalogHost && catalogHost.textContent === 'three',
      'catalog component updates in place',
    );
    check(customPaints === paintCount, 'unrelated custom component does not render');
    check(
      instance.debugSnapshot().nodes.find((n) => n.id === 'text')?.text === original.textContent,
      'incremental value matches explicit debug reference',
    );
    instance.load(doc(true), 200);
    await settle();
    check(find('text') === original && original.parentElement === find('right'), 'cross-parent move retains DOM');
    check(find('button') === oldButton && find('badge') === oldBadge, 'move retains button and custom identity');
    const cleared = doc(true);
    const right = cleared.template.root.children[1];
    if ('children' in right) delete (right.children[0] as { style?: unknown }).style;
    instance.load(cleared, 200);
    await settle();
    check(original.style.width === '', 'style removal clears DOM property');
    instance.load(doc(true, 'Button'), 200);
    await settle();
    check(find('text') !== original && find('text').tagName === 'BUTTON', 'same ID new type replaces DOM');
    const recreated = find('button');
    const staleClick = recreated.onclick;
    instance.load({ template: { root: { id: 'empty', type: 'Column' } }, data: {} }, 200);
    instance.load(doc(), 200);
    await settle();
    check(find('button') !== recreated, 'delete/recreate in one microtask gets new identity');
    recreated.click();
    staleClick?.call(recreated, new PointerEvent('click'));
    check(actions.length === 0, 'old detached button cannot dispatch current handle');
    find('button').click();
    check(actions.length === 1, 'live event uses current handle');
    const valid = find('text');
    instance.updateData({ title: 123 });
    await settle();
    check(errors.length === 1 && find('text') === valid && valid.textContent === 'one', 'invalid state preserves DOM');
    instance.load(
      { template: { root: { id: 'replacement', type: 'Text', props: { text: 'new root' } } }, data: {} },
      200,
    );
    await settle();
    check(!find('root') && find('replacement').textContent === 'new root', 'root replacement releases hierarchy');
    instance.load(
      {
        template: {
          root: {
            id: 'list',
            type: 'List',
            props: { items: '${data.items}' },
            template: { id: 'label', type: 'Text', props: { text: '${item.title}' } },
          },
        },
        data: {
          items: [
            { id: 'a', title: 'A' },
            { id: 'b', title: 'B' },
          ],
        },
      },
      200,
    );
    await settle();
    const list = find('list'),
      a = list.children[0],
      b = list.children[1];
    instance.updateData({
      items: [
        { id: 'b', title: 'B2' },
        { id: 'a', title: 'A' },
        { id: 'c', title: 'C' },
      ],
    });
    await settle();
    check(
      list.children[0] === b && list.children[1] === a && list.textContent === 'B2AC',
      'list reorder and insertion preserve item DOM',
    );
    instance.updateData({ items: [{ id: 'c', title: 'C' }] });
    await settle();
    check(list.children.length === 1 && !a.isConnected && !b.isConnected, 'list removal releases old DOM');
    instance.load(
      {
        template: {
          root: {
            id: 'sizing-root',
            type: 'View',
            style: { width: 200, aspectRatio: 2 },
            children: [
              {
                id: 'sized-text',
                type: 'Text',
                props: { text: 'Auto size' },
                style: { width: '${data.width}', height: 'auto', aspectRatio: 2 },
              },
              {
                id: 'sized-image',
                type: 'Image',
                props: { url: 'asset://cover' },
                style: { width: 'auto', height: 20, aspectRatio: 2 },
              },
              { id: 'sized-view', type: 'View', style: { width: 80, aspectRatio: 2 } },
            ],
          },
        },
        data: { width: 80 },
      },
      200,
    );
    await settle();
    const sizedText = find('sized-text'),
      sizedImage = find('sized-image'),
      sizedView = find('sized-view');
    check(sizedText.style.width === '80px' && sizedText.style.height === '', 'numeric and auto dimensions reach DOM');
    check(sizedImage.style.width === '' && sizedImage.style.height === '20px', 'Image shares dimension style');
    check(
      find('sizing-root').style.aspectRatio === '2 / 1' &&
        sizedText.style.aspectRatio === '2 / 1' &&
        sizedImage.style.aspectRatio === '2 / 1' &&
        sizedView.style.aspectRatio === '2 / 1',
      'View Text and Image share aspect ratio style',
    );
    instance.updateData({ width: 'auto' });
    await settle();
    check(find('sized-text') === sizedText && sizedText.style.width === '', 'dynamic auto clears fixed width in place');
    instance.updateData({ width: 60 });
    await settle();
    check(sizedText.style.width === '60px', 'dynamic numeric width restores fixed size');
    instance.load(
      {
        template: {
          root: {
            id: 'rounded-card',
            type: 'Card',
            style: { width: 120, height: 80, borderRadius: '${data.radius}', overflow: '${data.overflow}' },
            children: [
              {
                id: 'rounded-body',
                type: 'View',
                style: { width: 120, height: 80, backgroundColor: '#ff0000', borderRadius: 8 },
              },
            ],
          },
        },
        data: { radius: 20, overflow: 'hidden' },
      },
      200,
    );
    await settle();
    const roundedCard = find('rounded-card'),
      roundedBody = find('rounded-body');
    const bounds = roundedCard.getBoundingClientRect();
    const outsideChild = { x: bounds.right + 5, y: bounds.top + 40 };
    check(
      roundedCard.style.borderRadius === '20px' &&
        roundedCard.style.overflow === 'hidden' &&
        roundedBody.style.borderRadius === '8px',
      'rounded styles reach both container levels',
    );
    check(getComputedStyle(roundedCard).boxShadow !== 'none', 'Card shadow remains visible with hidden overflow');
    check(
      document.elementFromPoint(outsideChild.x, outsideChild.y) !== roundedBody,
      'hidden overflow clips overflowing child',
    );
    instance.updateData({ radius: 8, overflow: 'visible' });
    await settle();
    check(
      roundedCard.style.borderRadius === '8px' && roundedCard.style.overflow === 'visible',
      'dynamic radius and overflow update in place',
    );
    check(
      document.elementFromPoint(outsideChild.x, outsideChild.y) === roundedBody,
      'visible overflow restores child hit target',
    );
    instance.updateData({ radius: '20%', overflow: 'hidden' });
    await settle();
    check(
      roundedCard.style.borderRadius === '20%' && roundedCard.style.overflow === 'hidden',
      'percentage radius reaches browser CSS',
    );
    instance.load(
      {
        template: {
          root: {
            id: 'shadow-view',
            type: 'View',
            style: {
              width: 100,
              height: 80,
              boxShadow: [
                [2, 3, 8, 1, 0, '#12345678'],
                [0, 0, 4, -2, 1, '#abcdef'],
              ],
            },
          },
        },
        data: {},
      },
      200,
    );
    await settle();
    check(
      find('shadow-view').style.boxShadow.includes('2px 3px 8px 1px') &&
        find('shadow-view').style.boxShadow.includes('0px 0px 4px -2px inset'),
      'multiple outer and inset shadows reach browser paint',
    );
    instance.load(
      {
        template: {
          root: {
            id: 'shadow-card',
            type: 'Card',
            style: { boxShadow: [] },
            children: [{ id: 'shadow-body', type: 'View', style: { width: 80, height: 30 } }],
          },
        },
        data: {},
      },
      200,
    );
    await settle();
    check(getComputedStyle(find('shadow-card')).boxShadow === 'none', 'empty shadow array clears Card default');
    let rejected = false;
    instance.close();
    try {
      instance.updateData({ title: 'late' });
    } catch {
      rejected = true;
    }
    check(rejected, 'closed runtime rejects operations');
  } finally {
    instance.close();
    flushSync(() => root.unmount());
    container.remove();
  }
  let failed = false;
  const failing = await new TXTemplateEngine(
    () => {
      throw new Error('consumer failed');
    },
    () => {
      failed = true;
    },
  );
  failing.load({ template: { root: { id: 'x', type: 'Text', props: { text: 'x' } } }, data: {} }, 200);
  await settle();
  let closed = false;
  try {
    failing.updateData({});
  } catch {
    closed = true;
  }
  check(failed && closed, 'consumer failure stops dependent submissions');
  const broken = await new TXTemplateEngine(
    () => {},
    () => {},
  );
  broken.registerComponent({ name: 'Missing', props: {} });
  broken.load({ template: { root: { id: 'missing', type: 'Missing', style: { height: 20 } } }, data: {} }, 200);
  await settle();
  const errorHost = document.createElement('div');
  document.body.appendChild(errorHost);
  const errorRoot = createRoot(errorHost);
  let renderFailed = false;
  try {
    flushSync(() =>
      errorRoot.render(
        <TXDOMRenderer
          store={broken.store}
          registry={registry}
          onAction={onAction}
          onError={() => {
            renderFailed = true;
            broken.close();
          }}
        />,
      ),
    );
    let rejected = false;
    try {
      broken.updateData({});
    } catch {
      rejected = true;
    }
    check(
      renderFailed && rejected && !errorHost.children.length,
      'React renderer failure closes runtime and tears down UI',
    );
  } finally {
    broken.close();
    flushSync(() => errorRoot.unmount());
    errorHost.remove();
  }
  return assertions;
}
