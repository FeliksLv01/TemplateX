import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { chromium } from 'playwright';

const browser = await chromium.launch({ channel: 'chrome', headless: true });
try {
  const page = await browser.newPage();
  await page.goto('http://127.0.0.1:4173/?controls');
  const rule = page.getByRole('separator');
  const toggle = page.getByRole('switch', { name: 'Enable sound' });
  const slider = page.getByRole('slider', { name: 'Sound level' });
  await rule.waitFor();
  assert.equal((await rule.boundingBox()).height, 2);
  assert.equal(await slider.isDisabled(), true);
  await toggle.check();
  await slider.focus();
  await page.keyboard.press('ArrowRight');
  await page.keyboard.press('ArrowRight');
  assert.equal(await slider.inputValue(), '0.5');
  await page.getByText('Finished: 0.5', { exact: true }).waitFor();
  await toggle.uncheck();
  assert.equal(await slider.isDisabled(), true);
  const fixture = JSON.parse(await readFile(new URL('../shared/controls.json', import.meta.url), 'utf8'));
  const result = await page.evaluate(async (input) => {
    const { TemplateEngine } = await import('/src/templatex.ts');
    const records = [],
      errors = [];
    const engine = new TemplateEngine(
      () => {},
      (message) => errors.push(message),
    );
    try {
      engine.onHostAction = (record) => records.push(record);
      engine.load(input);
      await Promise.resolve();
      const toggle = engine.store.get('toggle').value.typed;
      const level = engine.store.get('level').value.typed;
      engine.dispatch(level.changeEndAction, { value: 1 });
      engine.dispatch(toggle.changeAction, { checked: 1 });
      engine.dispatch(toggle.changeAction, { checked: true });
      engine.dispatch(level.changeAction, { value: '0.5' });
      engine.updateData({ enabled: false });
      await Promise.resolve();
      return { records, errors, disabled: engine.store.get('level').value.typed.disabled };
    } finally {
      engine.close();
    }
  }, fixture);
  assert.deepEqual(result.records, [
    { type: 'soundChanged', params: { enabled: true }, targetID: 'toggle', eventType: 'change' },
  ]);
  assert.equal(result.errors.length, 3);
  assert.equal(result.disabled, true);
  console.log('PASS Divider sizing, Switch writeback and Slider keyboard change/finish');
} finally {
  await browser.close();
}
