import { currentTheme, observeTheme } from './theme';
export { TemplateXConfiguration } from './theme';
export type { ThemeTokenProvider, ThemeTokens, ThemeFont } from './theme';
import { A2UIDemoSurface } from './a2ui_demo_surface';
import { generatedPlatformManifest } from './generated_components';
import { TemplateAssembler } from './template_assembler';
import { NodeStore, type Mutation } from './node_store';
import type { GeneratedNodeProperties } from './generated_node_properties';

export type LogCallback = (level: 'warning' | 'error', message: string) => void;
export interface NodeStyle {
  width?: number;
  height?: number;
  minWidth?: number;
  minHeight?: number;
  maxWidth?: number;
  maxHeight?: number;
  aspectRatio?: number;
  flexGrow: number;
  flexShrink: number;
  flexDirection: 'row' | 'column';
  padding: number;
  gap: number;
  textAlign?: 'left' | 'center' | 'right';
  lineHeight?: number;
  letterSpacing?: number;
}
export interface FrameNode {
  id: string;
  type: string;
  text: string;
  action: string;
  disabled: boolean;
  fontSize: number;
  fontWeight: number;
  maxLines: number;
  style: NodeStyle;
  children: FrameNode[];
  url?: string;
  description?: string;
  fit?: string;
  placeholder?: string;
  props?: Record<string, unknown>;
  typed?: GeneratedNodeProperties;
}
export interface Snapshot {
  revision: number;
  root: FrameNode;
  nodes: FrameNode[];
}
export function textStyle(spec: Pick<FrameNode, 'fontSize' | 'fontWeight' | 'maxLines' | 'style'>) {
  return {
    fontFamily: 'system-ui, sans-serif',
    fontSize: spec.fontSize + 'px',
    fontWeight: String(spec.fontWeight),
    textAlign: spec.style.textAlign ?? 'left',
    lineHeight: spec.style.lineHeight ? spec.style.lineHeight + 'px' : 'normal',
    letterSpacing: spec.style.letterSpacing ? spec.style.letterSpacing + 'px' : 'normal',
    whiteSpace: 'pre-wrap',
    overflowWrap: 'anywhere',
    overflow: 'hidden',
    display: spec.maxLines > 0 ? '-webkit-box' : 'block',
    WebkitBoxOrient: 'vertical',
    WebkitLineClamp: spec.maxLines > 0 ? String(spec.maxLines) : 'unset',
  } as const;
}
export class ComponentRegistry<Renderer> {
  private readonly renderers = new Map<string, Renderer>();
  register(
    engine: {
      registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => void;
    },
    manifest: { name: string; props: Record<string, string>; children?: boolean },
    renderer: Renderer,
  ) {
    if (!manifest.name || this.renderers.has(manifest.name))
      throw new Error('Invalid or duplicate custom component name');
    engine.registerComponent(manifest);
    this.renderers.set(manifest.name, renderer);
  }
  registerCatalog(
    engine: {
      registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => void;
    },
    name: string,
    renderer: Renderer,
  ) {
    const manifest = generatedPlatformManifest(name);
    if (!manifest) throw new Error(`Unknown catalog platform component: ${name}`);
    this.register(engine, manifest, renderer);
  }
  get(type: string): Renderer | undefined {
    return this.renderers.get(type);
  }
}
export async function createEngine(onCommit: (store: NodeStore) => void, onError: (error: string) => void) {
  const runtime = new TemplateAssembler();
  runtime.updateTheme(currentTheme());
  const surface = new A2UIDemoSurface();
  const store = new NodeStore();
  let disposed = false,
    pending = false,
    inLogCallback = false;
  let operations: Mutation[] = [];
  let logger: LogCallback | null = null;
  const outsideLogger = () => {
    if (inLogCallback) throw new Error('TemplateX engine operations are not allowed inside a log callback');
  };
  const alive = () => {
    outsideLogger();
    if (disposed) throw new Error('TemplateX engine is disposed');
  };
  const dispose = () => {
    outsideLogger();
    stopObservingTheme();
    disposed = true;
    logger = null;
    operations = [];
  };
  const report = (failure: unknown) => {
    const message = String(failure);
    if (logger) {
      inLogCallback = true;
      try {
        logger('error', message);
      } catch {
      } finally {
        inLogCallback = false;
      }
    }
    onError(message);
  };
  const commit = (delta: Mutation[]) => {
    operations.push(...delta);
    if (pending) return;
    pending = true;
    queueMicrotask(() => {
      pending = false;
      if (disposed) return;
      const batch = operations;
      operations = [];
      try {
        store.apply(batch);
        onCommit(store);
      } catch (failure) {
        dispose();
        onError(String(failure));
      }
    });
  };
  const operate = (action: () => Mutation[]) => {
    alive();
    try {
      commit(action());
    } catch (failure) {
      report(failure);
    }
  };
  const stopObservingTheme = observeTheme((tokens) => operate(() => runtime.updateTheme(tokens)));
  return {
    store,
    setLogCallback: (callback: LogCallback | null): boolean => {
      if (disposed) throw new Error('TemplateX engine is disposed');
      logger = callback;
      return true;
    },
    debugSnapshot: (): Snapshot => {
      alive();
      return runtime.snapshot() as Snapshot;
    },
    applyA2UI: (message: unknown) => {
      alive();
      return surface.apply(message);
    },
    a2uiEvent: (componentId: string) => {
      alive();
      return {
        version: 'v0.9.1' as const,
        action: { ...surface.event(componentId), timestamp: new Date().toISOString() },
      };
    },
    registerComponent: (manifest: { name: string; props: Record<string, string>; children?: boolean }) => {
      alive();
      try {
        runtime.register(manifest);
      } catch (failure) {
        report(failure);
      }
    },
    load: (template: unknown, _width: number) => operate(() => runtime.load(template)),
    dispatch: (eventHandle: string, payload: unknown = {}) => operate(() => runtime.dispatch(eventHandle, payload)),
    updateData: (patch: unknown) => operate(() => runtime.update(patch)),
    setListWindow: (id: string, first: number, count: number) => operate(() => runtime.setListWindow(id, first, count)),
    resize: (_width: number) => {
      alive();
    },
    dispose,
  };
}
export type Engine = Awaited<ReturnType<typeof createEngine>>;
export { NodeStore } from './node_store';
