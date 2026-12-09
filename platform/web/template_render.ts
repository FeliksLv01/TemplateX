import { ServiceCenter, reportRenderError } from './service_center';
import type { ComponentType } from 'react';
import { TemplateEngine, type RenderNode, type NodeStore } from './template_engine';
import { ComponentRegistry } from './component_registry';

export type CustomRenderer = ComponentType<{
  node: RenderNode;
  emitEvent?: (name: string, payload?: Record<string, unknown>) => void;
}>;

// Internal assembly; application hosts use TemplateView.
export class TemplateRender {
  readonly engine: TemplateEngine;
  readonly registry: ComponentRegistry<CustomRenderer>;
  private starts?: Map<string, number>;
  private errors = 0;

  constructor(
    registry: ComponentRegistry<CustomRenderer> | undefined,
    onRendered: (store: NodeStore) => void,
    onError: (message: string) => void,
  ) {
    let starting = true;
    let startupError: string | undefined;
    this.engine = new TemplateEngine(
      (store) => {
        const starts = this.starts;
        this.starts = undefined;
        const monitor = ServiceCenter.monitor;
        if (starts && monitor) {
          const end = performance.now();
          for (const [name, start] of starts) {
            try {
              monitor.onMetric(name, end - start);
            } catch {}
          }
        }
        onRendered(store);
      },
      (message) => {
        this.errors++;
        if (starting) startupError = message;
        else {
          reportRenderError(message);
          onError(message);
        }
      },
    );
    try {
      this.registry = (registry ?? new ComponentRegistry<CustomRenderer>()).fork(this.engine, ServiceCenter.components);
      if (startupError) throw new Error(startupError);
      starting = false;
    } catch (failure) {
      reportRenderError(String(failure));
      this.engine.close();
      throw failure;
    }
  }
  get isClosed() {
    return this.engine.isClosed;
  }
  private measure(name: string, operation: () => void) {
    const start = performance.now();
    const errors = this.errors;
    this.starts ??= new Map();
    const inserted = !this.starts.has(name);
    if (inserted) this.starts.set(name, start);
    operation();
    if (inserted && (this.errors !== errors || this.isClosed)) this.starts?.delete(name);
  }
  loadTemplate(input: unknown) {
    if (this.isClosed) return;
    if (ServiceCenter.monitor) this.measure('template.load', () => this.engine.load(input));
    else this.engine.load(input);
  }
  updateData(patch: unknown) {
    if (this.isClosed) return;
    if (ServiceCenter.monitor) this.measure('template.update', () => this.engine.updateData(patch));
    else this.engine.updateData(patch);
  }
  dispatch(handle: string, payload?: unknown) {
    if (!this.isClosed) this.engine.dispatch(handle, payload);
  }
  registerComponent(
    manifest: { name: string; props: Record<string, string>; children?: boolean },
    renderer: CustomRenderer,
  ) {
    if (this.isClosed) throw new Error('Template render is closed');
    this.registry.register(this.engine, manifest, renderer);
  }
  registerCatalogComponent(name: string, renderer: CustomRenderer) {
    if (this.isClosed) throw new Error('Template render is closed');
    this.registry.registerCatalog(this.engine, name, renderer);
  }
  close() {
    this.engine.close();
  }
}
