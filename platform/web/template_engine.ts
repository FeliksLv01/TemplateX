import { ServiceCenter } from './service_center';
import { currentTheme, observeTheme } from './configuration';
export { Configuration } from './configuration';
export type { ThemeTokenProvider, ThemeTokens, ThemeFont } from './configuration';
import { A2UIAdapter } from './a2ui_adapter';
import { TemplateAssembler, type HostAction } from './template_assembler';
import { NodeStore, type Mutation } from './node_store';
import type { GeneratedNodeProperties } from './generated_node_properties';

export type LogLevel = 'warning' | 'error';
export type LogCallback = (level: LogLevel, message: string) => void;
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
export interface RenderNode {
  id: string;
  type: string;
  text: string;
  action: string;
  disabled: boolean;
  fontSize: number;
  fontWeight: number;
  maxLines: number;
  style: NodeStyle;
  children: RenderNode[];
  url?: string;
  description?: string;
  fit?: string;
  placeholder?: string;
  props?: Record<string, unknown>;
  typed?: GeneratedNodeProperties;
}
export interface RenderSnapshot {
  revision: number;
  root: RenderNode;
  nodes: RenderNode[];
}
export function textStyle(spec: Pick<RenderNode, 'fontSize' | 'fontWeight' | 'maxLines' | 'style'>) {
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
export class TemplateEngine {
  onHostAction?: (action: HostAction) => void;
  private readonly runtime = new TemplateAssembler();
  private readonly surface = new A2UIAdapter();
  readonly store = new NodeStore();
  private closed = false;
  private pending = false;
  private inLogCallback = false;
  private operations: Mutation[] = [];
  private logger: LogCallback | null = null;
  private readonly stopObservingTheme: () => void;

  constructor(
    private readonly onCommit: (store: NodeStore) => void,
    private readonly onError: (error: string) => void,
  ) {
    this.runtime.updateTheme(currentTheme());
    this.stopObservingTheme = observeTheme((tokens) => this.operate(() => this.runtime.updateTheme(tokens)));
  }
  get isClosed() {
    return this.closed;
  }
  private outsideLogger() {
    if (this.inLogCallback) throw new Error('TemplateX engine operations are not allowed inside a log callback');
  }
  private alive() {
    this.outsideLogger();
    if (this.closed) throw new Error('TemplateX engine is closed');
  }
  close() {
    this.outsideLogger();
    if (this.closed) return;
    this.stopObservingTheme();
    this.closed = true;
    this.logger = null;
    this.operations = [];
  }
  private report(failure: unknown) {
    const message = String(failure);
    const service = ServiceCenter.logger;
    if (this.logger || service) {
      this.inLogCallback = true;
      try {
        if (this.logger) this.logger('error', message);
        else service?.log('error', message);
      } catch {
      } finally {
        this.inLogCallback = false;
      }
    }
    this.onError(message);
  }
  private commit(delta: Mutation[]) {
    this.operations.push(...delta);
    if (this.pending) return;
    this.pending = true;
    queueMicrotask(() => {
      this.pending = false;
      if (this.closed) return;
      const batch = this.operations;
      this.operations = [];
      try {
        this.store.apply(batch);
        this.onCommit(this.store);
      } catch (failure) {
        this.close();
        this.onError(String(failure));
      }
    });
  }
  private operate(action: () => Mutation[]) {
    this.alive();
    try {
      this.commit(action());
    } catch (failure) {
      this.report(failure);
    }
  }
  setLogCallback(callback: LogCallback | null): boolean {
    if (this.closed) throw new Error('TemplateX engine is closed');
    this.logger = callback;
    return true;
  }
  debugSnapshot(): RenderSnapshot {
    this.alive();
    return this.runtime.snapshot() as RenderSnapshot;
  }
  applyA2UI(message: unknown) {
    this.alive();
    return this.surface.apply(message);
  }
  a2uiEvent(componentId: string) {
    this.alive();
    return {
      version: 'v0.9.1' as const,
      action: { ...this.surface.event(componentId), timestamp: new Date().toISOString() },
    };
  }
  registerComponent(manifest: { name: string; props: Record<string, string>; children?: boolean }) {
    this.alive();
    try {
      this.runtime.register(manifest);
    } catch (failure) {
      this.report(failure);
    }
  }
  load(template: unknown, _width = 0) {
    this.operate(() => this.runtime.load(template));
  }
  dispatch(eventHandle: string, payload: unknown = {}) {
    const records: HostAction[] = [];
    this.operate(() => this.runtime.dispatch(eventHandle, payload, (record) => records.push(record)));
    for (const record of records) this.onHostAction?.(record);
  }
  updateData(patch: unknown) {
    this.operate(() => this.runtime.update(patch));
  }
  setListWindow(id: string, first: number, count: number) {
    this.operate(() => this.runtime.setListWindow(id, first, count));
  }
  resize(_width: number) {
    this.alive();
  }
}
export { NodeStore } from './node_store';
export { ComponentRegistry } from './component_registry';
