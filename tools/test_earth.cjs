// Optional development test. Requires Playwright and Chromium with WebGL 2.
const assert = require('node:assert/strict');
const path = require('node:path');
const { pathToFileURL } = require('node:url');
const { chromium } = require('playwright');

async function test() {
 const browser = await chromium.launch({
  headless: true,
  executablePath: process.env.CHROME_PATH || undefined,
  args: ['--disable-background-networking', '--disable-extensions', '--use-angle=swiftshader']
 });
 try {
  const page = await browser.newPage({ viewport: { width: 1400, height: 850 } });
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  const file = path.resolve(process.argv[2] || path.join(__dirname, '../Earth/index.html'));
  await page.goto(pathToFileURL(file).href);
  await page.waitForFunction(() => typeof dirty !== 'undefined' && !dirty);
  assert.equal(await page.locator('#rate').textContent(), '1× time');
  await page.locator('#reset').click();
  const lap = await page.evaluate(() => {
   reset(0);
   for (let i = 0; i < 1407; i++) step(0.1);
   const start = basis(lat, lon)[0], initial = dist, peak = v, height = alt;
   const duration = 2 * Math.PI * (6371008.8 + height) / peak;
   const count = Math.floor(duration * 10);
   let crossings = 0;
   for (let i = 0; i < count; i++) {
    const old = lon;
    step(0.1);
    if (Math.abs(lon - old) > 180) crossings++;
   }
   step(duration - count * 0.1);
   const error = R * Math.hypot(...sum(basis(lat, lon)[0], mul(start, -1)));
   return { peak, height, duration, error, km: dist - initial, crossings };
  });
  assert(Math.abs(lap.peak - 2020.6208) < 0.001 && Math.abs(lap.height - 31120) < 1);
  assert(lap.error < 0.5 && Math.abs(lap.km - 40030.2289) < 0.001);
  assert.equal(lap.crossings, 1);
  const seam = await page.evaluate(() => {
   loadTrack('seconds,latitude,longitude,metres,mps,heading,ground_km\n0,0,179.99,1000,500,359,0\n5,0,-179.99,1100,600,1,2.22');
   playback(2.5);
   return [lon, hdg, alt, v];
  });
  assert.deepEqual(seam, [-180, 0, 1050, 550]);
  await page.locator('#reset').click();
  await page.locator('#place').selectOption({ index: 7 });
  await page.mouse.click(820, 380);
  assert.equal(await page.locator('#name').textContent(), 'Custom route');
  await page.locator('#camera').click();
  await page.locator('#fly').click();
  await page.waitForFunction(() => time > 0.2);
  await page.locator('#fly').click();
  assert.deepEqual(errors, []);
  console.log(lap);
 } finally {
  await browser.close();
 }
}
test().catch(e => { console.error(e); process.exitCode = 1; });
