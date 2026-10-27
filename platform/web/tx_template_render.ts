import type { ComponentType } from 'react';
import { TXTemplateEngine, type FrameNode, type NodeStore } from './tx_template_engine';
import { TXComponentRegistry } from './tx_component_registry';

export type TXCustomRenderer = ComponentType<{ node: FrameNode }>;

// Internal assembly; application hosts use TXView.
export class TXTemplateRender {
  readonly engine: TXTemplateEngine;
  readonly registry: TXComponentRegistry<TXCustomRenderer>;
  constructor(
    registry: TXComponentRegistry<TXCustomRenderer> | undefined,
    onRendered: (store: NodeStore) => void,
    onError: (message: string) => void,
  ) {
    let starting = true;
    let startupError: string | undefined;
    this.engine = new TXTemplateEngine(onRendered, (message) => {
      if (starting) startupError = message;
      else onError(message);
    });
    try {
      this.registry = registry?.fork(this.engine) ?? new TXComponentRegistry<TXCustomRenderer>();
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
    renderer: TXCustomRenderer,
  ) {
    if (this.isClosed) throw new Error('Template render is closed');
    this.registry.register(this.engine, manifest, renderer);
  }
  registerCatalogComponent(name: string, renderer: TXCustomRenderer) {
    if (this.isClosed) throw new Error('Template render is closed');
    this.registry.registerCatalog(this.engine, name, renderer);
  }
  close() {
    this.engine.close();
  }
}
