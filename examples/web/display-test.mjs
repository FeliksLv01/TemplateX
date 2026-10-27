import { createElement } from 'react';
import { createRoot } from 'react-dom/client';
import { TXTemplateEngine, TXComponentRegistry } from './src/templatex';
import { TXDOMRenderer } from '../../platform/web/tx_dom_renderer';

export async function verifyDisplay() {
  const host = document.createElement('div');
  document.body.append(host);
  const failures = [];
  const engine = await new TXTemplateEngine(
    () => {},
    (e) => failures.push(String(e)),
  );
  engine.load(
    {
      template: {
        root: {
          id: 'display-root',
          type: 'Column',
          style: { width: 200, gap: 7 },
          children: [
            {
              id: 'display-branch',
              type: 'View',
              style: { height: 40, display: '${data.display}' },
              children: [
                {
                  id: 'display-button',
                  type: 'Button',
                  props: { text: '${data.title}' },
                  events: { press: { action: 'set', params: { clicked: true } } },
                },
              ],
            },
            { id: 'display-leaf', type: 'Text', props: { text: 'leaf' }, style: { height: 30, display: 'none' } },
            { id: 'display-following', type: 'View', style: { height: 10 } },
          ],
        },
      },
      data: { display: 'flex', title: 'before' },
    },
    200,
  );
  const root = createRoot(host);
  root.render(
    createElement(TXDOMRenderer, {
      store: engine.store,
      registry: new TXComponentRegistry(),
      onAction: (h) => engine.dispatch(h),
      onError: (e) => failures.push(String(e)),
    }),
  );
  const tick = () => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r)));
  await tick();
  const branch = host.querySelector('[data-id="display-branch"]'),
    button = host.querySelector('[data-id="display-button"]');
  const following = host.querySelector('[data-id="display-following"]'),
    first = host.querySelector('[data-id="display-root"]');
  const initialOffset = following.getBoundingClientRect().top - first.getBoundingClientRect().top;
  const leafHidden = getComputedStyle(host.querySelector('[data-id="display-leaf"]')).display === 'none';
  engine.updateData({ display: 'none', title: 'while hidden' });
  await tick();
  const hidden = {
    display: getComputedStyle(branch).display,
    height: branch.getBoundingClientRect().height,
    offset: following.getBoundingClientRect().top - first.getBoundingClientRect().top,
  };
  button.click();
  await tick();
  engine.updateData({ display: 'flex' });
  await tick();
  const restored = {
    same:
      branch === host.querySelector('[data-id="display-branch"]') &&
      button === host.querySelector('[data-id="display-button"]'),
    title: button.textContent,
    offset: following.getBoundingClientRect().top - first.getBoundingClientRect().top,
  };
  root.unmount();
  engine.close();
  host.remove();
  return { initialOffset, leafHidden, hidden, restored, failures };
}
