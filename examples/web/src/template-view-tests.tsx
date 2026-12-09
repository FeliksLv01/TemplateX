import richText from '../../shared/rich-text.json';
import { StrictMode, createRef } from 'react';
import { createRoot } from 'react-dom/client';
import { flushSync } from 'react-dom';
import { TemplateView, TemplateEngine, ComponentRegistry, type TemplateViewHandle, type RenderNode } from './templatex';
import { ServiceCenter, browserImageLoader } from './templatex';
import type { ComponentType } from 'react';

export async function runTemplateViewTests() {
  let assertions = 0;
  const check = (value: unknown, message: string) => {
    assertions++;
    if (!value) throw Error(message);
  };
  const settle = async () => {
    await new Promise((resolve) => setTimeout(resolve, 0));
    flushSync(() => {});
  };
  const source = {
    template: {
      root: {
        id: 'view-root',
        type: 'Column',
        children: [
          { id: 'view-title', type: 'Text', props: { text: '${data.title}' } },
          {
            id: 'view-action',
            type: 'Button',
            props: { text: 'Change' },
            events: { press: { action: 'set', params: { title: 'Tapped' } } },
          },
        ],
      },
    },
    data: { title: 'Initial' },
  };
  const host = document.createElement('div');
  document.body.append(host);
  const root = createRoot(host);
  const view = createRef<TemplateViewHandle>();
  const errors: string[] = [];
  let commits = 0;
  const show = (width: number) =>
    flushSync(() =>
      root.render(
        <StrictMode>
          <TemplateView
            ref={view}
            template={source}
            style={{ width }}
            onRendered={() => commits++}
            onError={(message) => errors.push(message)}
          />
        </StrictMode>,
      ),
    );
  try {
    show(320);
    await settle();
    const title = host.querySelector('[data-id="view-title"]');
    check(title?.textContent === 'Initial', 'StrictMode loads the final live instance');
    check(commits === 1, 'StrictMode cancels the discarded initial commit');
    view.current!.updateData({ title: 'One' });
    view.current!.updateData({ title: 'Updated' });
    await settle();
    check(
      title === host.querySelector('[data-id="view-title"]') && title?.textContent === 'Updated',
      'updates retain DOM identity',
    );
    check(commits === 2, 'updates batch in one microtask');
    (host.querySelector('[data-id="view-action"]') as HTMLElement).click();
    await settle();
    check(title?.textContent === 'Tapped', 'default native DOM event dispatch updates state');
    show(240);
    await settle();
    check(
      title === host.querySelector('[data-id="view-title"]') && title?.textContent === 'Tapped',
      'React resize retains state and identity',
    );
    check(host.firstElementChild?.getBoundingClientRect().width === 240, 'CSS owns the viewport width');
    view.current!.loadTemplate({ bad: true });
    await settle();
    check(
      errors.length === 1 && title?.textContent === 'Tapped',
      'invalid input preserves prior display and reports error',
    );
    view.current!.updateData({ title: 'Recovered' });
    await settle();
    check(title?.textContent === 'Recovered', 'valid update works after rejected input');
    const handle = view.current!;
    handle.updateData({ title: 'Cancelled' });
    flushSync(() => handle.close());
    await settle();
    check(
      handle.isClosed && !host.querySelector('[data-id="view-title"]'),
      'close cancels queued updates and removes DOM',
    );
    check(commits === 4, 'closed queued commit never reaches host');
    handle.close();
    handle.loadTemplate(source);
    handle.updateData({ title: 'Ignored' });
    await settle();
    check(!host.querySelector('[data-id="view-title"]'), 'close is idempotent and terminal');
    let rejected = false;
    try {
      handle.registerComponent({ name: 'Closed', props: {} }, () => null);
    } catch {
      rejected = true;
    }
    check(rejected, 'closed view rejects component registration');
  } finally {
    flushSync(() => root.unmount());
    host.remove();
  }

  const registry = new ComponentRegistry<ComponentType<{ node: RenderNode }>>();
  const seed = new TemplateEngine(
    () => {},
    (message) => {
      throw Error(message);
    },
  );
  registry.register(seed, { name: 'ExampleBadge', props: { label: 'string' } }, ({ node }) => (
    <span>{String(node.props?.label)}</span>
  ));
  seed.close();
  const custom = {
    template: {
      root: { id: 'custom', type: 'ExampleBadge', props: { label: '${data.label}' }, style: { height: 24 } },
    },
    data: { label: 'Custom' },
  };
  const customHost = document.createElement('div');
  document.body.append(customHost);
  const customRoot = createRoot(customHost);
  const customView = createRef<TemplateViewHandle>();
  try {
    flushSync(() =>
      customRoot.render(
        <StrictMode>
          <TemplateView
            ref={customView}
            template={custom}
            registry={registry}
            onError={(message) => errors.push(message)}
          />
        </StrictMode>,
      ),
    );
    await settle();
    check(customHost.textContent === 'Custom', 'shared registry replays registration into each StrictMode instance');
    customView.current!.updateData({ label: 'Retained' });
    await settle();
    check(customHost.textContent === 'Retained', 'registered component updates through view');
    const saved = customView.current!;
    saved.updateData({ label: 'Cancelled on unmount' });
    flushSync(() => customRoot.unmount());
    await settle();
    check(
      saved.isClosed && customView.current === null && !customHost.textContent,
      'unmount closes and cancels pending work',
    );
  } finally {
    customHost.remove();
  }

  const failureHost = document.createElement('div');
  document.body.append(failureHost);
  const failureRoot = createRoot(failureHost);
  const failureView = createRef<TemplateViewHandle>();
  let failure = '';
  try {
    flushSync(() =>
      failureRoot.render(
        <TemplateView
          ref={failureView}
          template={source}
          onRendered={() => {
            throw Error('Example consumer failed');
          }}
          onError={(message) => {
            failure = message;
          }}
        />,
      ),
    );
    await settle();
    check(
      failure.includes('Example consumer failed') && failureView.current?.isClosed,
      'consumer callback failure closes view',
    );
    check(!failureHost.querySelector('[data-id="view-title"]'), 'consumer failure clears renderer');
  } finally {
    flushSync(() => failureRoot.unmount());
    failureHost.remove();
  }
  const actionHost = document.createElement('div');
  document.body.append(actionHost);
  const actionRoot = createRoot(actionHost);
  const actionView = createRef<TemplateViewHandle>();
  let actionFailure = '';
  try {
    flushSync(() =>
      actionRoot.render(
        <TemplateView
          ref={actionView}
          template={source}
          onAction={() => {
            throw Error('Example action failed');
          }}
          onError={(message) => {
            actionFailure = message;
          }}
        />,
      ),
    );
    await settle();
    (actionHost.querySelector('[data-id="view-action"]') as HTMLElement).click();
    await settle();
    check(
      actionFailure.includes('Example action failed') && actionView.current?.isClosed,
      'action consumer failure closes view',
    );
    check(!actionHost.querySelector('[data-id="view-title"]'), 'action failure removes rendered nodes');
  } finally {
    flushSync(() => actionRoot.unmount());
    actionHost.remove();
  }
  const richHost = document.createElement('div');
  document.body.append(richHost);
  const richRoot = createRoot(richHost);
  const richView = createRef<TemplateViewHandle>();
  let spanAction = '';
  try {
    flushSync(() =>
      richRoot.render(
        <TemplateView
          ref={richView}
          template={richText}
          onAction={(action) => {
            spanAction = action;
          }}
        />,
      ),
    );
    await settle();
    const first = richHost.querySelector<HTMLElement>('[data-id="caption"] > span');
    check(first?.textContent === 'Read', 'bound text span mounts');
    check(richHost.querySelector('img')?.style.height === '18px', 'inline image has its bound size');
    first?.click();
    check(spanAction === 'open', 'span click reaches the host');
    richView.current!.updateData({ title: 'Updated', height: 31 });
    await settle();
    check(
      first === richHost.querySelector('[data-id="caption"] > span') && first?.textContent === 'Updated',
      'span updates retain DOM identity',
    );
    check(richHost.querySelector('img')?.style.height === '31px', 'image dimensions update');
  } finally {
    flushSync(() => richRoot.unmount());
    richHost.remove();
  }
  const invalidRegistry = new ComponentRegistry<ComponentType<{ node: RenderNode }>>();
  const invalidSeed = new TemplateEngine(
    () => {},
    () => {},
  );
  invalidRegistry.register(invalidSeed, { name: 'InvalidBadge', props: { label: 'unsupported' } }, () => null);
  invalidSeed.close();
  const invalidHost = document.createElement('div');
  document.body.append(invalidHost);
  const invalidRoot = createRoot(invalidHost);
  const invalidView = createRef<TemplateViewHandle>();
  let startupError = '';
  try {
    flushSync(() =>
      invalidRoot.render(
        <TemplateView
          ref={invalidView}
          registry={invalidRegistry}
          template={source}
          onError={(message) => {
            startupError = message;
          }}
        />,
      ),
    );
    await settle();
    check(
      startupError.length > 0 && invalidView.current?.isClosed,
      'invalid shared registration reports startup error and closes',
    );
    check(!invalidHost.querySelector('[data-id="view-title"]'), 'failed construction leaves no rendered nodes');
  } finally {
    flushSync(() => invalidRoot.unmount());
    invalidHost.remove();
  }
  return assertions;
}

export async function verifyHostServices() {
  const requests: string[] = [];
  const logs: string[] = [];
  const metrics: string[] = [];
  const errors: string[] = [];
  const makeLoader = (name: string) => ({
    load(url: string, element: HTMLImageElement) {
      requests.push(name + '/' + url);
      element.dataset.loader = name;
      return () => {
        requests.push('cancel/' + name);
      };
    },
  });
  const root = createRoot(document.createElement('div'));
  const view = createRef<TemplateViewHandle>();
  const engine = new TemplateEngine(
    () => {},
    () => {},
  );
  const wait = () => new Promise((resolve) => setTimeout(resolve, 0));
  try {
    ServiceCenter.registerImageLoader(makeLoader('global'));
    ServiceCenter.registerLogger({ log: (level) => logs.push('global/' + level) });
    ServiceCenter.registerMonitor({
      onMetric(name, duration) {
        metrics.push(Number.isFinite(duration) && duration >= 0 ? name : 'invalid duration');
      },
      onError(domain) {
        errors.push(domain);
      },
    });
    engine.load(null);
    engine.setLogCallback((level) => logs.push('instance/' + level));
    engine.load(null);
    engine.setLogCallback(null);
    const source = {
      template: { root: { id: 'pic', type: 'Image', props: { src: '${data.url}' } } },
      data: { url: 'a' },
    };
    flushSync(() => root.render(<TemplateView ref={view} template={source} />));
    await wait();
    const local = makeLoader('local');
    flushSync(() => root.render(<TemplateView ref={view} template={source} imageLoader={local} />));
    view.current!.updateData({ url: 'b' });
    await wait();
    view.current!.loadTemplate(null);
    flushSync(() => root.unmount());
    ServiceCenter.reset();
    engine.load(null);
    return {
      requests,
      logs,
      metrics,
      errors,
      reset: ServiceCenter.imageLoader === browserImageLoader && !ServiceCenter.monitor && !ServiceCenter.logger,
    };
  } finally {
    root.unmount();
    engine.close();
    ServiceCenter.reset();
  }
}
