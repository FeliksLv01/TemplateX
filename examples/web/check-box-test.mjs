import {chromium} from 'playwright';
import assert from 'node:assert/strict';
import {mkdir} from 'node:fs/promises';
const browser=await chromium.launch({channel:'chrome',headless:true});
const page=await browser.newPage({viewport:{width:1440,height:1200}});
const errors=[];page.on('pageerror',e=>errors.push(e.message));
try {
 await page.goto('http://127.0.0.1:4173/?check-box');
 await page.addStyleTag({content:'svg {stroke: currentColor; stroke-width: 1.8; fill: none;}'});
 const circle=page.locator('[data-id="circle"]');const square=page.locator('[data-id="square"]');
 await circle.waitFor(); assert.equal(await circle.getAttribute('aria-checked'),'false');assert.equal(await square.getAttribute('aria-checked'),'true');
 const initial=await circle.locator('svg rect').first().getAttribute('stroke-width');assert.equal(initial,'0.075');
 assert.equal(await square.locator('svg path').evaluate(e=>getComputedStyle(e).stroke),'none');
 await circle.click();await page.waitForFunction(()=>document.querySelector('[data-id="circle-state"]')?.textContent==='圆形已选中');
 assert.equal(await page.locator('[data-id="count"]').textContent(),'变更事件：1');
 await square.focus(); await page.keyboard.press('Space');await page.waitForFunction(()=>document.querySelector('[data-id="square"]')?.getAttribute('aria-checked')==='false');
 assert.equal(await page.locator('[data-id="count"]').textContent(),'变更事件：2');
 const half=page.locator('[data-id="half-circle"]');assert.equal(await half.getAttribute('aria-checked'),'mixed');await half.click();await page.waitForFunction(()=>document.querySelector('[data-id="half-circle"]')?.getAttribute('aria-checked')==='true');
 const before=await page.locator('[data-id="count"]').textContent();await page.locator('[data-id="preset"]').click();assert.equal(await circle.getAttribute('aria-checked'),'true');assert.equal(await square.getAttribute('aria-checked'),'true');assert.equal(await page.locator('[data-id="count"]').textContent(),before);
 await page.locator('[data-id="disable"]').click();await page.waitForFunction(()=>document.querySelector('[data-id="circle"]')?.disabled);await circle.evaluate(e=>e.click());assert.equal(await page.locator('[data-id="count"]').textContent(),before);
 assert.equal(await circle.locator('svg').evaluate(e=>getComputedStyle(e).opacity),'0.3');
 await page.locator('[data-id="disable"]').click();
 await mkdir(new URL('../../out/evidence',import.meta.url),{recursive:true});await page.screenshot({path:new URL('../../out/evidence/check-box-web.png',import.meta.url).pathname,fullPage:true});assert.deepEqual(errors,[]);
 console.log('PASS CheckBox Web: circle/square geometry, change writeback, keyboard, half state, external assignment, disabled');
}finally{await browser.close();}
