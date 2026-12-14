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
  const b = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
  const ctx = await b.newContext({ ...devices['Pixel 7 landscape'] });
  const p = await ctx.newPage();
  const errs = [];
  p.on('pageerror', e => { errs.push(e.message); if (process.env.DKERR) console.log('PAGEERROR', e.message); });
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
  check(card.includes('Raspões no trânsito 2'), 'raspões do trânsito na conta do drift (Mp4)');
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

  // fundo animado ligado (padrao): screenshot e pixels mudando entre quadros
  const bgOn = await p.evaluate(() => document.body.classList.contains('wp'));
  check(bgOn, 'fundo animado ligado por padrao (Estrada Infinita)');
  const px1 = await p.evaluate(() => document.getElementById('bg').toDataURL());
  await p.waitForTimeout(300);
  const px2 = await p.evaluate(() => document.getElementById('bg').toDataURL());
  check(px1 !== px2, 'fundo anima (quadros diferentes)');
  await p.screenshot({ path: out + '/ctl_wallpaper.png' });
  check(await p.evaluate(() => !!document.querySelector('#score canvas')), 'placar na fonte pixel');

  // menus: inicio -> modo -> mapa -> carro -> correr
  const log = () => fs.readFileSync(logf, 'utf8');
  await p.locator('#menub').click();
  await p.waitForTimeout(300);
  check(await p.locator('#s_home').isVisible(), 'menu inicial abre pelo botao MENU');
  await p.screenshot({ path: out + '/ctl_menu.png' });
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(200);
  check(await p.locator('#l_md button').count() === 4, 'quatro modos vindos do M5Stick (Drift, Corrida, Tandem e Hora do Rush)');
  await p.locator('#l_md button').nth(0).click();
  await p.waitForTimeout(150);
  const dmaps = await p.locator('#l_tr button:not(.rued)').count();
  check(dmaps === 6 && !(await p.locator('#l_tr').innerText()).includes('Por do Sol'), 'Drift: so os mapas de curvas (' + dmaps + ')');
  await p.locator('#l_tr button').nth(0).click();
  await p.waitForTimeout(150);
  check(await p.locator('#s_cars').isVisible(), 'modo -> mapa -> carro');
  await p.screenshot({ path: out + '/ctl_menu_cars.png' });
  await p.locator('#race').click();
  await p.waitForTimeout(400);
  check(log().includes('sel,1,0,0') && /sel,1,0,0\nstart/.test(log().replace(/\n(I |p,)[^\n]*/g, '')), 'CORRER envia a escolha e o start');
  check(!(await p.locator('#menu').isVisible()), 'menu fecha ao correr');

  // garagem: escolher carro, cor e padrao (Parte 8)
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=gar]').click();
  await p.waitForTimeout(300);
  check(await p.locator('#s_gar').isVisible(), 'GARAGEM abre');
  check(await p.locator('#l_gar button').count() === 4, 'garagem lista os carros do catalogo');
  check((await p.locator('#l_gar').innerText()).includes('S'), 'classe do carro na lista');
  await p.locator('#l_gar button').nth(3).click();
  await p.waitForTimeout(100);
  check((await p.locator('#gokd').innerText()).includes('Fera V8'), 'carro escolhido na garagem');
  check(await p.locator('#gstat i').count() === 5, 'atributos do carro em barras');
  await p.locator('#g_body button').nth(2).click();
  await p.locator('#g_pat button[data-v="3"]').click();
  await p.screenshot({ path: out + '/ctl_garage.png' });
  await p.locator('#gok').click();
  await p.waitForTimeout(400);
  check(/sel,1,\d,3/.test(log()) && log().includes('pt,3,ffd600,ebb928,3'), 'garagem envia o carro e a pintura (' + log().split('\n').filter(l => l.startsWith('pt')).join('|') + ')');
  await p.locator('#mback').click();
  await p.waitForTimeout(100);
  await p.locator('#s_home button[data-go=gar]').click();
  await p.waitForTimeout(300);
  check(await p.locator('#g_body button.act').evaluate(b => b.style.background).then(c => c.includes('255, 214, 0')), 'garagem lembra a pintura do M5Stick');
  await p.locator('#gorig').click();
  await p.locator('#gok').click();
  await p.waitForTimeout(300);
  check(log().trim().split('\n').filter(l => !l.startsWith('I ') && !l.startsWith('p,')).slice(-1)[0] === 'ptr', 'PINTURA ORIGINAL volta a cor de fabrica');
  await p.locator('#mback').click();
  await p.locator('#mback').click();

  // recordes
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=recs]').click();
  await p.waitForTimeout(400);
  check((await p.locator('#rect').innerText()).includes('RAF'), 'TOP 10 vindo do M5Stick');
  await p.screenshot({ path: out + '/ctl_top10.png' });

  // fim de corrida no TOP 10 -> iniciais estilo fliperama
  await p.evaluate(() => window.dkMenu.initials(2));
  await p.waitForTimeout(150);
  const ups = p.locator('#inis .col button:first-child');
  await ups.nth(0).click(); await ups.nth(1).click(); await ups.nth(1).click();
  await p.screenshot({ path: out + '/ctl_initials.png' });
  await p.locator('#iniok').click();
  await p.waitForTimeout(300);
  check(log().includes('ini,BCA'), 'iniciais enviadas (ini,BCA)');
  await p.evaluate(() => window.dkMenu.close());

  // musica: a faixa carrega e o sequenciador anda
  const song = await p.evaluate(async () => { const s = await window.dkMusic.load('horizonteroxo'); return s.name + ' ' + s.bars; });
  check(song === 'Horizonte Roxo 16', 'faixa carregada: ' + song);
  await p.evaluate(() => window.dkMusic.play('garagem2am'));
  await p.waitForTimeout(1500);
  const inf = await p.evaluate(() => window.dkMusic.info());
  check(inf && inf.id === 'garagem2am' && (inf.bar > 0 || inf.st > 4), 'sequenciador tocando ' + JSON.stringify(inf));
  check(log().includes('pm,1'), 'avisa o M5Stick que o celular toca a musica');

  // Parte 6: faixas de phonk, musica do mapa, camadas pelo combo, fita parando
  for (const id of ['orlaproibida', 'conteiner808', 'poeiravermelha', 'trilhodeferro', 'lagodecristal', 'auroranaturnpike']) {
    const r = await p.evaluate(async id => { const s = await window.dkMusic.load(id); return s.bars + ' ' + s.ch.length; }, id);
    check(r.startsWith('16 '), 'faixa de phonk ' + id + ': ' + r);
  }
  await p.evaluate(() => window.dkMusic.stop());
  await p.evaluate(() => window.dkMusic.state(-1, ''));
  await p.waitForTimeout(400);  // a telemetria (corrida, mapa Orla) escolhe a faixa do mapa
  await p.waitForTimeout(2600);
  const rx = await p.evaluate(() => window.dkMusic.info());
  check(rx && rx.id === 'orlaproibida', 'corrida na Orla toca a faixa do mapa ' + JSON.stringify(rx));
  check(rx && rx.layer === 4, 'drift x3 liga a camada 4 no compasso seguinte (' + (rx && rx.layer) + ')');
  check(rx && rx.semi === 0, 'sem subir o tom fora da ultima volta');
  await p.evaluate(() => window.dkMusic.tape());
  const tp = await p.evaluate(() => window.dkMusic.info());
  check(tp && tp.tape >= 0 && tp.layer === 0, 'fita parando: proximo compasso so bateria ' + JSON.stringify(tp));
  // estrelas do Drift (sozinho) na lista de mapas
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(300);
  await p.locator('#l_md button').nth(0).click();
  await p.waitForTimeout(200);
  const ltr = await p.locator('#l_tr').innerText();
  check(ltr.includes('★★★') && ltr.includes('★☆☆') && ltr.includes('☆☆☆'), 'estrelas do Drift Solo por mapa');
  await p.screenshot({ path: out + '/ctl_maps_stars.png' });
  await p.evaluate(() => window.dkMenu.close());
  // sua trilha: arquivo do celular
  const wav = (() => { const n = 8000, b = Buffer.alloc(44 + n * 2); b.write('RIFF', 0); b.writeUInt32LE(36 + n * 2, 4); b.write('WAVEfmt ', 8);
    b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(1, 22); b.writeUInt32LE(8000, 24); b.writeUInt32LE(16000, 28);
    b.writeUInt16LE(2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * 2, 40);
    for (let i = 0; i < n; i++) b.writeInt16LE(Math.round(Math.sin(i / 8) * 8000), 44 + i * 2); return b; })();
  await p.locator('#cfgb').click();
  await p.locator('#c_own').setInputFiles({ name: 'minha.wav', mimeType: 'audio/wav', buffer: wav });
  await p.waitForTimeout(200);
  check((await p.evaluate(() => window.dkMusic.own())) === 'minha.wav', 'sua trilha escolhida');
  await p.screenshot({ path: out + '/ctl_own.png' });
  await p.locator('#cfgok').click();
  await p.evaluate(() => window.dkMusic.state(-1, ''));
  await p.waitForTimeout(600);
  const ow = await p.evaluate(() => window.dkMusic.info());
  check(ow && ow.id === 'own', 'corrida toca sua trilha ' + JSON.stringify(ow));
  await p.evaluate(() => { window.dkMusic.setOwn(null); window.dkMusic.state(-1, ''); });

  // Parte 14: radio oldschool (S7) e motor no celular (Ct8)
  await p.locator('#radb').click();  // estacao seguinte: Touge FM
  await p.waitForTimeout(1200);
  const rd = await p.evaluate(() => ({ st: window.dkMusic.station(), inf: window.dkMusic.info(), tk: document.getElementById('rdo').innerText,
    show: document.getElementById('rdo').classList.contains('show') }));
  check(rd.st === 'TOUGE FM' && rd.inf && ['descidadekiri', 'valetaturbo', 'auroranaturnpike'].includes(rd.inf.id), 'radio Touge FM toca eurobeat ' + JSON.stringify(rd.inf));
  check(rd.show && rd.tk.includes('Tocando agora'), 'letreiro do radio: ' + rd.tk);
  await p.screenshot({ path: out + '/ctl_radio.png' });
  await p.evaluate(() => window.dkMusic.radio(0));
  await p.locator('#cfgb').click();
  await p.locator('#g_en button[data-v="2"]').click();
  await p.screenshot({ path: out + '/ctl_cfg_motor.png' });
  await p.locator('#cfgok').click();
  await p.waitForTimeout(700);
  const en = await p.evaluate(() => window.dkEngine.info());
  check(log().includes('eng,2') && en.on && Math.abs(en.f - 6200 / 30) < 5 && en.sq > 0.3, 'motor no celular segue o giro e o pneu canta no drift ' + JSON.stringify(en));

  // Parte 14 · G11: o fim da corrida tem REPLAY no menu, a barra do replay,
  // o modo foto e a foto salva (o quadro RGB565 do M5Stick vira PNG)
  await p.evaluate(() => window.dkSend('fintest'));
  await p.waitForTimeout(3200);
  check(await p.locator('#s_home .rpb').isVisible(), 'REPLAY no menu ao fim da corrida');
  await p.locator('#s_home .rpb').click();
  await p.waitForTimeout(500);
  check(log().includes('replay') && await p.locator('#rpbar').isVisible() && !(await p.locator('#rpsave').isVisible()), 'barra do replay');
  await p.screenshot({ path: out + '/ctl_replay.png' });
  await p.locator('#rpph').click();
  await p.waitForTimeout(500);
  check(log().includes('photo,1') && await p.locator('#rpsave').isVisible(), 'modo foto com SALVAR');
  await p.locator('#rpsave').click();
  await p.waitForTimeout(800);
  const sh = await p.evaluate(async () => {
    const s = window.dkLastShot; if (!s) return null;
    const im = new Image(); im.src = s.url; await im.decode();
    const c = document.createElement('canvas'); c.width = s.w; c.height = s.h; const x = c.getContext('2d'); x.drawImage(im, 0, 0);
    return { w: s.w, h: s.h, top: [...x.getImageData(100, 50, 1, 1).data].slice(0, 3), bot: [...x.getImageData(100, 500, 1, 1).data].slice(0, 3) };
  });
  check(sh && sh.w === 960 && sh.h === 540 && sh.top[0] > 240 && sh.top[2] < 10 && sh.bot[2] > 240 && sh.bot[0] < 10, 'foto salva em PNG ' + JSON.stringify(sh));
  await p.locator('#rpx').click();
  await p.waitForTimeout(400);
  await p.locator('#rpx').click();
  await p.waitForTimeout(500);
  check(log().includes('photo,0') && !(await p.locator('#rpbar').isVisible()), 'sair da foto e do replay');
  await p.evaluate(() => window.dkMenu.close());

  // Parte 15 · Mp9/Mp10: a data vai ao conectar; Pista do Dia e Sua Rua na
  // lista do Drift; a Sua Rua vem de um GPX ou de um desenho com o dedo
  {
    const d = new Date(), ymd = d.getFullYear() * 10000 + (d.getMonth() + 1) * 100 + d.getDate();
    check(log().includes('day,' + ymd), 'data do celular enviada (day,' + ymd + ')');
    await p.evaluate(() => window.dkMenu.open('modes'));
    await p.waitForTimeout(200);
    await p.locator('#l_md button').nth(0).click();
    await p.waitForTimeout(300);
    const lt = await p.locator('#l_tr').innerText();
    check(lt.includes('Pista do Dia') && lt.includes('hoje') && lt.includes('Sua Rua') && lt.includes('CRIAR SUA RUA'), 'Pista do Dia e Sua Rua na lista do Drift');
    await p.locator('#l_tr .rued').click();
    await p.waitForTimeout(200);
    check(await p.locator('#rua').isVisible(), 'editor da Sua Rua abre');
    // um GPX: uma volta de quarteirao com 400 pontos (lat/lon reais de exemplo)
    let gpx = '<?xml version="1.0"?><gpx version="1.1" creator="t"><trk><trkseg>';
    const lat0 = -23.55, lon0 = -46.63, R = 0.004;
    for (let i = 0; i < 400; i++) {
      const a = i / 400 * Math.PI * 2, r = R * (1 + 0.25 * Math.sin(3 * a));
      gpx += '<trkpt lat="' + (lat0 + r * Math.sin(a)).toFixed(6) + '" lon="' + (lon0 + 1.4 * r * Math.cos(a)).toFixed(6) + '"/>';
    }
    gpx += '</trkseg></trk></gpx>';
    await p.locator('#ruaf').setInputFiles({ name: 'volta.gpx', mimeType: 'application/gpx+xml', buffer: Buffer.from(gpx) });
    await p.waitForTimeout(400);
    const np = await p.evaluate(() => window.dkStreet.pts().length);
    check(np >= 8 && np <= 36 && (await p.locator('#ruas').innerText()).includes('GPX'), 'GPX de 400 pontos simplificado para ' + np);
    await p.screenshot({ path: out + '/ctl_rua.png' });
    await p.locator('#ruasend').click();
    await p.waitForTimeout(500);
    const sent = log().split('\n').filter(l => l.startsWith('rua,')).pop() || '';
    check(sent.split(',').length === 1 + 2 * np && (await p.locator('#ruas').innerText()).includes('Pronto'), 'rota enviada ao M5Stick e aceita');
    // desenho com o dedo: um oval
    await p.locator('#ruad').click();
    const bb = await p.locator('#ruac').boundingBox();
    await p.mouse.move(bb.x + 150 + 110, bb.y + 100);
    await p.mouse.down();
    for (let i = 1; i <= 60; i++) { const a = i / 60 * Math.PI * 2; await p.mouse.move(bb.x + 150 + 110 * Math.cos(a), bb.y + 100 + 70 * Math.sin(a)); }
    await p.mouse.up();
    await p.waitForTimeout(200);
    const nd = await p.evaluate(() => window.dkStreet.pts().length);
    check(nd >= 6 && nd <= 36, 'desenho com o dedo vira ' + nd + ' pontos');
    await p.locator('#ruax').click();
    await p.evaluate(() => window.dkMenu.close());
  }

  // Parte 7: eurobeat do touge e synthwave da noite
  for (const id of ['descidadekiri', 'valetaturbo', 'neonnachuva']) {
    const r = await p.evaluate(async id => { const s = await window.dkMusic.load(id); return s.bars + ' ' + s.bpm + ' ' + s.ch.map(c => c.i).join('/'); }, id);
    check(r.startsWith('16 ') && r.includes('brass'), 'faixa ' + id + ': ' + r);
  }
  // hora do dia e clima na escolha do carro (Mp5)
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(300);
  await p.locator('#l_md button').nth(0).click();
  await p.waitForTimeout(200);
  await p.locator('#l_tr button').nth(2).click();
  await p.waitForTimeout(200);
  await p.locator('#g_hr button[data-v="3"]').click();
  await p.locator('#g_wx button[data-v="1"]').click();
  await p.waitForTimeout(300);
  check(log().includes('amb,3,0') && log().includes('amb,3,1'), 'hora (noite) e clima (chuva) enviados');
  check(await p.locator('#g_wx button[data-v="1"]').evaluate(b => b.classList.contains('act')), 'chuva marcada pelo M5Stick');
  await p.screenshot({ path: out + '/ctl_ambient.png' });
  check(await p.locator('#g_aid').isVisible() && !(await p.locator('#g_aic').isVisible()), 'Drift: rivais de Sozinho a 5');
  await p.locator('#g_aid button[data-v="0"]').click();
  await p.waitForTimeout(200);
  check(/ai,\d,\d,0/.test(log()), 'Drift sozinho enviado (ai,..,0)');
  await p.evaluate(() => window.dkMenu.close());
  // camera (G8): botao troca, segurar olha para tras, ajustes escolhem
  await p.locator('#camb').dispatchEvent('pointerdown');
  await p.waitForTimeout(150);
  check(log().includes('cam,1'), 'botao CAM troca a camera (cam,1)');
  const lbb = await p.locator('#lbk').boundingBox();
  await p.mouse.move(lbb.x + lbb.width / 2, lbb.y + lbb.height / 2); await p.mouse.down();
  await p.waitForTimeout(150);
  check(log().includes('lb,1'), 'segurar TRAS olha para tras (lb,1)');
  await p.mouse.up();
  await p.waitForTimeout(150);
  check(log().includes('lb,0'), 'soltar TRAS volta (lb,0)');
  await p.locator('#cfgb').click();
  await p.locator('#g_cm button[data-v="2"]').click();
  await p.waitForTimeout(200);
  check(log().includes('cam,2'), 'ajustes: camera de cima (cam,2)');
  await p.screenshot({ path: out + '/ctl_camera_cfg.png' });
  await p.locator('#cfgok').click();

  // modo Corrida (Parte 9): rivais, posicao, nitro e chegada
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(300);
  await p.locator('#l_md button').nth(1).click();
  await p.waitForTimeout(200);
  check((await p.locator('#l_tr').innerText()).includes('Por do Sol') && await p.locator('#l_tr button').count() === 4, 'Corrida: os mapas de reta');
  await p.locator('#l_tr button').nth(0).click();
  await p.waitForTimeout(200);
  check(await p.locator('#g_ail').isVisible() && await p.locator('#g_aic').isVisible() && !(await p.locator('#g_aid').isVisible()), 'corrida: escolha dos rivais aparece (3 a 5)');
  await p.locator('#g_ail button[data-v="2"]').click();
  await p.waitForTimeout(150);
  await p.locator('#g_aic button[data-v="3"]').click();
  await p.waitForTimeout(300);
  check(log().includes('ai,2,5,3') && log().includes('ai,2,3,3'), 'nivel dificil e 3 rivais enviados (ai,2,3,3)');
  check(await p.locator('#g_aic button[data-v="3"]').evaluate(b => b.classList.contains('act')), '3 rivais marcados pelo M5Stick');
  await p.screenshot({ path: out + '/ctl_race_menu.png' });
  await p.locator('#race').click();
  await p.waitForTimeout(600);
  check(log().includes('sel,0,1,'), 'CORRER no modo Corrida');
  check(await p.evaluate(() => document.body.classList.contains('rivals') && document.body.classList.contains('nitro')), 'telemetria liga o painel da corrida');
  const pos = await p.evaluate(() => window.dkStatText('pos'));
  check(pos === '2/6', 'posicao na tela: ' + pos);
  check(await p.locator('#nit').isVisible(), 'botao NITRO aparece na corrida');
  check(await p.locator('#res').isVisible() && (await p.locator('#res').innerText()).includes('VOCÊ'), 'ordem de chegada com o jogador');
  const nb = await p.locator('#nit').boundingBox();
  await p.mouse.move(nb.x + nb.width / 2, nb.y + nb.height / 2); await p.mouse.down();
  await p.waitForTimeout(80);
  check((lastI()[5] & 2) === 2, 'segurar NITRO = bit 2 no pacote');
  await p.screenshot({ path: out + '/ctl_race.png' });
  await p.mouse.up();
  await p.waitForTimeout(80);
  check((lastI()[5] & 2) === 0, 'soltar NITRO');
  // painel do carro (Ct3): conta-giros, angulo e mini-mapa desenhados no volante
  const gauOk = await p.evaluate(() => { const c = document.getElementById('gau'), g = c.getContext('2d');
    const d = g.getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 3; i < d.length; i += 4) if (d[i]) n++;
    return n / (c.width * c.height); });
  check(gauOk > 0.02, 'conta-giros, angulo e mapa desenhados (' + (gauOk * 100).toFixed(1) + '% da area)');
  await p.screenshot({ path: out + '/ctl_gauges.png' });
  await p.locator('#cfgb').click();
  await p.locator('#c_gau button[data-v="0"]').click();
  await p.locator('#cfgok').click();
  check(!(await p.locator('#gau').isVisible()), 'ajuste esconde o painel do carro');
  await p.locator('#cfgb').click();
  await p.locator('#c_gau button[data-v="1"]').click();
  await p.locator('#cfgok').click();

  // duelo (Parte 11): tandem com o perseguidor, camada de tensao e resultado por baterias
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(300);
  await p.locator('#l_md button').nth(2).click();
  await p.waitForTimeout(200);
  check(await p.locator('#l_tr button').count() === 3, 'Tandem: os mapas de curvas');
  await p.locator('#l_tr button').nth(0).click();
  await p.waitForTimeout(200);
  await p.locator('#race').click();
  await p.waitForTimeout(700);
  check(log().includes(',2,') && await p.evaluate(() => document.body.classList.contains('duel')), 'telemetria do duelo liga o painel');
  check((await p.locator('#dul').innerText()).includes('PERSEGUIDOR') && (await p.evaluate(() => window.dkStatText('duv'))) === '72%', 'perseguidor com a proximidade');
  check(await p.evaluate(() => window.dkTension()) > 0.5, 'camada de tensao sobe com a proximidade');
  check((await p.locator('#res').innerText()).includes('VOCÊ VENCEU O DUELO'), 'resultado do duelo por baterias');
  await p.screenshot({ path: out + '/ctl_duel.png' });
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=modes]').click();
  await p.waitForTimeout(300);
  await p.locator('#l_md button').nth(0).click();
  await p.waitForTimeout(150);
  await p.locator('#l_tr button').nth(0).click();
  await p.waitForTimeout(150);
  while (await p.locator('#menu').isVisible()) await p.locator('#mback').click();

  // carreira (Parte 10): Lista dos Reis, liga, batalha, premio e garagem
  await p.locator('#menub').click();
  await p.locator('#s_home button[data-go=car]').click();
  await p.waitForTimeout(400);
  check(log().includes('kget') && await p.locator('#s_car').isVisible(), 'CARREIRA abre e pede o estado (kget)');
  check(await p.locator('#kpop').isVisible() && (await p.locator('#kpopc').innerText()).includes('LISTA DOS REIS'), 'abertura da historia');
  await p.locator('#kpopc button').click();
  await p.waitForTimeout(250);
  check(log().includes('kstory,0') && (await p.locator('#kpopc').innerText()).includes('Duda'), 'historia do rival atual depois da abertura');
  await p.locator('#kpopc button').click();
  await p.waitForTimeout(250);
  check(log().includes('kstory,1') && !(await p.locator('#kpop').isVisible()), 'popups da historia fecham');
  check(await p.locator('#kbody .kr').count() === 2 && (await p.locator('#kbar').innerText()).includes('1.000'), 'lista com 2 reis e barra com REP');
  check(await p.locator('#kbody .kcard button[data-c="0"]').evaluate(b => b.classList.contains('go')), 'Duda pode ser desafiado');
  await p.screenshot({ path: out + '/ctl_career.png' });
  await p.locator('#kbody button[data-r="1"]').click();
  await p.waitForTimeout(200);
  check(log().includes('kview,1') && await p.locator('#kbody .kcard button[data-c="1"]').evaluate(b => b.classList.contains('dis')), 'rival bloqueado: VER no M5 e DESAFIAR cinza');
  await p.locator('#ktab button[data-v=liga]').click();
  await p.waitForTimeout(150);
  check(await p.locator('#kbody button[data-e]').count() === 2 && (await p.locator('#kbody').innerText()).includes('12.000'), 'liga com 2 eventos e metas do Drift Attack');
  await p.screenshot({ path: out + '/ctl_career_liga.png' });
  await p.locator('#kbody button[data-e="0"]').click();
  await p.waitForTimeout(400);
  check(log().includes('kev,0') && await p.locator('#kpop').isVisible() && (await p.locator('#kpopc').innerText()).includes('+150 REP'), 'evento: resultado com REP e creditos');
  check((await p.locator('#kpopc').innerText()).includes('Feito: vencer uma corrida no Porto'), 'evento: feito novo no resultado');
  await p.locator('#kpopc button[data-a=ok]').click();
  await p.locator('#ktab button[data-v=lista]').click();
  await p.locator('#kbody button[data-r="0"]').click();
  await p.locator('#kbody .kcard button[data-c="0"]').click();
  await p.waitForTimeout(400);
  check(log().includes('kbat,0') && (await p.locator('#kpopc').innerText()).includes('PRÓXIMA RODADA'), 'batalha: rodada 1 e botao da proxima');
  await p.locator('#kpopc button[data-a=next]').click();
  await p.waitForTimeout(400);
  check(log().includes('knext') && (await p.locator('#kpopc').innerText()).includes('VOCÊ VENCEU'), 'batalha vencida por 2 x 0');
  await p.screenshot({ path: out + '/ctl_career_win.png' });
  await p.locator('#kpopc button[data-a=prize2]').click();
  await p.waitForTimeout(400);
  check(log().includes('kprize,2') && (await p.locator('#kbody').innerText()).includes('VENCIDO'), 'premio escolhido e Duda vencido');
  check((await p.locator('#kpopc').innerText()).includes('Kenji'), 'proximo rei (Kenji) se apresenta');
  await p.locator('#kpopc button').click();
  await p.locator('#kbody button[data-r="1"]').click();
  await p.waitForTimeout(200);
  {
    const card = await p.locator('#kbody .kcard').innerText();
    check(card.includes('✓ feito: 1 combo de 5.000 pontos') && card.includes('✗ feito: 3 estrelas numa zona de drift')
      && card.includes('Tandem (Festival)') && card.includes('Contrarrelógio'), 'feitos do rival com ✓/✗ e rodadas de tandem, touge e contrarrelogio');
  }
  await p.locator('#ktab button[data-v=gar]').click();
  await p.waitForTimeout(150);
  await p.locator('#kbody #kgcars button[data-v="2"]').click();
  await p.waitForTimeout(150);
  check((await p.locator('#kbody').innerText()).includes('Lince S'), 'garagem mostra o Lince S ganho');
  await p.locator('#kbody #kgcars button[data-v="1"]').click();
  await p.waitForTimeout(100);
  {
    const g = await p.locator('#kbody').innerText();
    check(g.includes('Maestria 2/5') && g.includes('75/160 XP') && g.includes('potência +3%'), 'garagem mostra a maestria do carro (M10)');
  }
  await p.locator('#kbody button[data-p="0"]').click();
  await p.waitForTimeout(300);
  check(log().includes('kpart,1,0') && (await p.locator('#kbar').innerText()).includes('100'), 'comprar motor desconta creditos');
  await p.locator('#kbody button[data-k="0"][data-h="1e4096"]').click();
  await p.locator('#kbody button[data-paint]').click();
  await p.locator('#kbody button[data-use]').click();
  await p.waitForTimeout(200);
  check(log().includes('kpaint,1,1e4096,1a1a20,1') && log().includes('kcar,1'), 'pintura e USAR NA CARREIRA');
  await p.screenshot({ path: out + '/ctl_career_gar.png' });
  // Parte 13: O Rei vencido -> o cartao do final (bit 11 da historia)
  await p.locator('#ktab button[data-v=lista]').click();
  await p.evaluate(() => window.dkSend('kendtest'));
  await p.waitForTimeout(400);
  check(await p.locator('#kpop').isVisible() && (await p.locator('#kpopc').innerText()).includes('O NOVO REI'), 'final da carreira: O NOVO REI');
  await p.screenshot({ path: out + '/ctl_career_fim.png' });
  await p.locator('#kpopc button').click();
  await p.waitForTimeout(250);
  check(log().includes('kstory,11') && !(await p.locator('#kpop').isVisible()), 'final visto (kstory,11)');
  // Parte 15 · C8: revanche (versao Lenda) e Nova Coroa+
  check(await p.locator('#kpost').isVisible(), 'pos-jogo aparece depois da coroa');
  if (!(await p.locator('#kbody button[data-rm]').count())) await p.locator('#kbody button[data-r="0"]').click();
  await p.waitForTimeout(200);
  await p.locator('#kbody button[data-rm]').first().click();
  await p.waitForTimeout(500);
  check(log().includes('krem,') && (await p.locator('#kpopc').innerText()).includes('LENDA'), 'revanche vencida: carro Lenda');
  await p.locator('#kpopc button[data-a=ok]').click();
  await p.evaluate(() => window.dkSend('kget'));
  await p.waitForTimeout(300);
  check((await p.locator('#kbody').innerText()).includes('★ LENDA'), 'rival com a revanche vencida marcado LENDA');
  await p.locator('#kbody button[data-plus]').click();
  check(!log().includes('kplus'), 'Nova Coroa+ pede confirmacao');
  await p.locator('#kbody button[data-plus]').click();
  await p.waitForTimeout(400);
  check(log().includes('kplus') && (await p.locator('#kbody').innerText()).includes('NOVA COROA+1'), 'Nova Coroa+1 comeca');
  while (await p.locator('#menu').isVisible()) await p.locator('#mback').click();

  // tema Grade Synthwave + CRT
  await p.locator('#cfgb').click();
  await p.locator('#c_wp button[data-v=grid]').click();
  await p.locator('#c_crt button[data-v="1"]').click();
  await p.locator('#cfgok').click();
  await p.waitForTimeout(400);
  await p.screenshot({ path: out + '/ctl_grid_crt.png' });
  check(await p.evaluate(() => document.body.classList.contains('crt')), 'filtro CRT liga');

  // latencia com o fundo animado ligado
  await p.evaluate(() => { window.dkStats.lat.length = 0; });
  for (let k = 0; k < 20; k++) {
    await p.mouse.move(gas.x + gas.width / 2, gas.y + gas.height * 0.3); await p.mouse.down();
    await p.waitForTimeout(30); await p.mouse.up(); await p.waitForTimeout(30);
  }
  const lat = await p.evaluate(() => window.dkStats.lat);
  const avg = lat.reduce((a, b) => a + b, 0) / Math.max(1, lat.length);
  check(lat.length > 5 && avg < 5, 'toque->envio com fundo animado: media ' + avg.toFixed(2) + ' ms (' + lat.length + ' amostras)');
  // ---- Parte 15 · Ct7: os temas novos do fundo (VHS, Fliperama, Painel 90, LCD)
  await p.evaluate(() => window.dkHud({ t: 's', st: 2, sc: 1234, pd: 50, m: 2.5, sp: 128, lap: 1, laps: 3, tm: 83000, rp: 6400, g: 3, dr: 1, ps: 0, pn: 0, nt: -1 }));
  for (const th of ['vhs', 'arc', 'vfd', 'lcd']) {
    await p.locator('#cfgb').click();
    await p.locator('#c_wp button[data-v=' + th + ']').click();
    await p.locator('#cfgok').click();
    await p.waitForTimeout(350);
    await p.screenshot({ path: out + '/ctl_tema_' + th + '.png' });
    const lit = await p.evaluate(() => { const c = document.getElementById('bg'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 0; i < d.length; i += 4) if (d[i] + d[i + 1] + d[i + 2] > 120) n++; return n; });
    check(lit > 200, 'tema ' + th + ' desenha o fundo (' + lit + ' pontos acesos)');
  }
  check(await p.evaluate(() => document.body.classList.contains('lcd')), 'tema LCD pinta os botoes de verde');
  // ---- Ct5: layouts
  const setLay = async v => { await p.locator('#cfgb').click(); await p.locator('#c_lay button[data-v=' + v + ']').click(); await p.locator('#cfgok').click(); await p.waitForTimeout(200); };
  await setLay('lefty');
  const gb = await p.locator('#gas').boundingBox(), sb = await p.locator('#steer').boundingBox();
  check(gb.x < sb.x, 'canhoto: pedais a esquerda e volante a direita');
  await p.screenshot({ path: out + '/ctl_lay_canhoto.png' });
  await setLay('arcade');
  check(await p.locator('#ar').isVisible() && !(await p.locator('#wheel').isVisible()), 'arcade: botoes de direcao no lugar do volante');
  const ar = await p.locator('#ar').boundingBox();
  await p.mouse.move(ar.x + ar.width / 2, ar.y + ar.height / 2); await p.mouse.down(); await p.waitForTimeout(450);
  const ri = lastI()[2];
  await p.mouse.up(); await p.waitForTimeout(450);
  check(ri >= 90 && lastI()[2] === 0, 'arcade: segurar > vira tudo (' + ri + '), soltar volta ao centro (' + lastI()[2] + ')');
  await p.screenshot({ path: out + '/ctl_lay_arcade.png' });
  await setLay('one');
  const g1 = await p.locator('#gas').boundingBox(), s1 = await p.locator('#steer').boundingBox();
  check(s1.x > 200 && g1.x > 200 && log().includes('assist,2'), 'uma mao: tudo a direita e ajudas em iniciante');
  await p.screenshot({ path: out + '/ctl_lay_umamao.png' });
  await setLay('cls');
  // ---- Ct10: gamepad (Gamepad API simulada)
  await p.evaluate(() => {
    const bt = v => ({ pressed: v > 0.5, value: v, touched: v > 0 });
    window.__pad = { id: 'Controle Teste (STANDARD GAMEPAD)', connected: true, index: 0, mapping: 'standard', axes: [-0.6, 0, 0, 0], buttons: Array.from({ length: 17 }, (_, i) => bt(i === 7 ? 0.8 : i === 0 ? 1 : 0)) };
    navigator.getGamepads = () => [window.__pad];
    window.dispatchEvent(Object.assign(new Event('gamepadconnected'), { gamepad: window.__pad }));
  });
  await p.waitForTimeout(300);
  let pi = lastI();
  check(pi[2] < -30 && pi[3] === 80 && (pi[5] & 1), 'gamepad: analogico vira, RT 80% acelera, A = freio de mao (' + pi.slice(2).join(' ') + ')');
  await p.evaluate(() => { window.__pad.connected = false; navigator.getGamepads = () => []; });
  await p.waitForTimeout(300);
  pi = lastI();
  check(pi[2] === 0 && pi[3] === 0 && pi[5] === 0, 'gamepad desligado solta tudo');
  // ---- Ct10: backup da carreira
  await p.locator('#cfgb').click();
  await p.locator('#kbak').click();
  await p.waitForTimeout(400);
  const bk = await p.evaluate(() => window.dkLastBackup);
  check(bk && bk.data.d.length === 800 && /driftking_carreira_\d{8}\.json/.test(bk.name), 'backup: baixa o save (' + (bk && bk.name) + ')');
  await p.evaluate(b => window.dkBackup.restore(JSON.stringify({ app: 'driftking', kind: 'carreira', v: b.v, ck: b.ck, d: b.d })), bk.data);
  await p.waitForTimeout(400);
  check(log().includes('kimp,4242,02'), 'backup: restaurar manda o save de volta');
  check(!(await p.evaluate(() => window.dkBackup.restore('{"oi":1}'))), 'backup: arquivo estranho e recusado');
  await p.locator('#cfgok').click();
  await p.locator('#cfgb').click(); await p.locator('#c_wp button[data-v=road]').click(); await p.locator('#cfgok').click();
  check(errs.length === 0, 'sem erros no console ' + JSON.stringify(errs));
  await b.close();
  console.log(fails ? '\n' + fails + ' FALHAS' : '\nCONTROLE OK');
  process.exit(fails ? 1 : 0);
})();
