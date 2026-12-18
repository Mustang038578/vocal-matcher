/* Records layout geometry + screenshots of a prototype build. Used once on the ORIGINAL prototype (commit e38dee1)
 * to create tests/baseline-geometry.json.  Usage: node tests/record-baseline.js <prototypeDir> <outDir> */
const { chromium } = require('playwright');
const fs = require('fs');
(async () => {
  const dir = process.argv[2], out = process.argv[3];
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1100, height: 760 } });
  const errors = [];
  page.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
  page.on('pageerror', e => errors.push(String(e)));
  await page.goto('file://' + dir + '/index.html');
  await page.waitForTimeout(800);
  const geom = async () => page.evaluate(() => Array.from(document.querySelectorAll('#app *')).filter(e => !e.closest('svg') || e.tagName==='svg').map(e => {
    const r = e.getBoundingClientRect(); const cs = getComputedStyle(e);
    return { tag: e.tagName, cls: e.getAttribute('class') || '', id: e.id, x: Math.round(r.x), y: Math.round(r.y), w: Math.round(r.width), h: Math.round(r.height), color: cs.color, bg: cs.backgroundColor, font: cs.fontSize + ' ' + cs.fontWeight };
  }));
  const g0 = await geom();
  await page.screenshot({ path: out + '/base-default.png' });
  await page.click('.module-card[data-module="comp"] .module-expand');
  await page.waitForTimeout(400);
  const g1 = await geom();
  await page.screenshot({ path: out + '/base-drawer.png' });
  await page.keyboard.press('Escape'); await page.waitForTimeout(300);
  await page.click('#presetBtn'); await page.waitForTimeout(300);
  const g2 = await geom();
  await page.screenshot({ path: out + '/base-menu.png' });
  fs.writeFileSync(out + '/geometry.json', JSON.stringify({ default: g0, drawer: g1, menu: g2 }, null, 1));
  console.log('elements', g0.length, g1.length, g2.length, 'errors', JSON.stringify(errors));
  await browser.close();
})();
