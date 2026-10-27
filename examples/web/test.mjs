import {chromium, _electron as electron} from 'playwright';
import assert from 'node:assert/strict';
import {mkdir} from 'node:fs/promises';
const evidence = new URL('../../out/evidence/', import.meta.url);
await mkdir(evidence, {recursive:true});
async function verify(page, platform) {
  const errors=[];
  page.on('pageerror', e=>errors.push(e.message));
  await page.locator('[data-id="headline"]').waitFor();
  assert.equal(await page.locator('[data-id="headline"]').textContent(),'今天，专注做好三件事');
  assert.equal(await page.locator('[data-id="compositionClicks/label"]').textContent(),'组合组件 · 点击');
  assert.equal(await page.locator('[data-id="compositionItems/label"]').textContent(),'组合组件 · 列表');
  assert.equal(await page.locator('[data-id="compositionClicks/value"]').textContent(),'未触发');
  assert.equal(await page.locator('[data-id="compositionItems/value"]').textContent(),'3 项');
  assert.equal(await page.locator('#card .row').count(),3);
  await page.evaluate(() => {window.savedHeadline=document.querySelector('[data-id="headline"]'); window.savedEdit=document.querySelector('[data-id="edit"]');});
  const initialHeight = await page.locator('#card').evaluate(e=>e.clientHeight);
  await page.screenshot({path:new URL(platform+'-initial.png',evidence).pathname,fullPage:true});
  await page.locator('[data-id="edit"]').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="headline"]')?.textContent==='文本已更新，四端同一份逻辑');
  await page.waitForFunction(()=>document.querySelector('[data-id="compositionClicks/value"]')?.textContent==='已触发');
  await page.evaluate(() => {
    const button = document.querySelector('[data-id="edit"]');
    button.click(); button.click();
  });
  await page.waitForFunction(()=>document.querySelector('[data-id="status"]')?.textContent?.includes('奇数次点击'));
  await page.locator('[data-id="refresh"]').click();
  await page.waitForFunction(()=>document.querySelectorAll('#card .row').length===2);
  assert.equal(await page.locator('[data-id="headline"]').textContent(),'刷新完成，开始下一步');
  assert.equal(await page.locator('[data-id="compositionItems/value"]').textContent(),'2 项');
  assert.ok(await page.locator('#card').evaluate(e=>e.clientHeight)<initialHeight);
  await page.screenshot({path:new URL(platform+'-refreshed.png',evidence).pathname,fullPage:true});
  assert.equal(await page.evaluate(() => window.savedHeadline===document.querySelector('[data-id="headline"]') && window.savedEdit===document.querySelector('[data-id="edit"]')),true,'property and list updates retain DOM identity');
  await page.locator('#reset').click();
  await page.waitForFunction(()=>document.querySelectorAll('#card .row').length===3);
  await page.waitForFunction(()=>document.querySelector('[data-id="compositionClicks/value"]')?.textContent==='未触发');
  await page.locator('#size').fill('320');
  await page.waitForFunction(()=>document.querySelector('#card')?.clientWidth===320);
  assert.equal(errors.length,0,errors.join('\n'));
  if (platform === 'web') {
    const logging = await page.evaluate(async () => {
      const {TXTemplateEngine} = await import('/src/templatex.ts');
      const logs=[], failures=[];
      let commits=0, replacement=0, otherLogs=0, reentryRejected=false;
      const instance=await new TXTemplateEngine(()=>commits++, error=>failures.push(error));
      const other=await new TXTemplateEngine(()=>{}, ()=>{});
      const invalid=()=>instance.registerComponent({name:'',props:{}});
      try {
        invalid(); // No logger is required for operation errors.
        instance.setLogCallback((level,message)=>{logs.push([level,message]); throw new Error('host logger failure');});
        invalid(); invalid();
        instance.setLogCallback(()=>{replacement++; instance.setLogCallback(null);});
        invalid(); invalid();
        instance.setLogCallback(()=>{try {instance.close();} catch {reentryRejected=true;}});
        invalid();
        other.setLogCallback(()=>otherLogs++);
        instance.setLogCallback(null);
        invalid();
        other.registerComponent({name:'',props:{}});
        instance.load({template:{root:{id:'root',type:'View'}},data:{}},320);
        await new Promise(resolve=>queueMicrotask(resolve));
        instance.close();
        let closed=false;
        try {instance.setLogCallback(()=>{});} catch {closed=true;}
        return {logs,errors:failures.length,replacement,otherLogs,reentryRejected,commits,closed};
      } finally {instance.close(); other.close();}
    });
    assert.equal(logging.logs.length,2);
    assert.ok(logging.logs.every(([level,message])=>level==='error' && message.length>0));
    assert.deepEqual({...logging,logs:undefined},{logs:undefined,errors:7,replacement:1,otherLogs:1,reentryRejected:true,commits:1,closed:true});
    console.log('PASS web host logging: errors, throwing callback, replacement, disable, isolation, safe close');
    const viewAssertions=await page.evaluate(async()=> (await import('/src/tx-view-tests.tsx')).runTXViewTests());
    console.log(`PASS web TXView lifecycle: ${viewAssertions} assertions`);
    const assertions=await page.evaluate(async()=> (await import('/src/renderer-tests.tsx')).runRendererTests());
    console.log(`PASS web typed renderer: ${assertions} assertions`);
    const expressions=await page.evaluate(async()=> (await import('/src/expression-tests.ts')).runExpressionTests());
    console.log(`PASS web generated TypeScript expression parser: ${expressions} assertions`);
    const incremental=await page.evaluate(async()=> (await import('/src/incremental-tests.ts')).runIncrementalTests());
    console.log(`PASS web dependency updates and subtree reuse: ${incremental} assertions`);
    const generatedProps=await page.evaluate(async()=>{
      const {TXTemplateEngine}=await import('/src/templatex.ts');
      const errors=[];
      const instance=await new TXTemplateEngine(()=>{},error=>errors.push(error));
      instance.load({template:{root:{id:'text',type:'Text',props:{text:'hello',disabled:true}}},data:{}},320);
      instance.load({template:{root:{id:'button',type:'Button',props:{text:'go',disabled:'true'}}},data:{}},320);
      instance.close();return errors;
    });
    assert.equal(generatedProps.length,2);
    assert.ok(generatedProps[0].includes('unsupported'));
    assert.ok(generatedProps[1].includes('boolean'));
    console.log('PASS web generated component prop applicability and primitive type');
    const composition = await page.evaluate(async () => {
      const {TXTemplateEngine} = await import('/src/templatex.ts');
      let resolve, reject;
      const ready = new Promise((yes,no) => {resolve=yes; reject=no;});
      const instance = await new TXTemplateEngine(() => resolve(instance.debugSnapshot()), reject);
      instance.load({template:{components:{Label:{props:{value:'string'},root:{id:'root',type:'Text',props:{text:'${props.value}'},style:{height:20}}}},root:{id:'page',type:'Column',children:[{id:'left',type:'Component',component:'Label',props:{value:'${data.left}'}},{id:'right',type:'Component',component:'Label',props:{value:'${data.right}'}}]}},data:{left:'One',right:'Two'}},200);
      const frame = await ready;
      instance.close();
      return frame.nodes.filter(node => node.type==='Text').map(node => [node.id,node.text]);
    });
    assert.deepEqual(composition,[['left/root','One'],['right/root','Two']]);
    const custom = await page.evaluate(async () => {
      const {TXTemplateEngine, TXComponentRegistry} = await import('/src/templatex.ts');
      const frames = [];
      const errors = [];
      const instance = await new TXTemplateEngine(() => frames.push(instance.debugSnapshot()), error => errors.push(error));
      const registry = new TXComponentRegistry();
      registry.register(instance, {name:'BusinessBadge',props:{label:'string'}}, node => node.props.label);
      instance.load({template:{root:{id:'badge',type:'BusinessBadge',props:{label:'${data.label}'},style:{height:24}}},data:{label:'Draft'}},200);
      await new Promise((resolve,reject) => {const start=Date.now();const poll=()=>frames.length?resolve():Date.now()-start>3000?reject(new Error('custom load timeout')):setTimeout(poll,10);poll();});
      instance.updateData({label:'Published'});
      await new Promise((resolve,reject) => {const start=Date.now();const poll=()=>frames.at(-1)?.nodes[0]?.props?.label==='Published'?resolve():Date.now()-start>3000?reject(new Error('custom update timeout')):setTimeout(poll,10);poll();});
      const latest = frames.at(-1).nodes[0];
      const result = {type:latest.type,height:latest.style.height,label:registry.get(latest.type)(latest),errors};
      instance.close(); return result;
    });
    assert.deepEqual(custom,{type:'BusinessBadge',height:24,label:'Published',errors:[]});
    const card = await page.evaluate(async () => {
      const {TXTemplateEngine} = await import('/src/templatex.ts');
      let resolveSnapshot;
      const snapshot = new Promise(resolve => {resolveSnapshot = resolve;});
      const instance = await new TXTemplateEngine(() => resolveSnapshot(instance.debugSnapshot()), error => {throw new Error(error);});
      instance.load({template:{root:{id:'surface',type:'Card',children:[{id:'body',type:'View',style:{height:20}}]}},data:{}},200);
      const frame = await snapshot;
      instance.close();
      return {card:frame.root.type,padding:frame.root.style.padding,childHeight:frame.root.children[0].style.height};
    });
    assert.deepEqual(card,{card:'Card',padding:16,childHeight:20});
    const cardPaint = await page.evaluate(() => {
      const element = document.createElement('div');
      element.className = 'surface-card';
      document.body.appendChild(element);
      const style = getComputedStyle(element);
      const result = {radius:style.borderRadius,border:style.borderWidth,shadow:style.boxShadow};
      element.remove();
      return result;
    });
    assert.equal(cardPaint.radius,'12px');
    assert.equal(cardPaint.border,'1px');
    assert.notEqual(cardPaint.shadow,'none');
    const image = await page.evaluate(async () => {
      const {TXTemplateEngine, browserImageLoader} = await import('/src/templatex.ts');
      const url = 'data:image/svg+xml,%3Csvg xmlns="http://www.w3.org/2000/svg" width="2" height="1"/%3E';
      let resolveSnapshot;
      const snapshot = new Promise(resolve => {resolveSnapshot = resolve;});
      const instance = await new TXTemplateEngine(() => resolveSnapshot(instance.debugSnapshot()), error => {throw new Error(error);});
      instance.load({template:{root:{id:'image',type:'Image',props:{url,description:'test image',fit:'contain'},style:{aspectRatio:2}}},data:{}},200);
      const frame = (await snapshot).nodes[0];
      const element = document.createElement('img');
      const cleanup = browserImageLoader.load(frame.url, element);
      await element.decode();
      const result = {aspectRatio:frame.style.aspectRatio,alt:frame.description,naturalWidth:element.naturalWidth};
      cleanup(); instance.close();
      return result;
    });
    assert.deepEqual(image,{aspectRatio:2,alt:'test image',naturalWidth:2});
    const delivered = await page.evaluate(async () => {
      const {TXTemplateEngine} = await import('/src/templatex.ts');
      let loaded;
      const ready = new Promise(resolve => {loaded = resolve;});
      const errors = [];
      const instance = await new TXTemplateEngine(() => loaded(), error => errors.push(error));
      instance.load({template:{root:{id:'text',type:'Text',props:{text:'ready'}}},data:{}},390);
      await ready;
      instance.dispatch('invalid'); instance.resize(320);
      await new Promise(resolve => setTimeout(resolve,100));
      instance.close();
      return errors;
    });
    assert.equal(delivered.length,1,'operation error must survive visual coalescing');
    assert.ok(delivered[0].includes('event handle'));
    const cancelled = await page.evaluate(async () => {
      const {TXTemplateEngine} = await import('/src/templatex.ts');
      let commits = 0;
      const instance = await new TXTemplateEngine(() => {commits++;}, () => {commits++;});
      instance.load({template:{root:{id:'text',type:'Text',props:{text:'pending'}}},data:{}},390);
      instance.close();
      await new Promise(resolve => setTimeout(resolve,60));
      return commits;
    });
    assert.equal(cancelled,0,'disposed engine must not call removed WASM callbacks');
    const framing = await page.evaluate(async () => {
      const {A2UIJsonlFramer} = await import('/src/a2ui-jsonl.ts');
      const framer = new A2UIJsonlFramer();
      const messages = [];
      const text = '{"id":1}\n{"id":2}\n';
      framer.pushDelta(text.slice(0, 5), value => messages.push(value.id));
      framer.pushCumulative(text, value => messages.push(value.id));
      framer.pushCumulative(text, value => messages.push(value.id));
      framer.finish(value => messages.push(value.id));
      let rejected = false;
      try {framer.pushCumulative('changed', value => messages.push(value.id));}
      catch {rejected = true;}
      return {messages, rejected};
    });
    assert.deepEqual(framing,{messages:[1,2],rejected:true});
  }
  if (platform === 'web') {
    const styled = await page.evaluate(async () => {
      const {verifyStyledCatalog} = await import('/src/a2ui-catalog-tests.ts');
      return verifyStyledCatalog();
    });
    assert.equal(styled.root.backgroundColor,'#245D4C');
    assert.equal(styled.text.color,'#FFFFFF');
    for (const style of [styled.root,styled.body,styled.inner]) assert.equal(style.overflow,'visible');
    assert.ok(styled.invalid && styled.basicRejects);
    await page.evaluate(async () => {
      const {mountA2UIListTest} = await import('/src/a2ui-list-tests.tsx');
      window.listTest = await mountA2UIListTest();
    });
    const listHost = page.locator('#a2ui-list-test');
    await listHost.locator('[data-id="button4"]').waitFor();
    const listSizes = await listHost.evaluate(host => {
      const h = host.querySelector('[data-id="horizontal"]');
      const v = host.querySelector('[data-id="vertical"]');
      h.scrollLeft = h.scrollWidth; v.scrollTop = v.scrollHeight;
      window.savedA2UIList = h;
      return {width:h.clientWidth, contentWidth:h.scrollWidth, x:h.scrollLeft, height:v.clientHeight, contentHeight:v.scrollHeight, y:v.scrollTop};
    });
    assert.ok(listSizes.contentWidth > listSizes.width + 300, JSON.stringify(listSizes));
    assert.ok(listSizes.x > 300 && listSizes.y > 100, JSON.stringify(listSizes));
    assert.equal(listSizes.height,420);
    await listHost.locator('[data-id="button4"]').click();
    assert.equal(await page.evaluate(()=>window.listTest.action().action.context.index),4);
    await page.screenshot({path:new URL('web-a2ui-list-scrolled.png',evidence).pathname,fullPage:true});
    await page.evaluate(()=>window.listTest.shrink());
    await page.waitForFunction(()=>document.querySelector('#a2ui-list-test [data-id="vertical"]').clientHeight<100);
    assert.equal(await listHost.locator('[data-id="vertical"]').evaluate(v=>v.scrollTop),0);
    assert.equal(await page.evaluate(()=>window.savedA2UIList===document.querySelector('#a2ui-list-test [data-id="horizontal"]')),true);
    await listHost.evaluate(host=>host.style.width='240px');
    assert.ok(await listHost.locator('[data-id="horizontal"]').evaluate(h=>h.clientWidth<=240 && h.scrollWidth>h.clientWidth));
    assert.deepEqual(await page.evaluate(()=>window.listTest.errors),[]);
    await page.evaluate(()=>window.listTest.close());

  }
  await page.locator('#mode-a2ui').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="title"]')?.textContent==='今天的待办');
  assert.equal(await page.locator('[data-id="__a2ui_list_0_item_template"]').textContent(),'阅读 A2UI 消息');
  assert.equal(await page.locator('[data-id="__a2ui_list_1_item_template"]').textContent(),'确认组件树');
  await page.locator('[data-id="update_button"]').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="title"]')?.textContent==='Agent 已更新 1 次');
  assert.equal(await page.locator('[data-id="__a2ui_list_1_item_template"]').textContent(),'第 1 次点击后的待办');
  assert.match(await page.locator('#a2ui-event').textContent(),/previousClicks=0/);
  await page.locator('[data-id="update_button"]').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="title"]')?.textContent==='Agent 已更新 2 次');
  assert.match(await page.locator('#a2ui-event').textContent(),/previousClicks=1/);
  await page.locator('#reset').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="title"]')?.textContent==='今天的待办');
  await page.locator('#mode-dsl').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="headline"]')?.textContent==='今天，专注做好三件事');
  assert.equal(errors.length,0,errors.join('\n'));
  console.log('PASS '+platform+': DSL and A2UI create, event, data update, reset, mode switch');
}
if(process.argv.includes('--electron')) {
  const app=await electron.launch({args:['electron.cjs'],cwd:new URL('.',import.meta.url).pathname});
  try {await verify(await app.firstWindow(),'electron');} finally {await app.close();}
} else {
  const browser=await chromium.launch({channel:'chrome'});
  try {
    const page=await browser.newPage({viewport:{width:1100,height:920}});
    await page.goto('http://127.0.0.1:4173');
    await verify(page,'web');
    await page.goto('http://127.0.0.1:4173/?typed-list');
    await page.locator('[data-id="feed/a/title/cell/root"]').waitFor();
    assert.equal(await page.locator('[data-id="feed/a/title/cell/root"]').textContent(),'First title');
    assert.equal(await page.locator('[data-id="feed/b/note/cell/root"]').textContent(),'A reusable note');
    await page.screenshot({path:new URL('web-typed-list.png',evidence).pathname,fullPage:true});
    console.log('PASS web: typed list cells select reusable components');
    await page.goto('http://127.0.0.1:4173/?virtual-list');
    await page.locator('[data-id="feed/0/note/cell/root"]').waitFor();
    assert.ok(await page.locator('[data-id="feed"] [data-id$="/cell/root"]').count() <= 32);
    await page.locator('[data-id="feed"]').evaluate(node => { node.scrollTop = 44 * 75; node.dispatchEvent(new Event('scroll')); });
    await page.waitForFunction(() => [...document.querySelectorAll('[data-id="feed"] [data-id$="/cell/root"]')]
      .some(node => Number(node.getAttribute('data-id').split('/')[1]) >= 60));
    assert.equal(await page.locator('[data-id="feed/0/note/cell/root"]').count(),0);
    assert.ok(await page.locator('[data-id="feed"] [data-id$="/cell/root"]').count() <= 32);
    console.log('PASS web: virtual list creates bounded visible window');
    await page.goto('http://127.0.0.1:4173/?rich-list');
    await page.locator('[data-id="feed/0/photo/cell/image"]').waitFor();
    await page.waitForFunction(() => {
      const image = document.querySelector('[data-id="feed/0/photo/cell/image"]');
      return image instanceof HTMLImageElement && image.complete && image.naturalWidth > 0;
    }, undefined, {timeout:30000});
    assert.equal(await page.locator('[data-id="feed/0/photo/cell/root"]').evaluate(node => getComputedStyle(node).borderTopWidth),'2px');
    assert.notEqual(await page.locator('[data-id="feed/0/photo/cell/root"]').evaluate(node => getComputedStyle(node).boxShadow),'none');
    assert.equal(await page.locator('[data-id="feed/0/photo/cell/image-frame"]').count(),1);
    await page.locator('[data-id="feed/0/photo/cell/tap"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="selection"]')?.textContent === '已选行：0');
    console.log('PASS web: rich list image, nested views, border, shadow, cell action');
    await page.goto('http://127.0.0.1:4173/?horizontal-list');
    await page.locator('[data-id="feed/0/photo/cell/root"]').waitFor();
    assert.equal(await page.locator('[data-id="feed"]').evaluate(node => getComputedStyle(node).flexDirection),'row');
    assert.ok(await page.locator('[data-id="feed"]').evaluate(node => node.scrollWidth > node.clientWidth));
    const firstSelection = page.locator('[data-id="feed/0/photo/cell/tap"]');
    const secondSelection = page.locator('[data-id="feed/1/photo/cell/tap"]');
    await firstSelection.click();
    await page.waitForFunction(() => document.querySelector('[data-id="feed/0/photo/cell/tap"]')?.textContent === '已选中');
    assert.equal(await page.locator('[data-id="feed/0/photo/cell/root"]').evaluate(node => getComputedStyle(node).borderTopColor), 'rgb(209, 139, 41)');
    await secondSelection.click();
    await page.waitForFunction(() => document.querySelector('[data-id="feed/1/photo/cell/tap"]')?.textContent === '已选中');
    assert.equal(await firstSelection.textContent(), '选中');
    assert.equal(await page.locator('[data-id="feed/0/photo/cell/root"]').evaluate(node => getComputedStyle(node).borderTopColor), 'rgb(36, 93, 76)');
    await page.screenshot({path: '../../out/evidence/web-horizontal-selection.png'});
    await page.locator('[data-id="feed"]').evaluate(node => { node.scrollLeft = 170 * 20; node.dispatchEvent(new Event('scroll')); });
    await page.locator('[data-id="feed/23/photo/cell/root"]').waitFor();
    assert.ok(await page.locator('[data-id="feed"] [data-id$="/cell/root"]').count() <= 32);
    await page.locator('[data-id="feed"]').evaluate(node => { node.scrollLeft = 0; node.dispatchEvent(new Event('scroll')); });
    await secondSelection.waitFor();
    assert.equal(await secondSelection.textContent(), '已选中');
    assert.equal(await firstSelection.textContent(), '选中');
    console.log('PASS web: horizontal list selection survives window reuse; bounded last cell');
    await page.goto('http://127.0.0.1:4173/?list-stress');
    await page.locator('[data-id="feed/0/photo/cell/root"]').waitFor();
    await page.locator('[data-id="feed"]').evaluate(node => { node.scrollTop = 1600; });
    await page.waitForTimeout(300);
    const anchorState = () => page.locator('[data-id="feed"]').evaluate(node => {
      const top = node.getBoundingClientRect().top;
      const cells = [...node.children].filter(cell => cell.dataset.id && cell.getBoundingClientRect().bottom > top + 8);
      const cell = cells[0];
      return {id:cell?.dataset.id, distance:cell?.getBoundingClientRect().top - top, count:cells.length};
    });
    const anchor = await anchorState();
    assert.ok(anchor.id);
    await page.locator('[data-id="prepend"]').click();
    await page.waitForTimeout(300);
    const inserted = await anchorState();
    assert.equal(inserted.id,anchor.id,'head insertion retains first visible key');
    assert.ok(Math.abs(inserted.distance-anchor.distance) < 1,'head insertion retains anchor distance');
    await page.locator('[data-id="reorder"]').click();
    await page.waitForTimeout(300);
    const reordered = await anchorState();
    assert.equal(reordered.id,anchor.id,'reorder retains first visible key');
    assert.ok(Math.abs(reordered.distance-anchor.distance) < 1,'reorder retains anchor distance');
    await page.locator('[data-id="grow"]').click();
    await page.waitForTimeout(300);
    const grown = await anchorState();
    assert.equal(grown.id,anchor.id,'row resize retains first visible key');
    assert.ok(Math.abs(grown.distance-anchor.distance) < 1,'row resize retains anchor distance');
    assert.ok(await page.locator('[data-id="feed"] [data-id$="/cell/root"]').count() <= 32);
    await page.screenshot({path:new URL('web-list-stress.png',evidence).pathname,fullPage:true});
    console.log('PASS web: variable-size list preserves keyed anchor on insert, reorder and resize');
    await page.goto('http://127.0.0.1:4173/?scroll');
    await page.locator('[data-id="vertical"]').waitFor();
    const viewport = page.locator('[data-id="vertical"]');
    assert.equal(await viewport.evaluate(node => Math.round(node.getBoundingClientRect().height)),260);
    assert.ok(await viewport.evaluate(node => node.scrollHeight > 2000));
    await viewport.evaluate(node => { node.scrollTop = node.scrollHeight; });
    assert.ok(await viewport.evaluate(node => node.scrollTop > 1800));
    const horizontalScroll = page.locator('[data-id="horizontal"]');
    assert.ok(await horizontalScroll.evaluate(node => node.scrollWidth > 1400));
    await horizontalScroll.evaluate(node => { node.scrollLeft = node.scrollWidth; });
    assert.ok(await horizontalScroll.evaluate(node => node.scrollLeft > 1000));
    await page.screenshot({path:new URL('web-scroll.png',evidence).pathname,fullPage:true});
    console.log('PASS web: Scroll retains viewport and scrolls full content on both axes');
    await page.goto('http://127.0.0.1:4173/?images');
    await page.waitForFunction(() => ['image-one','image-two','image-three'].every(id => {
      const image = document.querySelector(`[data-id="${id}"]`);
      return image instanceof HTMLImageElement && image.complete && image.naturalWidth > 0;
    }), undefined, {timeout:30000});
    await page.waitForFunction(() => document.querySelector('[data-id="image-status"]')?.textContent === 'loaded');
    assert.equal(await page.locator('[data-id="gallery"]').evaluate(node => getComputedStyle(node).backgroundColor),'rgb(244, 248, 246)');
    assert.equal(await page.locator('[data-id="title"]').evaluate(node => getComputedStyle(node).fontWeight),'600');
    assert.equal(await page.locator('[data-id="title"]').evaluate(node => getComputedStyle(node).textAlign),'center');
    assert.equal(await page.locator('[data-id="title"]').evaluate(node => getComputedStyle(node).lineHeight),'28px');
    assert.equal(await page.locator('[data-id="title"]').evaluate(node => getComputedStyle(node).letterSpacing),'0.5px');
    assert.equal(await page.locator('[data-id="image-one"]').evaluate(node => getComputedStyle(node).objectFit),'cover');
    await page.locator('[data-id="switch"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="image-one"]')?.getAttribute('src')?.includes('400x480/059669'));
    await page.waitForFunction(() => {
      const image = document.querySelector('[data-id="image-one"]');
      return image instanceof HTMLImageElement && image.complete && image.naturalWidth > 0;
    }, undefined, {timeout:30000});
    assert.equal(await page.locator('[data-id="image-status"]').textContent(),'loaded');
    await page.locator('[data-id="simulate-error"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="image-status"]')?.textContent === 'failed', undefined, {timeout:30000});
    console.log('PASS web: three remote images decoded, View/Text styles, Image mode, image replacement');
    await page.goto('http://127.0.0.1:4173/?events');
    await page.locator('[data-id="inner-button"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="button-label"]')?.textContent === 'yes');
    for (const id of ['root-label','first-label','middle-label','image-label','second-label'])
      assert.equal(await page.locator(`[data-id="${id}"]`).textContent(),'no',`${id} received intercepted click`);
    assert.equal(await page.locator('[data-id="capture-label"]').textContent(),'yes');
    await page.goto('http://127.0.0.1:4173/?events');
    await page.locator('[data-id="inner-image"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="root-label"]')?.textContent === 'yes');
    for (const id of ['capture-label','first-label','middle-label','image-label'])
      assert.equal(await page.locator(`[data-id="${id}"]`).textContent(),'yes',`${id} missed image click`);
    for (const id of ['button-label','second-label'])
      assert.equal(await page.locator(`[data-id="${id}"]`).textContent(),'no',`${id} received unrelated image click`);
    await page.goto('http://127.0.0.1:4173/?events');
    await page.locator('[data-id="second"]').click();
    await page.waitForFunction(() => document.querySelector('[data-id="second-label"]')?.textContent === 'yes');
    for (const id of ['first-label','middle-label','button-label','image-label'])
      assert.equal(await page.locator(`[data-id="${id}"]`).textContent(),'no',`${id} received sibling click`);
    await page.goto('http://127.0.0.1:4173/?events');
    await page.locator('[data-id="inner-button"]').waitFor();
    const overlap = await page.evaluate(() => {
      const root = document.querySelector('[data-id="root"]');
      const button = document.querySelector('[data-id="inner-button"]');
      const sibling = document.querySelector('[data-id="second"]');
      const parent = root.getBoundingClientRect(), target = button.getBoundingClientRect();
      root.style.position='relative';
      sibling.style.position='absolute'; sibling.style.zIndex='10';
      sibling.style.left=(target.left-parent.left+target.width/2)+'px';
      sibling.style.top=(target.top-parent.top)+'px';
      sibling.style.width=target.width/2+'px'; sibling.style.height=target.height+'px';
      return {covered:{x:target.right-10,y:target.top+target.height/2}, exposed:{x:target.left+10,y:target.top+target.height/2}};
    });
    assert.equal(await page.evaluate(({x,y}) => document.elementFromPoint(x,y)?.closest('[data-id]')?.dataset.id,overlap.covered),'second');
    assert.equal(await page.evaluate(({x,y}) => document.elementFromPoint(x,y)?.closest('[data-id]')?.dataset.id,overlap.exposed),'inner-button');
    await page.mouse.click(overlap.covered.x,overlap.covered.y);
    await page.waitForFunction(() => document.querySelector('[data-id="second-label"]')?.textContent === 'yes');
    for (const id of ['first-label','middle-label','button-label','image-label'])
      assert.equal(await page.locator(`[data-id="${id}"]`).textContent(),'no',`${id} received overlapping sibling click`);
    assert.equal(await page.locator('[data-id="root-label"]').textContent(),'yes');
    assert.equal(await page.locator('[data-id="capture-label"]').textContent(),'yes');
    console.log('PASS web: nested click capture, target, bubble, interception, sibling isolation');
    await page.goto('http://127.0.0.1:4173/?rounded');
    await page.locator('[data-id="rounded-card"]').waitFor();
    const rounded = page.locator('[data-id="rounded-card"]');
    assert.equal(await rounded.evaluate(node=>getComputedStyle(node).overflow),'hidden');
    assert.notEqual(await rounded.evaluate(node=>getComputedStyle(node).boxShadow),'none');
    await page.screenshot({path:new URL('web-rounded-card.png',evidence).pathname,fullPage:true});
    console.log('PASS web: rounded Card clips content while shadow remains visible');
    await page.goto('http://127.0.0.1:4173/?border');
    await page.locator('[data-id="border-image"]').waitFor();
    const border = await page.locator('[data-id="border-root"]').evaluate(node => {
      const css = getComputedStyle(node);
      return {top:css.borderTopWidth,right:css.borderRightWidth,bottom:css.borderBottomWidth,
        left:css.borderLeftWidth,styles:[css.borderTopStyle,css.borderRightStyle,css.borderBottomStyle,css.borderLeftStyle],
        topLeft:css.borderTopLeftRadius,topRight:css.borderTopRightRadius,overflow:css.overflow};
    });
    assert.deepEqual(border,{top:'4px',right:'8px',bottom:'6px',left:'10px',
      styles:['solid','dashed','double','dotted'],topLeft:'32px 18px',topRight:'16px 38px',overflow:'hidden'});
    assert.equal(await page.locator('[data-id="border-text"]').evaluate(node => getComputedStyle(node).borderBottomLeftRadius),'9px 20px');
    assert.equal(await page.locator('[data-id="border-text"]').evaluate(node => getComputedStyle(node).color),'rgb(0, 0, 0)');
    assert.equal(await page.locator('[data-id="border-image"]').evaluate(node => getComputedStyle(node).borderTopWidth),'7px');
    await page.screenshot({path:new URL('web-border-radius.png',evidence).pathname,fullPage:true});
    console.log('PASS web: four independent borders and elliptical corners on View, Text, Image');
    await page.goto('http://127.0.0.1:4173/?shadow');
    await page.locator('[data-id="shadow-image"]').waitFor();
    const shadows = await page.locator('[data-id="shadow-root"]').evaluate(node => ({
      root:getComputedStyle(node).boxShadow,
      image:getComputedStyle(node.querySelector('[data-id="shadow-image"]')).boxShadow
    }));
    assert.match(shadows.root,/rgba\(23, 59, 54, 0\.4\) 0px 7px 16px 4px/);
    assert.match(shadows.root,/rgba\(207, 139, 54, 0\.5\) 0px 0px 12px 6px inset/);
    assert.match(shadows.image,/rgba\(36, 93, 76, 0\.6\) 6px 5px 8px 2px/);
    await page.screenshot({path:new URL('web-shadow-layers.png',evidence).pathname,fullPage:true});
    console.log('PASS web: shared View and Image outer/inset shadow fixture');
    await page.goto('http://127.0.0.1:4173/?theme');
    const themeTitle = page.locator('[data-id="theme-title"]');
    await themeTitle.waitFor();
    assert.equal(await themeTitle.evaluate(node=>getComputedStyle(node).fontSize),'24px');
    assert.equal(await themeTitle.evaluate(node=>getComputedStyle(node).color),'rgb(31, 41, 55)');
    await page.evaluate(()=>{window.themeTitle=document.querySelector('[data-id="theme-title"]');});
    await page.locator('[data-id="theme-action"]').click();
    await page.waitForFunction(()=>document.querySelector('[data-id="theme-counter"]')?.textContent==='已点击，状态保留');
    const themeHeight=await page.locator('[data-id="theme-root"]').evaluate(node=>node.clientHeight);
    await page.screenshot({path:new URL('web-theme-light.png',evidence).pathname,fullPage:true});
    await page.locator('#theme-toggle').click();
    await page.waitForFunction(()=>getComputedStyle(document.querySelector('[data-id="theme-root"]')).backgroundColor==='rgb(31, 41, 55)');
    assert.equal(await page.locator('[data-id="theme-root"]').evaluate(node=>node.clientHeight),themeHeight);
    assert.equal(await page.locator('[data-id="theme-counter"]').textContent(),'已点击，状态保留');
    assert.equal(await page.evaluate(()=>window.themeTitle===document.querySelector('[data-id="theme-title"]')),true);
    await page.screenshot({path:new URL('web-theme-dark.png',evidence).pathname,fullPage:true});
    await page.locator('#font-toggle').click();
    await page.waitForFunction(()=>getComputedStyle(document.querySelector('[data-id="theme-title"]')).fontSize==='30px');
    assert.ok(await page.locator('[data-id="theme-root"]').evaluate(node=>node.clientHeight)>themeHeight);
    await page.screenshot({path:new URL('web-theme-large.png',evidence).pathname,fullPage:true});
    const globalTheme=await page.evaluate(async()=>{
      const {TXTemplateEngine,TemplateXConfiguration}=await import('/src/templatex.ts');
      const {exampleThemeTokenProvider}=await import('/src/example-theme.ts');
      const {default:sample}=await import('/src/theme-fixture.ts');
      const failures=[];let firstCommits=0,secondCommits=0;
      const first=await new TXTemplateEngine(()=>firstCommits++,e=>failures.push(e));
      const second=await new TXTemplateEngine(()=>secondCommits++,e=>failures.push(e));
      first.load(sample,320);second.load(sample,320);
      await new Promise(resolve=>queueMicrotask(resolve));
      exampleThemeTokenProvider.dark=false;TemplateXConfiguration.refreshTheme();
      await new Promise(resolve=>queueMicrotask(resolve));
      const firstColor=first.debugSnapshot().nodes.find(n=>n.id==='theme-title').style.color;
      const secondColor=second.debugSnapshot().nodes.find(n=>n.id==='theme-title').style.color;
      first.close();const closedCommits=firstCommits;
      exampleThemeTokenProvider.dark=true;TemplateXConfiguration.refreshTheme();
      await new Promise(resolve=>queueMicrotask(resolve));
      const result={failures,firstColor,secondColor,closedStable:firstCommits===closedCommits,secondUpdated:secondCommits===3};
      second.close();return result;
    });
    assert.deepEqual(globalTheme,{failures:[],firstColor:'#1F2937',secondColor:'#1F2937',closedStable:true,secondUpdated:true});
    console.log('PASS web: Example theme colors, global instances, state retention, font relayout and teardown');
    const scrollbars = await page.evaluate(async () => {
      const {verifyScrollbars} = await import('/scrollbar-test.mjs');
      return verifyScrollbars();
    });
    for (const key of ['hidden','shown','retained','rollback','defaults','listHidden','listShown','listRetained']) assert.equal(scrollbars[key],true,key);
    assert.equal(scrollbars.failures.length,1);
    console.log('PASS web: scrollbars toggle without disabling scrolling or replacing hosts; defaults and rollback');
    const display = await page.evaluate(async () => {
      const {verifyDisplay} = await import('/display-test.mjs');
      return verifyDisplay();
    });
    assert.equal(display.initialOffset,47);
    assert.equal(display.leafHidden,true);
    assert.deepEqual(display.hidden,{display:'none',height:0,offset:0});
    assert.deepEqual(display.restored,{same:true,title:'while hidden',offset:47});
    assert.equal(display.failures.length,1); assert.match(display.failures[0],/hidden/);
    console.log('PASS web: display none layout pruning, leaf style, retained subtree, hidden press and restoration');

  } finally {await browser.close();}
}
