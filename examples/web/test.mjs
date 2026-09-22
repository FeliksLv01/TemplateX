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
  assert.equal(await page.locator('#card .row').count(),3);
  const initialHeight = await page.locator('#card').evaluate(e=>e.clientHeight);
  await page.screenshot({path:new URL(platform+'-initial.png',evidence).pathname,fullPage:true});
  await page.locator('[data-id="edit"]').click();
  await page.waitForFunction(()=>document.querySelector('[data-id="headline"]')?.textContent==='文本已更新，四端同一份逻辑');
  await page.evaluate(() => {
    const button = document.querySelector('[data-id="edit"]');
    button.click(); button.click();
  });
  await page.waitForFunction(()=>document.querySelector('[data-id="status"]')?.textContent?.includes('奇数次点击'));
  await page.locator('[data-id="refresh"]').click();
  await page.waitForFunction(()=>document.querySelectorAll('#card .row').length===2);
  assert.equal(await page.locator('[data-id="headline"]').textContent(),'刷新完成，开始下一步');
  assert.ok(await page.locator('#card').evaluate(e=>e.clientHeight)<initialHeight);
  await page.screenshot({path:new URL(platform+'-refreshed.png',evidence).pathname,fullPage:true});
  await page.locator('#reset').click();
  await page.waitForFunction(()=>document.querySelectorAll('#card .row').length===3);
  await page.locator('#size').fill('320');
  await page.waitForFunction(()=>document.querySelector('#card')?.clientWidth===320);
  assert.equal(errors.length,0,errors.join('\n'));
  if (platform === 'web') {
    const delivered = await page.evaluate(async () => {
      const {createEngine} = await import('/src/engine.ts');
      let loaded;
      const ready = new Promise(resolve => {loaded = resolve;});
      const errors = [];
      const instance = await createEngine(() => loaded(), error => errors.push(error));
      instance.load({template:{root:{id:'text',type:'Text',props:{text:'ready'}}},data:{}},390);
      await ready;
      instance.dispatch('invalid'); instance.resize(320);
      await new Promise(resolve => setTimeout(resolve,100));
      instance.dispose();
      return errors;
    });
    assert.equal(delivered.length,1,'operation error must survive visual coalescing');
    assert.ok(delivered[0].includes('event handle'));
    const cancelled = await page.evaluate(async () => {
      const {createEngine} = await import('/src/engine.ts');
      let commits = 0;
      const instance = await createEngine(() => {commits++;}, () => {commits++;});
      instance.load({template:{root:{id:'text',type:'Text',props:{text:'pending'}}},data:{}},390);
      instance.dispose();
      await new Promise(resolve => setTimeout(resolve,60));
      return commits;
    });
    assert.equal(cancelled,0,'disposed engine must not call removed WASM callbacks');
  }
  console.log('PASS '+platform+': initial, click, refresh, list removal/insertion, height, reset, resize');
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
  } finally {await browser.close();}
}
