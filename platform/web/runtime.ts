export interface FrameNode {id: string; type: string; text: string; action: string; disabled: boolean; x: number; y: number; width: number; height: number; fontSize: number; fontWeight: number; maxLines: number; padding: number}
export function textStyle(spec: Pick<FrameNode, 'fontSize'|'fontWeight'|'maxLines'>) {
  return {fontFamily:'system-ui, sans-serif', fontSize:spec.fontSize+'px', fontWeight:String(spec.fontWeight),
    lineHeight:'normal', letterSpacing:'normal', whiteSpace:'pre-wrap', overflowWrap:'anywhere', overflow:'hidden',
    display:spec.maxLines > 0 ? '-webkit-box' : 'block', WebkitBoxOrient:'vertical',
    WebkitLineClamp:spec.maxLines > 0 ? String(spec.maxLines) : 'unset'} as const;
}
export interface Snapshot {revision: number; height: number; nodes: FrameNode[]}
export async function createEngine(onSnapshot: (snapshot: Snapshot) => void, onError: (error: string) => void,
                                   url = new URL('engine/templatex_wasm.js', document.baseURI).href) {
  const {default: factory} = await import(/* @vite-ignore */ url);
  const module = await factory();
  const create = module.cwrap('TemplateXWebCreate', 'number', ['number','number','number','number','number']);
  const load = module.cwrap('TemplateXWebLoad', null, ['number','string','number']);
  const dispatch = module.cwrap('TemplateXWebDispatch', null, ['number','string','string']);
  const updateData = module.cwrap('TemplateXWebUpdate', null, ['number','string']);
  const resize = module.cwrap('TemplateXWebResize', null, ['number','number']);
  const destroy = module.cwrap('TemplateXWebDestroy', null, ['number']);
  const probe = document.createElement('div');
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
      if (value.error) onError(value.error); else onSnapshot(value);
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
  return {
    load: (template: unknown, width: number) => {alive(); load(handle,JSON.stringify(template),width);},
    dispatch: (eventHandle: string, payload: unknown = {}) => {alive(); dispatch(handle,eventHandle,JSON.stringify(payload));},
    updateData: (patch: unknown) => {alive(); updateData(handle,JSON.stringify(patch));},
    resize: (width: number) => {alive(); resize(handle,width);},
    dispose: () => {if (!disposed) {disposed = true; destroy(handle); module.removeFunction(measure); module.removeFunction(commit); module.removeFunction(operation); probe.remove();}},
  };
}
export type Engine = Awaited<ReturnType<typeof createEngine>>;
