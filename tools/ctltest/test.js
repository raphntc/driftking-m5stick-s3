// Teste automatico do controle (Playwright + Chromium).
//   python3 tools/ctltest/mockserver.py web/controller.html /tmp/log.txt &
//   node tools/ctltest/test.js /tmp/out /tmp/log.txt
// Verifica pedais analogicos, volante com curva/retorno, pacotes binarios,
// ping, painel de desempenho, tela de ajustes e o tempo toque->envio.
const { chromium, devices } = require('playwright');
const fs = require('fs');
const out = process.argv[2] || '.', logf = process.argv[3];
let fails = 0;
const check = (ok, msg) => { console.log((ok ? 'ok   ' : 'FAIL ') + msg); if (!ok) fails++; };
const lastI = () => fs.readFileSync(logf, 'utf8').trim().split('\n').filter(l => l.startsWith('I ')).pop().split(' ').map(Number);

(async () => {
  const b = await chromium.launch();
  const ctx = await b.newContext({ ...devices['Pixel 7 landscape'] });
  const p = await ctx.newPage();
  const errs = [];
  p.on('pageerror', e => errs.push(e.message));
  p.on('console', m => { if (m.type() === 'error' && !/vibrate/.test(m.text())) errs.push(m.text()); });
  await p.goto('http://127.0.0.1:8080/?ws=8081');
  await p.waitForTimeout(900);
  const box = id => p.locator('#' + id).boundingBox();
  const gas = await box('gas'), st = await box('steer'), hb = await box('hb'), brk = await box('brk');

  // acelerador analogico: perto do topo = 100%, no meio ~ 60%
  await p.mouse.move(gas.x + gas.width / 2, gas.y + gas.height * 0.1); await p.mouse.down();
  await p.waitForTimeout(80);
  check(lastI()[3] === 100, 'acelerador no topo = 100% (' + lastI()[3] + ')');
  await p.mouse.move(gas.x + gas.width / 2, gas.y + gas.height * 0.5, { steps: 4 });
  await p.waitForTimeout(80);
  const mid = lastI()[3];
  check(mid > 50 && mid < 70, 'acelerador no meio ~ 62% (' + mid + ')');
  await p.screenshot({ path: out + '/ctl_gas.png' });
  await p.mouse.up(); await p.waitForTimeout(80);
  check(lastI()[3] === 0, 'soltar o acelerador = 0');

  // freio analogico embaixo
  await p.mouse.move(brk.x + brk.width / 2, brk.y + brk.height * 0.9); await p.mouse.down();
  await p.waitForTimeout(80);
  const bv = lastI()[4];
  check(bv >= 15 && bv < 30, 'freio embaixo = pouco (' + bv + ')');
  await p.mouse.up();

  // volante: arrasta para a direita, solta e volta ao centro
  await p.mouse.move(st.x + st.width / 2, st.y + st.height / 2); await p.mouse.down();
  await p.mouse.move(st.x + st.width / 2 + 400, st.y + st.height / 2, { steps: 8 });
  await p.waitForTimeout(80);
  check(lastI()[2] === 100, 'volante no fim = 100 (' + lastI()[2] + ')');
  await p.mouse.move(st.x + st.width / 2 + 30, st.y + st.height / 2, { steps: 4 });
  await p.waitForTimeout(80);
  const small = lastI()[2], linear = Math.round(100 * 30 / Math.max(50, st.width * 0.22));
  check(small > 0 && small < linear, 'curva suave no centro: ' + small + ' < linear ' + linear);
  await p.mouse.move(st.x + st.width / 2 + 200, st.y + st.height / 2, { steps: 4 });
  await p.screenshot({ path: out + '/ctl_steer.png' });
  await p.mouse.up();
  await p.waitForTimeout(500);
  check(lastI()[2] === 0, 'volante volta ao centro sozinho');

  // freio de mao
  await p.mouse.move(hb.x + 20, hb.y + 20); await p.mouse.down(); await p.waitForTimeout(60);
  check(lastI()[5] === 1, 'freio de mao = 1');
  await p.mouse.up(); await p.waitForTimeout(60);
  check(lastI()[5] === 0, 'freio de mao solto = 0');

  // 60 Hz
  const n0 = fs.readFileSync(logf, 'utf8').split('\n').filter(l => l.startsWith('I ')).length;
  await p.waitForTimeout(1000);
  const n1 = fs.readFileSync(logf, 'utf8').split('\n').filter(l => l.startsWith('I ')).length;
  check(n1 - n0 >= 50, 'batimento ~60 pacotes/s (' + (n1 - n0) + ')');

  // ping, start, painel de desempenho
  await p.locator('#start').click();
  await p.waitForTimeout(1500);
  const ping = await p.locator('#ping').innerText();
  check(/^\d+ms$/.test(ping), 'ping na tela: ' + ping);
  check(fs.readFileSync(logf, 'utf8').includes('start'), 'START enviado');
  await p.locator('#logo').click();
  await p.waitForTimeout(1200);
  check(await p.locator('#perf').isVisible(), 'painel de desempenho abre ao tocar no logo');
  await p.screenshot({ path: out + '/ctl_perf.png' });
  await p.locator('#logo').click();

  const card = await p.locator('#bkd').innerText();
  check(card.includes('9492') && card.includes('Transições'), 'conta do drift aparece no celular');
  await p.screenshot({ path: out + '/ctl_brk.png' });

  // ajustes: zona morta alta + nao volta
  await p.locator('#cfgb').click();
  await p.waitForTimeout(1100);
  await p.screenshot({ path: out + '/ctl_cfg.png' });
  check(await p.locator('#g_as button.act').getAttribute('data-v') === '1', 'menu mostra a ajuda atual do M5Stick (normal)');
  await p.locator('#g_as button[data-v="0"]').click();
  await p.waitForTimeout(300);
  check(fs.readFileSync(logf, 'utf8').includes('assist,0'), 'ajuda Pro enviada ao M5Stick');
  await p.locator('#c_ret button[data-v=hold]').click();
  await p.locator('#cfgok').click();
  await p.mouse.move(st.x + st.width / 2, st.y + st.height / 2); await p.mouse.down();
  await p.mouse.move(st.x + st.width / 2 + 120, st.y + st.height / 2, { steps: 4 });
  await p.mouse.up(); await p.waitForTimeout(400);
  check(lastI()[2] > 30, '"nao volta": volante fica onde parou (' + lastI()[2] + ')');
  const saved = await p.evaluate(() => JSON.parse(localStorage.getItem('dk.cfg')).ret);
  check(saved === 'hold', 'ajuste salvo no celular');

  const lat = await p.evaluate(() => window.dkStats.lat);
  const avg = lat.reduce((a, b) => a + b, 0) / Math.max(1, lat.length);
  check(lat.length > 5 && avg < 5, 'toque->envio media ' + avg.toFixed(2) + ' ms (' + lat.length + ' amostras)');
  check(errs.length === 0, 'sem erros no console ' + JSON.stringify(errs));
  await b.close();
  console.log(fails ? '\n' + fails + ' FALHAS' : '\nCONTROLE OK');
  process.exit(fails ? 1 : 0);
})();
