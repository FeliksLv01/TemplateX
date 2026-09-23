export interface FrameNode {id: string; type: string; text: string; action: string; disabled: boolean; x: number; y: number; width: number; height: number; fontSize: number; fontWeight: number; maxLines: number; padding: number; url?: string; description?: string; fit?: string; props?: Record<string, unknown>}
export function textStyle(spec: Pick<FrameNode, 'fontSize'|'fontWeight'|'maxLines'>) {
  return {fontFamily:'system-ui, sans-serif', fontSize:spec.fontSize+'px', fontWeight:String(spec.fontWeight),
    lineHeight:'normal', letterSpacing:'normal', whiteSpace:'pre-wrap', overflowWrap:'anywhere', overflow:'hidden',
    display:spec.maxLines > 0 ? '-webkit-box' : 'block', WebkitBoxOrient:'vertical',
    WebkitLineClamp:spec.maxLines > 0 ? String(spec.maxLines) : 'unset'} as const;
}
export interface Snapshot {revision: number; height: number; nodes: FrameNode[]}
export class ComponentRegistry<Renderer> {
  private readonly renderers = new Map<string, Renderer>();
  register(engine: {registerComponent: (manifest: {name: string; props: Record<string, string>}) => void},
           manifest: {name: string; props: Record<string, string>}, renderer: Renderer) {
    if (!manifest.name || this.renderers.has(manifest.name)) throw new Error('Invalid or duplicate custom component name');
    engine.registerComponent(manifest);
    this.renderers.set(manifest.name, renderer);
  }
  get(type: string): Renderer | undefined {return this.renderers.get(type);}
}
interface DeltaSnapshot extends Snapshot {delta?: boolean; removed?: string[]; order?: string[]}
export async function createEngine(onSnapshot: (snapshot: Snapshot) => void, onError: (error: string) => void,
                                   url = new URL('engine/templatex_wasm.js', document.baseURI).href) {
  const {default: factory} = await import(/* @vite-ignore */ url);
  const module = await factory();
  const create = module.cwrap('TemplateXWebCreate', 'number', ['number','number','number','number','number']);
  const load = module.cwrap('TemplateXWebLoad', null, ['number','string','number']);
  const registerComponent = module.cwrap('TemplateXWebRegisterComponent', null, ['number','string']);
  const dispatch = module.cwrap('TemplateXWebDispatch', null, ['number','string','string']);
  const updateData = module.cwrap('TemplateXWebUpdate', null, ['number','string']);
  const resize = module.cwrap('TemplateXWebResize', null, ['number','number']);
  const destroy = module.cwrap('TemplateXWebDestroy', null, ['number']);
  const a2uiCreate = module.cwrap('TemplateXWebA2UICreate', 'number', []);
  const a2uiApply = module.cwrap('TemplateXWebA2UIApply', 'number', ['number','string']);
  const a2uiEvent = module.cwrap('TemplateXWebA2UIEvent', 'number', ['number','string']);
  const a2uiDestroy = module.cwrap('TemplateXWebA2UIDestroy', null, ['number']);
  const probe = document.createElement('div');
  let current: Snapshot | null = null;
  Object.assign(probe.style, {position:'fixed', left:'-100000px', top:'0', visibility:'hidden', pointerEvents:'none', padding:'0', margin:'0', border:'0', boxSizing:'content-box'});
  probe.setAttribute('aria-hidden', 'true');
  document.body.appendChild(probe);
  const measure = module.addFunction((_context: number, json: number, width: number, mode: number, _height: number, _heightMode: number, outWidth: number, outHeight: number) => {
    let w = NaN, h = NaN;
    try {
      const spec = JSON.parse(module.UTF8ToString(json));
      Object.assign(probe.style, textStyle(spec), {width:mode === 1 ? `${width}px` : 'max-content', maxWidth:mode === 0 ? 'none' : `${width}px`});
      probe.textContent = spec.text;
      const rect = probe.getBoundingClientRect();
      w = Math.ceil(rect.width); h = Math.ceil(rect.height);
    } catch {
      // Report failure without unwinding a JS exception through native code.
    } finally {
      module.setValue(outWidth, w, 'float'); module.setValue(outHeight, h, 'float');
    }
  }, 'viififiii');
  const commit = module.addFunction((_context: number, snapshot: number, error: number) => {
    if (disposed) return;
    try {
      const value = JSON.parse(module.UTF8ToString(snapshot));
      if (value.error) onError(value.error);
      else {
        const next = value as DeltaSnapshot;
        if (next.delta && current) {
          const nodes = new Map(current.nodes.map(node => [node.id, node]));
          for (const id of next.removed ?? []) nodes.delete(id);
          for (const node of next.nodes) nodes.set(node.id, node);
          current = {revision: next.revision, height: next.height,
            nodes: (next.order ?? current.nodes.map(node => node.id)).map(id => nodes.get(id)!).filter(Boolean)};
        } else current = {revision: next.revision, height: next.height, nodes: next.nodes};
        onSnapshot(current);
      }
      void error;
    } catch (failure) { onError(String(failure)); }
  }, 'viii');
  const operation = module.addFunction((_context: number, _sequence: number, error: number) => {
    if (disposed) return;
    const message = module.UTF8ToString(error);
    if (message) {
      try {onError(JSON.parse(message).error || message);} catch {onError(message);}
    }
  }, 'viii');
  const handle: number = create(measure,0,commit,operation,0);
  if (!handle) {module.removeFunction(measure); module.removeFunction(commit); module.removeFunction(operation); probe.remove(); throw new Error('TemplateX engine creation failed');}
  let disposed = false;
  const alive = () => {if (disposed) throw new Error('TemplateX engine is disposed');};
  let a2uiHandle = 0;
  const processor = () => {alive(); if (!a2uiHandle) a2uiHandle = a2uiCreate(); if (!a2uiHandle) throw new Error('A2UI processor creation failed'); return a2uiHandle;};
  const decode = (pointer: number) => {const result = JSON.parse(module.UTF8ToString(pointer)); if (result.error) throw new Error(result.error); return result;};
  return {
    applyA2UI: (message: unknown): {ready?: boolean; deleted?: boolean; document?: unknown} => decode(a2uiApply(processor(), JSON.stringify(message))),
    a2uiEvent: (componentId: string): {version: 'v0.9.1'; action: {name: string; surfaceId: string; sourceComponentId: string; timestamp: string; context: Record<string, unknown>}} =>
      ({version:'v0.9.1', action:{...decode(a2uiEvent(processor(), componentId)), timestamp:new Date().toISOString()}}),
    registerComponent: (manifest: {name: string; props: Record<string, string>}) => {alive(); registerComponent(handle,JSON.stringify(manifest));},
    load: (template: unknown, width: number) => {alive(); load(handle,JSON.stringify(template),width);},
    dispatch: (eventHandle: string, payload: unknown = {}) => {alive(); dispatch(handle,eventHandle,JSON.stringify(payload));},
    updateData: (patch: unknown) => {alive(); updateData(handle,JSON.stringify(patch));},
    resize: (width: number) => {alive(); resize(handle,width);},
    dispose: () => {if (!disposed) {disposed = true; if (a2uiHandle) a2uiDestroy(a2uiHandle); destroy(handle); module.removeFunction(measure); module.removeFunction(commit); module.removeFunction(operation); probe.remove();}},
  };
}
export type Engine = Awaited<ReturnType<typeof createEngine>>;
