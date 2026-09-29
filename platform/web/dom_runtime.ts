import {NodeStore, type Mutation} from './node_store';

export type LogCallback = (level: 'warning' | 'error', message: string) => void;

export interface NodeStyle {width?: number; height?: number; minWidth?: number; minHeight?: number; maxWidth?: number; maxHeight?: number; aspectRatio?: number; flexGrow: number; flexShrink: number; flexDirection: 'row'|'column'; padding: number; gap: number; textAlign?: 'left'|'center'|'right'; lineHeight?: number; letterSpacing?: number}
export interface FrameNode {id: string; type: string; text: string; action: string; disabled: boolean; fontSize: number; fontWeight: number; maxLines: number; style: NodeStyle; children: FrameNode[]; url?: string; description?: string; fit?: string; placeholder?: string; props?: Record<string, unknown>}
export interface Snapshot {revision: number; root: FrameNode; nodes: FrameNode[]}
export function textStyle(spec: Pick<FrameNode, 'fontSize'|'fontWeight'|'maxLines'|'style'>) {
  return {fontFamily:'system-ui, sans-serif', fontSize:spec.fontSize+'px', fontWeight:String(spec.fontWeight),
    textAlign:spec.style.textAlign ?? 'left', lineHeight:spec.style.lineHeight ? spec.style.lineHeight+'px' : 'normal',
    letterSpacing:spec.style.letterSpacing ? spec.style.letterSpacing+'px' : 'normal',
    whiteSpace:'pre-wrap', overflowWrap:'anywhere', overflow:'hidden', display:spec.maxLines > 0 ? '-webkit-box' : 'block', WebkitBoxOrient:'vertical', WebkitLineClamp:spec.maxLines > 0 ? String(spec.maxLines) : 'unset'} as const;
}
export class ComponentRegistry<Renderer> {
  private readonly renderers = new Map<string, Renderer>();
  register(engine: {registerComponent: (manifest: {name: string; props: Record<string, string>}) => void}, manifest: {name: string; props: Record<string, string>}, renderer: Renderer) {
    if (!manifest.name || this.renderers.has(manifest.name)) throw new Error('Invalid or duplicate custom component name');
    engine.registerComponent(manifest); this.renderers.set(manifest.name, renderer);
  }
  get(type: string): Renderer | undefined {return this.renderers.get(type);}
}
function flatten(root: FrameNode): FrameNode[] {
  const nodes: FrameNode[] = [];
  const visit = (node: FrameNode) => {nodes.push(node); node.children.forEach(visit);};
  visit(root); return nodes;
}
export async function createEngine(onCommit: (store: NodeStore) => void, onError: (error: string) => void,
                                   url = new URL('engine/templatex_wasm.js', document.baseURI).href) {
  const {default: factory} = await import(/* @vite-ignore */ url);
  const module = await factory();
  const setLogging = module.cwrap('TemplateXWebSetLogging', 'number', ['number']);
  const create = module.cwrap('TemplateXWebTreeCreate', 'number', []);
  const destroy = module.cwrap('TemplateXWebTreeDestroy', null, ['number']);
  const load = module.cwrap('TemplateXWebTreeLoad', 'number', ['number','string']);
  const registerComponent = module.cwrap('TemplateXWebTreeRegisterComponent', 'number', ['number','string']);
  const updateData = module.cwrap('TemplateXWebTreeUpdate', 'number', ['number','string']);
  const dispatch = module.cwrap('TemplateXWebTreeDispatch', 'number', ['number','string','string']);
  const render = module.cwrap('TemplateXWebTreeRender', 'number', ['number']);
  const takeMutations = module.cwrap('TemplateXWebTakeMutations', 'number', ['number']);
  const a2uiCreate = module.cwrap('TemplateXWebA2UICreate', 'number', []);
  const a2uiApply = module.cwrap('TemplateXWebA2UIApply', 'number', ['number','string']);
  const a2uiEvent = module.cwrap('TemplateXWebA2UIEvent', 'number', ['number','string']);
  const a2uiDestroy = module.cwrap('TemplateXWebA2UIDestroy', null, ['number']);
  const handle: number = create();
  if (!handle) throw new Error('TemplateX engine creation failed');
  let disposed = false, pending = false, a2uiHandle = 0, inLogCallback = false;
  const store = new NodeStore();
  let operations: Mutation[] = [];
  const outsideLogger = () => {if (inLogCallback) throw new Error('TemplateX engine operations are not allowed inside a log callback');};
  const dispose = () => {outsideLogger(); if (!disposed) {disposed = true; setLogging(0); module.templatexLogCallback = undefined; operations=[]; if (a2uiHandle) a2uiDestroy(a2uiHandle); destroy(handle);}};
  const alive = () => {outsideLogger(); if (disposed) throw new Error('TemplateX engine is disposed');};
  // Each createEngine owns a separate WASM module and therefore a separate Core sink.
  // Registration may be replaced/disabled from a callback, but document reentry
  // (especially destruction during native evaluation) is not safe.
  const setLogCallback = (callback: LogCallback | null): boolean => {
    if (disposed) throw new Error('TemplateX engine is disposed');
    if (!setLogging(callback ? 1 : 0)) return false;
    module.templatexLogCallback = callback ? (level: number, message: string) => {
      inLogCallback = true;
      try {callback(level === 1 ? 'warning' : 'error', message);}
      finally {inLogCallback = false;}
    } : undefined;
    return true;
  };
  const decode = (pointer: number) => {const result = JSON.parse(module.UTF8ToString(pointer)); if (result.error) throw new Error(result.error); return result;};
  const commit = () => {
    try {operations=operations.concat(decode(takeMutations(handle)) as Mutation[]);}
    catch(failure) {dispose(); throw failure;}
    if (pending) return; pending = true;
    queueMicrotask(() => {
      pending = false; if (disposed) return;
      const batch=operations; operations=[];
      try {store.apply(batch); onCommit(store);}
      catch (failure) {dispose(); onError(String(failure));}
    });
  };
  const operate = (result: number, needsRender: boolean) => {try {decode(result); if (needsRender) commit();} catch (failure) {onError(String(failure));}};
  const processor = () => {alive(); if (!a2uiHandle) a2uiHandle = a2uiCreate(); if (!a2uiHandle) throw new Error('A2UI processor creation failed'); return a2uiHandle;};
  return {
    store,
    setLogCallback,
    debugSnapshot: (): Snapshot => {alive(); const tree=decode(render(handle)) as {revision:number; root:FrameNode}; return {...tree,nodes:flatten(tree.root)};},
    applyA2UI: (message: unknown): {ready?: boolean; deleted?: boolean; document?: unknown} => decode(a2uiApply(processor(), JSON.stringify(message))),
    a2uiEvent: (componentId: string): {version: 'v0.9.1'; action: {name: string; surfaceId: string; sourceComponentId: string; timestamp: string; context: Record<string, unknown>}} =>
      ({version:'v0.9.1', action:{...decode(a2uiEvent(processor(), componentId)), timestamp:new Date().toISOString()}}),
    registerComponent: (manifest: {name: string; props: Record<string, string>}) => {alive(); operate(registerComponent(handle,JSON.stringify(manifest)),false);},
    load: (template: unknown, _width: number) => {alive(); operate(load(handle,JSON.stringify(template)),true);},
    dispatch: (eventHandle: string, payload: unknown = {}) => {alive(); operate(dispatch(handle,eventHandle,JSON.stringify(payload)),true);},
    updateData: (patch: unknown) => {alive(); operate(updateData(handle,JSON.stringify(patch)),true);},
    resize: (_width: number) => {alive();}, // CSS handles width and reflow.
    dispose,
  };
}
export type Engine = Awaited<ReturnType<typeof createEngine>>;
export {NodeStore} from './node_store';
