# DRIFT KING — Plano do controle, visual oldschool e melhorias gerais

Três frentes:

1. **Controle no celular:** dirigir melhor, sentir mais e enxergar mais.
2. **Visual oldschool:** papel de parede animado no controle e cara de
   fliperama / VHS / painel de carro dos anos 80–90, no celular e no M5Stick.
3. **Melhorias gerais:** o que faz sentido arrumar no caminho.

Complementa a Fase 8 do [ROADMAP.md](ROADMAP.md).

---

## 1. Como o controle está hoje

| Item | Hoje | Problema |
|---|---|---|
| Acelerador e freio | liga/desliga | não dá para dosar o acelerador no meio do drift |
| Volante | arrastar na metade esquerda, centro relativo | sem ajuste de sensibilidade, zona morta ou velocidade de retorno |
| Inclinar (tilt) | liga/desliga | sem calibrar o "reto" e sem ajuste de sensibilidade |
| Retorno ao jogador | vibração em alguns eventos e um placar simples no topo | não dá para sentir o carro escorregando; sem conta‑giros, ângulo ou mapa |
| Telas | só a de dirigir | modo, mapa e carro só no M5Stick |
| Conexão | WebSocket a 30 Hz, texto | latência desconhecida; a tela do celular pode apagar no meio da corrida |

---

## 2. Melhorias do controle

### 2.1 Dirigir melhor

| Melhoria | Como |
|---|---|
| **Acelerador analógico** | a posição do dedo no pedal (de baixo para cima) vira 0–100%; um tracinho mostra o nível |
| **Freio analógico** | o mesmo, no freio |
| **Ajustes do volante** | sensibilidade, **curva** (suave no centro e rápida na ponta), zona morta, velocidade de retorno ao centro, e opção de **não voltar sozinho** |
| **Inclinar com calibração** | botão "zerar" e ângulo máximo ajustável (15°–45°) |
| **Botão de nitro** | para a mecânica de nitro do [MECANICAS.md](MECANICAS.md) |
| **Embreagem / "clutch kick"** | botão opcional: soltar a embreagem com o motor cheio dá um tranco que inicia o drift. É uma técnica real de drift e vira uma habilidade a mais |
| **Câmbio manual (opcional)** | borboletas + e − nas bordas da tela; automático continua como padrão |
| **Voltar para a pista** | botão que põe o carro de volta na pista após uma batida (com penalidade) |
| **Buzina** | toca no alto‑falante do M5Stick; no tandem, pode servir para provocar o rival 😄 |
| **Ajudas** | contra‑esterço automático, controle de tração e limite de ângulo, cada uma liga/desliga (ver MECANICAS F5) |

### 2.2 Layouts

| Layout | Para quem |
|---|---|
| **Clássico** (o de hoje) | volante à esquerda, pedais à direita |
| **Canhoto** | espelhado |
| **Arcade** | 4 botões grandes (◀ ▶ acelera, freio de mão) para jogar rápido |
| **Inclinar** | o celular é o volante; pedais nos 2 cantos |
| **Uma mão** | tudo de um lado, com ajudas ligadas |
| **Personalizado** | modo de edição: arrastar e redimensionar cada botão, ajustar a transparência; salvo no celular |

### 2.3 Sentir mais (retorno)

- **Vibração com padrões:**
  - pulso curto e rápido quando o pneu escorrega, mais forte com mais ângulo;
  - tranco ao trocar de marcha;
  - batida longa ao bater;
  - pulsinho a cada nível de multiplicador.
- **Som do motor no celular:** um motor sintetizado (Web Audio) que segue a
  rotação, com chiado de pneu e turbo. Com fone de ouvido o jogo fica muito mais
  imersivo, e o alto‑falante do M5Stick fica para os bipes.
- **HUD completo:**
  - conta‑giros com luz de troca de marcha;
  - **medidor de ângulo** do drift;
  - barra do combo e tempo até guardar os pontos;
  - **mini‑mapa** (o M5Stick manda o traçado uma vez ao conectar e depois só a
    posição dos carros);
  - tempo da volta e diferença para o recorde;
  - posição na corrida.

### 2.4 Telas no celular

```
INÍCIO ─┬─ JOGAR RÁPIDO (último modo/mapa/carro)
        ├─ MODOS ─ MAPA ─ CARRO ─ (pronto: o M5Stick começa a corrida)
        ├─ CARREIRA (Lista dos Reis, eventos, rivais)
        ├─ GARAGEM (carros, peças, pintura com prévia ao vivo no M5Stick)
        ├─ RECORDES (por mapa, com iniciais estilo fliperama)
        └─ AJUSTES (controle, layout, visual, som, vibração)
```

Durante a corrida, a tela continua sendo a de dirigir. O menu de pausa é aberto
pelo botão do topo.

### 2.5 Conexão

- **Medir a latência:** ping a cada segundo, mostrado no topo (verde < 30 ms).
- **Mensagens binárias** de 6 bytes no lugar de texto, com número de sequência;
  enviar a cada mudança e a 60 Hz.
- **Reconexão automática** que mantém a corrida pausada.
- **Tela sempre acesa:** a API Wake Lock só funciona em página segura (https).
  Na página http do M5Stick, usar o truque do vídeo mudo em loop.
- **Tela cheia + travar na horizontal** ao tocar em START (Android).
- **2º celular como tela de telemetria ou espectador:** mostra o mini‑mapa, o
  placar e o fantasma. Mais tarde vira o 2º jogador.
- **Investigar o "contexto seguro":** alguns navegadores bloqueiam sensores
  (inclinar), Wake Lock e controle físico (Gamepad API) em páginas http. Testar
  em Android e iPhone. Se for preciso, servir a página por **HTTPS com
  certificado próprio** (o ESP32‑S3 consegue, com 1 aviso na primeira vez).
- **Controle físico (gamepad):** um controle Bluetooth ligado ao celular é lido
  pela página e enviado ao M5Stick. Gatilhos analógicos = acelerador e freio
  perfeitos. Depende do item acima.

---

## 3. Visual oldschool + papel de parede animado

### 3.1 Papel de parede animado (fundo do controle)

Um `<canvas>` atrás dos botões, a 30 fps, que **reage ao jogo**: anda mais
rápido conforme a velocidade, pisca na cor do combo e treme na batida.

| Tema | O que aparece | Reação ao jogo |
|---|---|---|
| **Estrada Infinita** | estrada em pseudo‑3D estilo fliperama de corrida dos anos 80: faixas listradas, postes e palmeiras passando, sol no horizonte | a velocidade da estrada segue o km/h; a estrada inclina para o lado do drift |
| **Grade Synthwave** | chão em grade roxo/rosa indo para o horizonte, sol listrado, montanhas em linhas | a grade acelera; o sol pulsa com a rotação |
| **Fita VHS** | ruído e linhas de tracking, cores lavadas, "▶ PLAY" e contador de fita no canto, data estilo câmera "DEZ 13 1994" | o tracking falha na batida; o contador é o tempo da corrida |
| **Fliperama** | campo de estrelas, "INSERT COIN" piscando, moldura de gabinete | as estrelas viram riscos em alta velocidade |
| **Painel anos 90** | o fundo vira um painel digital VFD (verde‑água sobre preto): velocímetro de 7 segmentos e conta‑giros em barras | é o próprio HUD |
| **LCD de bolso** | 4 tons de verde e pixels grandes, como um videogame portátil antigo | tudo em pixel, até os botões |

### 3.2 Pacote oldschool (para todos os temas)

- **Filtro CRT** (liga/desliga): linhas de varredura, brilho nas bordas,
  vinheta e leve curvatura. Só CSS, quase sem custo.
- **Fonte pixel própria:** um bitmap 5×7 desenhado no código (sem baixar fonte),
  usado nos números do HUD e nos menus.
- **Botões estilo fliperama:** redondos, com borda grossa e "afundando" ao
  apertar.
- **Recordes com 3 iniciais:** depois de um recorde, escolher 3 letras com ▲▼,
  igual fliperama. A tabela TOP 10 aparece no M5Stick e no celular.
- **Sons em 8 bits:** bipes de menu e uma musiquinha de recorde (Web Audio no
  celular e o alto‑falante no M5Stick).
- **Respeitar "menos movimento":** se o celular pede animação reduzida, o fundo
  fica parado.

### 3.3 Oldschool no M5Stick

- **Modo atração clássico** quando ninguém joga, em ciclo: título →
  demonstração (o piloto automático que já existe) → TOP 10 → como jogar → título.
- **"PRESS START"** piscando e a tela de título no estilo dos fliperamas.
- **Filtro de linhas** (escurecer uma linha sim, outra não) como opção visual:
  custo quase zero.
- **Tela de "GAME OVER / CONTINUE? 9…8…7"** depois de perder uma batalha de
  rival.
- **Musiquinhas:** início, volta mais rápida, recorde e vitória sobre um rival.

### 3.4 Custos e limites

- A página do controle fica na flash do M5Stick. Meta: **< 80 KB**, servida
  **compactada (gzip)**. Os temas são código (canvas), não imagens.
- O fundo pausa quando a aba sai da tela e cai para 15 fps com bateria baixa.
- O tema escolhido é salvo no celular (localStorage).

---

## 4. Melhorias gerais que fazem sentido

| Melhoria | Por quê |
|---|---|
| **Medir o FPS no aparelho** e enviar a tela por DMA | é o maior risco do projeto; tudo depende disso |
| **Bateria do M5Stick no celular** + aviso de bateria baixa | o M5Stick tem bateria pequena |
| **Foto do jogo** | botão no celular: o M5Stick manda a tela atual (240×135, ~64 KB) e o celular salva como PNG, para compartilhar |
| **Backup da carreira** | baixar e restaurar o save como arquivo no celular |
| **Atualização pelo celular (OTA)** | enviar o firmware novo sem cabo |
| **Telemetria pós‑corrida** | gráfico de velocidade e ângulo por volta; mostra onde perdeu pontos |
| **Tutorial interativo** | 5 passos (acelerar, curva, freio de mão, contra‑esterço, combo) com o carro parando até você fazer certo |
| **Idiomas PT/EN** | textos em uma tabela; o celular escolhe pelo idioma do aparelho |
| **Economia de energia** | brilho menor e 20 fps no modo atração; desligar depois de 10 min sem controle |
| **Integração contínua (CI)** | compilar e rodar o simulador a cada push |

---

## 5. Etapas

| # | Etapa | Pronto quando |
|---|---|---|
| Ct1 | **Rápidas:** acelerador e freio analógicos, ajustes do volante, calibrar inclinar, tela sempre acesa, ping na tela | dosar o acelerador no meio do drift |
| Ct2 | **Papel de parede animado** (Estrada Infinita e Grade Synthwave) + filtro CRT + fonte pixel | fundo reage à velocidade sem atrasar os comandos |
| Ct3 | Vibração com padrões + HUD completo (conta‑giros, ângulo, mini‑mapa) | — |
| Ct4 | Telas do celular (início, modos, mapa, carro, ajustes) | escolher tudo pelo celular |
| Ct5 | Layouts (canhoto, arcade, uma mão, personalizado) | **Feito na Parte 15** (menos o personalizado): Ajustes → Layout. Canhoto espelha volante e pedais; Arcade troca o volante por ◀ ▶ grandes (o volante vai até o fim e volta sozinho); Uma mão põe tudo do lado direito e liga as ajudas no nível Iniciante |
| Ct6 | Pacote oldschool no M5Stick: modo atração, TOP 10 com iniciais, músicas | — |
| Ct7 | Temas VHS, Fliperama, Painel anos 90 e LCD de bolso | **Feito na Parte 15: 6 temas.** VHS (estrada lavada, linha de tracking, ▶ PLAY, contador = tempo da corrida, data de 1994, falha na batida); Fliperama (estrelas que viram riscos com a velocidade, gabinete, INSERT COIN / PLAYER 1); Painel anos 90 (VFD verde‑água: conta‑giros em barras, km/h em 7 segmentos, marcha, multiplicador); LCD de bolso (4 tons de verde, carrinho em pixels, e os botões também ficam verdes) |
| Ct8 | Som do motor no celular | Parte 14: Web Audio seguindo o giro da telemetria (osciladores num filtro, pneu de ruído, turbo, estouros); Ajustes → Som do motor (M5Stick, celular, os dois ou nenhum) e o volume do motor |
| Ct9 | Mensagens binárias, 60 Hz e reconexão; teste de contexto seguro e HTTPS | latência medida < 30 ms |
| Ct10 | Gamepad físico, 2º celular, foto do jogo, backup e OTA | **Parte 15:** gamepad (Gamepad API, mapeamento padrão: analógico ou setas = volante, RT/LT analógicos = acelerador/freio, A ou RB = freio de mão, X ou LB = nitro, Y = câmera, START = começar; assume quando usado e devolve o toque depois de 2 s parado) e **backup da carreira** (Ajustes → BAIXAR gera `driftking_carreira_AAAAMMDD.json` com o save em hex e uma soma; RESTAURAR confere a soma e a versão no M5Stick). A foto do jogo veio na Parte 14. Faltam o 2º celular e o OTA (precisam do aparelho) |

**Teste:** o Playwright que já testa o controle passa a medir o tempo entre
tocar e a mensagem sair (meta < 5 ms) com o papel de parede ligado, para
garantir que a animação nunca atrasa o comando.

**Ordem sugerida:** Ct1 → Ct2 → Ct3. Primeiro dirigir melhor, depois a cara
oldschool, depois sentir o carro.
