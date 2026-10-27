import { forwardRef, useImperativeHandle, useLayoutEffect, useRef, useState, type HTMLAttributes } from 'react';
import { TXDOMRenderer } from './tx_dom_renderer';
import { TXTemplateRender, type TXCustomRenderer } from './tx_template_render';
import type { TXComponentRegistry } from './tx_component_registry';
import type { TXTemplateEngine } from './tx_template_engine';

export interface TXViewHandle {
  readonly isClosed: boolean;
  loadTemplate(input: unknown): void;
  updateData(patch: unknown): void;
  dispatch(handle: string, payload?: unknown): void;
  registerComponent(
    manifest: { name: string; props: Record<string, string>; children?: boolean },
    renderer: TXCustomRenderer,
  ): void;
  registerCatalogComponent(name: string, renderer: TXCustomRenderer): void;
  debugSnapshot(): ReturnType<TXTemplateEngine['debugSnapshot']>;
  applyA2UI(message: unknown): ReturnType<TXTemplateEngine['applyA2UI']>;
  a2uiEvent(id: string): ReturnType<TXTemplateEngine['a2uiEvent']>;
  close(): void;
}
export interface TXViewProps extends Omit<HTMLAttributes<HTMLDivElement>, 'onError' | 'onLoad' | 'children'> {
  template?: unknown;
  registry?: TXComponentRegistry<TXCustomRenderer>;
  onReady?: (view: TXViewHandle) => void;
  onRendered?: (result: { nodeCount: number }) => void;
  onError?: (message: string) => void;
  onAction?: (handle: string, payload?: unknown) => void;
  a2ui?: boolean;
  visible?: boolean;
}
export const TXView = forwardRef<TXViewHandle, TXViewProps>(function TXView(
  { template, registry, onReady, onRendered, onError, onAction, a2ui = false, visible = true, ...attributes },
  ref,
) {
  const current = useRef<TXTemplateRender | null>(null);
  const callbacks = useRef({ onReady, onRendered, onError, onAction });
  callbacks.current = { onReady, onRendered, onError, onAction };
  const [render, setRender] = useState<TXTemplateRender | null>(null);
  const active = () => {
    if (!current.current) throw new Error('TXView is not mounted');
    return current.current;
  };
  const close = () => {
    current.current?.close();
    setRender(null);
  };
  const handle = useRef<TXViewHandle>({
    get isClosed() {
      return !current.current || current.current.isClosed;
    },
    loadTemplate: (input) => active().loadTemplate(input),
    updateData: (patch) => active().updateData(patch),
    dispatch: (event, payload) => active().dispatch(event, payload),
    registerComponent: (manifest, renderer) => active().registerComponent(manifest, renderer),
    registerCatalogComponent: (name, renderer) => active().registerCatalogComponent(name, renderer),
    debugSnapshot: () => active().engine.debugSnapshot(),
    applyA2UI: (message) => active().engine.applyA2UI(message),
    a2uiEvent: (id) => active().engine.a2uiEvent(id),
    close,
  });
  useImperativeHandle(ref, () => handle.current, []);
  useLayoutEffect(() => {
    let session: TXTemplateRender;
    try {
      session = new TXTemplateRender(
        registry,
        (store) => {
          if (current.current === session) callbacks.current.onRendered?.({ nodeCount: store.size });
        },
        (message) => {
          if (current.current !== session) return;
          if (session.isClosed) setRender(null);
          callbacks.current.onError?.(message);
        },
      );
    } catch (failure) {
      setRender(null);
      callbacks.current.onError?.(String(failure));
      return;
    }
    current.current = session;
    setRender(session);
    try {
      callbacks.current.onReady?.(handle.current);
    } catch (failure) {
      session.close();
      setRender(null);
      callbacks.current.onError?.(String(failure));
    }
    return () => {
      session.close();
      if (current.current === session) current.current = null;
    };
  }, [registry]);
  useLayoutEffect(() => {
    if (template !== undefined) current.current?.loadTemplate(template);
  }, [template, registry]);
  return (
    <div {...attributes}>
      {render && !render.isClosed && visible && (
        <TXDOMRenderer
          store={render.engine.store}
          registry={render.registry}
          onAction={(event, payload) => {
            if (render.isClosed) return;
            try {
              if (callbacks.current.onAction) callbacks.current.onAction(event, payload);
              else render.dispatch(event, payload);
            } catch (failure) {
              render.close();
              setRender(null);
              callbacks.current.onError?.(String(failure));
            }
          }}
          onListWindow={(id, first, count) => {
            if (!render.isClosed) render.engine.setListWindow(id, first, count);
          }}
          a2ui={a2ui}
          onError={(failure) => {
            render.close();
            setRender(null);
            callbacks.current.onError?.(String(failure));
          }}
        />
      )}
    </div>
  );
});
