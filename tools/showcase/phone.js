// Parte 16 · films the phone controller (Playwright records the screen) with
// the fake M5Stick of tools/ctltest: the menu, the garage changing the paint,
// the wheel and pedals while the telemetry moves, a theme. Output: a .webm
// that make_all.sh turns into docs/showcase/controle.gif.
//   python3 tools/ctltest/mockserver.py web/controller.html /tmp/log.txt &
//   node tools/showcase/phone.js <outdir>
const { chromium, devices } = require('playwright');
const fs = require('fs');
const out = process.argv[2] || '.';

(async () => {
  const b = await chromium.launch();
  const dev = devices['Pixel 7 landscape'];
  const ctx = await b.newContext({ ...dev, recordVideo: { dir: out, size: dev.viewport } });
  const p = await ctx.newPage();
  const w = ms => p.waitForTimeout(ms);
  await p.goto('http://127.0.0.1:8080/?ws=8081');
  await w(1400);
  // the menu: modes and maps
  await p.locator('#menub').click(); await w(900);
  await p.locator('#s_home button[data-go=modes]').click(); await w(900);
  await p.locator('#l_md button').nth(1).click(); await w(1200);
  await p.locator('#mback').click(); await w(300);
  await p.locator('#mback').click(); await w(500);
  // the garage: the paint changes live
  await p.locator('#s_home button[data-go=gar]').click(); await w(800);
  await p.locator('#l_gar button').nth(3).click(); await w(700);
  for (const i of [2, 5, 8]) { await p.locator('#g_body button').nth(i).click(); await w(450); }
  await p.locator('#g_pat button[data-v="3"]').click(); await w(800);
  await p.locator('#gok').click(); await w(400);
  while (await p.locator('#menu').isVisible()) { await p.locator('#mback').click(); await w(150); }
  // drive: telemetry from the "M5Stick", the wheel and the pedals
  const gas = await p.locator('#gas').boundingBox(), st = await p.locator('#steer').boundingBox(), hb = await p.locator('#hb').boundingBox();
  await p.mouse.move(gas.x + gas.width / 2, gas.y + gas.height * 0.25);
  await p.mouse.down();
  let sc = 1200;
  for (let k = 0; k < 40; k++) {
    sc += 37 + k * 3;
    const an = Math.round(25 * Math.sin(k / 6) + (k > 18 ? 18 : 0));
    await p.evaluate(([k, sc, an]) => window.dkHud({ t: 's', st: 2, sc, pd: 40 + k * 9, m: Math.min(5, 1 + k / 10), sp: 96 + (k % 13) * 3, lap: 1, laps: 3,
      tm: 21000 + k * 100, dr: 1, ps: 0, pn: 0, nt: -1, rp: 5200 + (k % 9) * 300, g: 3, an }), [k, sc, an]);
    await w(90);
  }
  await p.mouse.up();
  // a drag on the wheel and the handbrake
  const touch = async (x0, x1) => {
    await p.mouse.move(st.x + st.width * x0, st.y + st.height * 0.55); await p.mouse.down();
    await p.mouse.move(st.x + st.width * x1, st.y + st.height * 0.55, { steps: 10 }); await w(500); await p.mouse.up();
  };
  await touch(0.5, 0.2);
  await p.mouse.move(hb.x + hb.width / 2, hb.y + hb.height / 2); await p.mouse.down(); await w(400); await p.mouse.up();
  await touch(0.5, 0.82);
  // a theme: Painel anos 90 (the backdrop of the menu)
  await p.evaluate(() => window.dkHud({ t: 's', st: 0 }));
  await w(300);
  await p.locator('#cfgb').click(); await w(500);
  await p.locator('#c_wp button[data-v=vfd]').click(); await w(300);
  await p.locator('#cfgok').click(); await w(2000);
  await w(600);
  const vid = await p.video().path();
  await ctx.close();
  await b.close();
  fs.renameSync(vid, out + '/controle.webm');
  console.log('wrote', out + '/controle.webm');
})();
