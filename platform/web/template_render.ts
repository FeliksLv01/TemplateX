import type { ComponentType } from 'react';
import { TemplateEngine, type RenderNode, type NodeStore } from './template_engine';
import { ComponentRegistry } from './component_registry';

export type CustomRenderer = ComponentType<{ node: RenderNode }>;

// Internal assembly; application hosts use TemplateView.
export class TemplateRender {
  readonly engine: TemplateEngine;
  readonly registry: ComponentRegistry<CustomRenderer>;
  constructor(
    registry: ComponentRegistry<CustomRenderer> | undefined,
    onRendered: (store: NodeStore) => void,
    onError: (message: string) => void,
  ) {
    let starting = true;
    let startupError: string | undefined;
    this.engine = new TemplateEngine(onRendered, (message) => {
      if (starting) startupError = message;
      else onError(message);
    });
    try {
      this.registry = registry?.fork(this.engine) ?? new ComponentRegistry<CustomRenderer>();
      if (startupError) throw new Error(startupError);
      starting = false;
    } catch (failure) {
      this.engine.close();
      throw failure;
    }
  }
  get isClosed() {
    return this.engine.isClosed;
  }
  loadTemplate(input: unknown) {
    if (!this.isClosed) this.engine.load(input);
  }
  updateData(patch: unknown) {
    if (!this.isClosed) this.engine.updateData(patch);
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
