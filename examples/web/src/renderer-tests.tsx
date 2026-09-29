import {createRoot} from 'react-dom/client';
import {flushSync} from 'react-dom';
import {createEngine, ComponentRegistry, type FrameNode} from './engine';
import {DOMRenderer} from '../../../platform/web/react_renderer';
import {NodeStore} from '../../../platform/web/node_store';
import type {ComponentType} from 'react';

export async function runRendererTests() {
  let assertions=0;
  const check=(condition:unknown,message:string) => {assertions++; if(!condition) throw new Error(message);};
  const store=new NodeStore();
  store.apply([{op:'create',id:'root',type:'Column'},{op:'create',id:'text',type:'Text'},
    {op:'insert',parent:'root',child:'text',index:0},{op:'root',id:'root'}]);
  const before=store.get('text')!.value;
  let notifications=0,structures=0;
  store.get('text')!.subscribe(()=>notifications++); store.subscribe(()=>structures++);
  try {store.apply([{op:'property',id:'text',domain:'props',name:'text',remove:false,value:'bad'},
    {op:'insert',parent:'missing',child:'text',index:0}]);} catch { /* Expected rollback. */ }
  check(store.get('text')!.value===before && notifications===0,'invalid batch must not publish');
  store.apply([{op:'property',id:'text',domain:'props',name:'value',remove:false,value:null}]);
  check(store.get('text')!.value.props.value===null && structures===0,'null is a value, property does not notify structure');
  store.apply([{op:'property',id:'text',domain:'props',name:'value',remove:true}]);
  check(!Object.hasOwn(store.get('text')!.value.props,'value'),'explicit removal');
  let frameRejected=false;
  try {store.apply(JSON.parse('[{"op":"layout","id":"text","width":10}]'));} catch {frameRejected=true;}
  check(frameRejected,'CSS renderer rejects Yoga frames');

  const errors:string[]=[], commits:number[]=[];
  const instance=await createEngine(value=>commits.push(value.size),error=>errors.push(error));
  const registry=new ComponentRegistry<ComponentType<{node:FrameNode}>>();
  let customPaints=0;
  registry.register(instance,{name:'Badge',props:{label:'string'}},({node})=>{customPaints++; return <span>{String(node.props?.label)}</span>;});
  const container=document.createElement('div'); document.body.appendChild(container);
  const root=createRoot(container);
  const actions:string[]=[];
  const onAction=(handle:string)=>actions.push(handle);
  const settle=async()=>{await new Promise(resolve=>setTimeout(resolve,0)); flushSync(()=>{});};
  const text={id:'text',type:'Text',props:{text:'${data.title}'}};
  const badge={id:'badge',type:'Badge',props:{label:'fixed'},style:{height:20}};
  const button={id:'button',type:'Button',props:{text:'Go'},events:{press:{action:'set',params:{title:'changed'}}}};
  const doc=(right=false,type='Text',width:number|undefined=80)=>({template:{root:{id:'root',type:'Column',children:[
    {id:'left',type:'Column',children:right?[]:[{...text,type,style:{width}},button]},
    {id:'right',type:'Column',children:right?[{...text,type,style:{width}},button]:[]},badge]}},data:{title:'one'}});
  try {
    instance.load(doc(),200); await settle();
    flushSync(()=>root.render(<DOMRenderer store={instance.store} registry={registry} onAction={onAction} onError={error=>{instance.dispose(); errors.push(String(error));}}/>));
    const find=(id:string)=>container.querySelector<HTMLElement>(`[data-id="${id}"]`)!;
    const original=find('text'), oldButton=find('button'), oldBadge=find('badge');
    check(original?.textContent==='one',`WASM initial typed mount: ${errors.join(';')} ${container.innerHTML}`);
    const paintCount=customPaints;
    instance.updateData({title:'two'}); instance.updateData({title:'three'}); await settle();
    check(find('text')===original && original.textContent==='three','accumulate successive mutations without replacing DOM');
    check(customPaints===paintCount,'unrelated custom component does not render');
    check(instance.debugSnapshot().nodes.find(n=>n.id==='text')?.text===original.textContent,'incremental value matches explicit debug reference');
    instance.load(doc(true),200); await settle();
    check(find('text')===original && original.parentElement===find('right'),'cross-parent move retains DOM');
    check(find('button')===oldButton && find('badge')===oldBadge,'move retains button and custom identity');
    const cleared=doc(true);
    const right=cleared.template.root.children[1];
    if('children' in right) delete (right.children[0] as {style?:unknown}).style;
    instance.load(cleared,200); await settle();
    check(original.style.width==='','style removal clears DOM property');
    instance.load(doc(true,'Button'),200); await settle();
    check(find('text')!==original && find('text').tagName==='BUTTON','same ID new type replaces DOM');
    const recreated=find('button');
    const staleClick=recreated.onclick;
    instance.load({template:{root:{id:'empty',type:'Column'}},data:{}},200);
    instance.load(doc(),200); await settle();
    check(find('button')!==recreated,'delete/recreate in one microtask gets new identity');
    recreated.click(); staleClick?.call(recreated,new PointerEvent('click'));
    check(actions.length===0,'old detached button cannot dispatch current handle');
    find('button').click(); check(actions.length===1,'live event uses current handle');
    const valid=find('text');
    instance.updateData({title:123}); await settle();
    check(errors.length===1 && find('text')===valid && valid.textContent==='one','invalid state preserves DOM');
    instance.load({template:{root:{id:'replacement',type:'Text',props:{text:'new root'}}},data:{}},200); await settle();
    check(!find('root') && find('replacement').textContent==='new root','root replacement releases hierarchy');
    instance.load({template:{root:{id:'list',type:'List',props:{items:'${data.items}'},
      template:{id:'label',type:'Text',props:{text:'${item.title}'}}}},
      data:{items:[{id:'a',title:'A'},{id:'b',title:'B'}]}},200); await settle();
    const list=find('list'), a=list.children[0], b=list.children[1];
    instance.updateData({items:[{id:'b',title:'B2'},{id:'a',title:'A'},{id:'c',title:'C'}]}); await settle();
    check(list.children[0]===b && list.children[1]===a && list.textContent==='B2AC','list reorder and insertion preserve item DOM');
    instance.updateData({items:[{id:'c',title:'C'}]}); await settle();
    check(list.children.length===1 && !a.isConnected && !b.isConnected,'list removal releases old DOM');
    instance.load({template:{root:{id:'sizing-root',type:'View',style:{width:200,aspectRatio:2},children:[
      {id:'sized-text',type:'Text',props:{text:'Auto size'},style:{width:'${data.width}',height:'auto',aspectRatio:2}},
      {id:'sized-image',type:'Image',props:{url:'asset://cover'},style:{width:'auto',height:20,aspectRatio:2}},
      {id:'sized-view',type:'View',style:{width:80,aspectRatio:2}}
    ]}},data:{width:80}},200); await settle();
    const sizedText=find('sized-text'), sizedImage=find('sized-image'), sizedView=find('sized-view');
    check(sizedText.style.width==='80px' && sizedText.style.height==='','numeric and auto dimensions reach DOM');
    check(sizedImage.style.width==='' && sizedImage.style.height==='20px','Image shares dimension style');
    check(find('sizing-root').style.aspectRatio==='2 / 1' && sizedText.style.aspectRatio==='2 / 1' &&
      sizedImage.style.aspectRatio==='2 / 1' && sizedView.style.aspectRatio==='2 / 1','View Text and Image share aspect ratio style');
    instance.updateData({width:'auto'}); await settle();
    check(find('sized-text')===sizedText && sizedText.style.width==='','dynamic auto clears fixed width in place');
    instance.updateData({width:60}); await settle();
    check(sizedText.style.width==='60px','dynamic numeric width restores fixed size');
    let rejected=false;
    instance.dispose(); try {instance.updateData({title:'late'});} catch {rejected=true;}
    check(rejected,'closed runtime rejects operations');
  } finally {instance.dispose(); flushSync(()=>root.unmount()); container.remove();}
  let failed=false;
  const failing=await createEngine(()=>{throw new Error('consumer failed');},()=>{failed=true;});
  failing.load({template:{root:{id:'x',type:'Text',props:{text:'x'}}},data:{}},200); await settle();
  let closed=false; try {failing.updateData({});} catch {closed=true;}
  check(failed && closed,'consumer failure stops dependent submissions');
  const broken=await createEngine(()=>{},()=>{});
  broken.registerComponent({name:'Missing',props:{}});
  broken.load({template:{root:{id:'missing',type:'Missing',style:{height:20}}},data:{}},200); await settle();
  const errorHost=document.createElement('div'); document.body.appendChild(errorHost);
  const errorRoot=createRoot(errorHost);
  let renderFailed=false;
  try {
    flushSync(()=>errorRoot.render(<DOMRenderer store={broken.store} registry={registry} onAction={onAction}
      onError={()=>{renderFailed=true; broken.dispose();}}/>));
    let rejected=false; try {broken.updateData({});} catch {rejected=true;}
    check(renderFailed && rejected && !errorHost.children.length,'React renderer failure closes runtime and tears down UI');
  } finally {broken.dispose(); flushSync(()=>errorRoot.unmount()); errorHost.remove();}
  return assertions;
}
