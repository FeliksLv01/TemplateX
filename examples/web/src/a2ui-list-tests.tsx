import { createRoot } from 'react-dom/client';
import { flushSync } from 'react-dom';
import { TXTemplateEngine, TXComponentRegistry } from './templatex';
import { TXDOMRenderer } from '../../../platform/web/tx_dom_renderer';
import fixture from '../../shared/a2ui-list.json';

export async function mountA2UIListTest() {
  const host = document.createElement('div');
  host.id = 'a2ui-list-test';
  host.style.cssText = 'width:300px;background:white;position:relative';
  document.body.prepend(host);
  const root = createRoot(host);
  const errors: string[] = [];
  let action: unknown;
  const engine = await new TXTemplateEngine(
    (store) => {
      flushSync(() =>
        root.render(
          <TXDOMRenderer
            store={store}
            registry={new TXComponentRegistry()}
            a2ui
            onAction={(id) => {
              action = engine.a2uiEvent(id);
            }}
            onError={(error) => errors.push(String(error))}
          />,
        ),
      );
    },
    (error) => errors.push(error),
  );
  const apply = (message: unknown) => {
    const result = engine.applyA2UI(message);
    if (result.templateInput) engine.load(result.templateInput, 300);
  };
  fixture.forEach(apply);
  return {
    errors,
    action: () => action,
    shrink: () =>
      apply({
        version: 'v0.9.1',
        updateDataModel: { surfaceId: 'scroll-list', path: '/items', value: [{ title: 'Only item' }] },
      }),
    close: () => {
      engine.close();
      root.unmount();
      host.remove();
    },
  };
}
