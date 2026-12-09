import { forwardRef, useImperativeHandle, useLayoutEffect, useRef, useState, type HTMLAttributes } from 'react';
import type { ImageLoader } from './image_loader';
import { reportRenderError } from './service_center';
import { DOMRenderer } from './dom_renderer';
import { TemplateRender, type CustomRenderer } from './template_render';
import type { ComponentRegistry } from './component_registry';
import type { TemplateEngine } from './template_engine';

export interface TemplateViewHandle {
  readonly isClosed: boolean;
  loadTemplate(input: unknown): void;
  updateData(patch: unknown): void;
  dispatch(handle: string, payload?: unknown): void;
  registerComponent(
    manifest: { name: string; props: Record<string, string>; children?: boolean },
    renderer: CustomRenderer,
  ): void;
  registerCatalogComponent(name: string, renderer: CustomRenderer): void;
  debugSnapshot(): ReturnType<TemplateEngine['debugSnapshot']>;
  applyA2UI(message: unknown): ReturnType<TemplateEngine['applyA2UI']>;
  a2uiEvent(id: string): ReturnType<TemplateEngine['a2uiEvent']>;
  close(): void;
}
export interface TemplateViewProps extends Omit<HTMLAttributes<HTMLDivElement>, 'onError' | 'onLoad' | 'children'> {
  template?: unknown;
  imageLoader?: ImageLoader;
  registry?: ComponentRegistry<CustomRenderer>;
  onReady?: (view: TemplateViewHandle) => void;
  onRendered?: (result: { nodeCount: number }) => void;
  onError?: (message: string) => void;
  onAction?: (handle: string, payload?: unknown) => void;
  onHostAction?: TemplateEngine['onHostAction'];
  a2ui?: boolean;
  visible?: boolean;
}
export const TemplateView = forwardRef<TemplateViewHandle, TemplateViewProps>(function TemplateView(
  {
    template,
    imageLoader,
    registry,
    onReady,
    onRendered,
    onError,
    onAction,
    onHostAction,
    a2ui = false,
    visible = true,
    ...attributes
  },
  ref,
) {
  const current = useRef<TemplateRender | null>(null);
  const callbacks = useRef({ onReady, onRendered, onError, onAction, onHostAction });
  callbacks.current = { onReady, onRendered, onError, onAction, onHostAction };
  const [render, setRender] = useState<TemplateRender | null>(null);
  const active = () => {
    if (!current.current) throw new Error('TemplateView is not mounted');
    return current.current;
  };
  const close = () => {
    current.current?.close();
    setRender(null);
  };
  const handle = useRef<TemplateViewHandle>({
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
    let session: TemplateRender;
    try {
      session = new TemplateRender(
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
    session.engine.onHostAction = (event) => callbacks.current.onHostAction?.(event);
    current.current = session;
    setRender(session);
    try {
      callbacks.current.onReady?.(handle.current);
    } catch (failure) {
      session.close();
      setRender(null);
      reportRenderError(String(failure));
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
        <DOMRenderer
          imageLoader={imageLoader}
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
              reportRenderError(String(failure));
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
            reportRenderError(String(failure));
            callbacks.current.onError?.(String(failure));
          }}
        />
      )}
    </div>
  );
});
