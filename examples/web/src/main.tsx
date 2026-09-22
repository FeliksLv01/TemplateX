import {useEffect, useRef, useState} from 'react';
import {createRoot} from 'react-dom/client';
import {createEngine, textStyle, type Engine, type Snapshot} from './engine';
import template from '../../shared/card.json';
import '../style.css';

function App() {
  const engine = useRef<Engine | null>(null);
  const [snapshot, setSnapshot] = useState<Snapshot | null>(null);
  const [width, setWidth] = useState(390);
  const [viewport, setViewport] = useState(window.innerWidth);
  const [error, setError] = useState('');
  const actualWidth = Math.max(160, Math.min(width, viewport - 32));
  const widthRef = useRef(actualWidth); widthRef.current = actualWidth;
  const refresh = () => {engine.current?.resize(widthRef.current);};
  useEffect(() => {
    let disposed = false;
    createEngine(setSnapshot, setError).then(instance => {
      if(disposed) {instance.dispose();return;}
      engine.current = instance;
      instance.load(template, widthRef.current);
      document.fonts.ready.then(() => {if (!disposed) refresh();});
    }).catch(e => setError(String(e)));
    return () => {disposed = true; engine.current?.dispose(); engine.current=null;};
  }, []);
  useEffect(() => {try {refresh();}catch(e){setError(String(e));}},[actualWidth]);
  useEffect(() => {const changed=()=>{try {refresh();}catch(e){setError(String(e));}}; document.fonts.addEventListener('loadingdone',changed); return()=>document.fonts.removeEventListener('loadingdone',changed);},[]);
  useEffect(() => {const resize=()=>setViewport(window.innerWidth); window.addEventListener('resize',resize);return()=>window.removeEventListener('resize',resize);},[]);
  const act = (id?:string) => {try{if(id) engine.current?.dispatch(id);else engine.current?.load(template,widthRef.current);setError('');}catch(e){setError(String(e));}};
  return <><header><span className="brand">T<span>×</span></span><span>TemplateX <small>ENGINE LAB / 001</small></span><span className="live">● REACT · YOGA · WASM</span></header>
    <main><section className="intro"><p className="kicker">ONE TEMPLATE. EVERY SCREEN.</p><h1>一张卡片，<br/>四端同频。</h1><p>JSON 定义内容，C++ 处理数据，<br/>Yoga 计算布局。点击，看看变化。</p><div className="chips">{['iOS','Android','Electron','Web'].map(x=><span key={x}>{x}</span>)}</div><label htmlFor="size">预览宽度 <output>{actualWidth}</output> px</label><input id="size" type="range" min="320" max="520" value={width} onChange={e=>setWidth(Number(e.target.value))}/><button id="reset" disabled={!snapshot} onClick={()=>act()}>重置卡片 ↗</button><p id="diagnostic" role="status">{error || (snapshot ? '引擎已就绪 · 数据版本 '+snapshot.revision : '正在加载引擎…')}</p><small>刷新使用本地模拟数据，无网络请求。</small></section>
    <section className="preview"><div className="caption">LIVE PREVIEW <span>REV {String(snapshot?.revision || 0).padStart(2,'0')}</span></div><div id="card" aria-label="TemplateX 卡片" style={{width:actualWidth,height:snapshot?.height || 300}}>
      {snapshot?.nodes.filter(n=>n.type==='Text'||n.type==='Button'||n.id.endsWith('/row')).map(n=>{
        const className='node '+(n.type==='Button'?'button':n.type==='Text'?'text':'row')+' '+n.id.split('/').at(-1)+(n.id==='refresh'?' secondary':'');
        const style={left:n.x,top:n.y,width:n.width,height:n.height,...(n.type==='Text'||n.type==='Button'?textStyle(n):{}),padding:n.type==='Text'?n.padding:undefined};
        return n.type==='Button' ? <button key={n.id} data-id={n.id} className={className} style={style} disabled={n.disabled || !n.action} onClick={()=>act(n.action)}>{n.text}</button> : <div key={n.id} data-id={n.id} className={className} style={style}>{n.text}</div>;
      })}
    </div><div id="metrics">{snapshot && snapshot.nodes.length+' nodes · '+actualWidth+' × '+snapshot.height+' · React + Vite'}</div></section></main></>;
}
createRoot(document.getElementById('root')!).render(<App/>);
