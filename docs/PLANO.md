# DRIFT KING — Plano de execução em partes

Este arquivo junta **todos os planos** em uma fila única de **16 partes**,
para fazer um pedaço de cada vez. Cada parte:

- é **pequena o bastante** para uma rodada de trabalho;
- termina com algo **jogável ou visível** e uma **versão** nova;
- depende só das partes anteriores.

Os códigos entre parênteses apontam para o detalhe em cada plano:

| Código | Plano |
|---|---|
| 1.x | [ROADMAP.md](ROADMAP.md) (fundação) |
| M | [MECANICAS.md](MECANICAS.md) |
| Mp | [MAPAS.md](MAPAS.md) |
| K | [CARROS.md](CARROS.md) |
| C | [CARREIRA.md](CARREIRA.md) |
| Ct | [CONTROLE.md](CONTROLE.md) |
| G | [GRAFICOS.md](GRAFICOS.md) |
| S | [TRILHA.md](TRILHA.md) (trilha sonora) |

---

## Visão geral

```mermaid
flowchart LR
  subgraph A["Bloco A — Base sólida"]
    P1[1 Medir e acelerar] --> P2[2 Controle melhor] --> P3[3 Jogo em dados] --> P4[4 Física 2.0]
  end
  subgraph B["Bloco B — Conteúdo e cara"]
    P5[5 Menus e oldschool] --> P6[6 Primeiros mapas] --> P7[7 Montanhas e noite] --> P8[8 Garagem de carros]
  end
  subgraph C["Bloco C — Rivais e carreira"]
    P9[9 Adversários] --> P10[10 Carreira v1] --> P11[11 Duelos] --> P12[12 Cidade viva] --> P13[13 A Coroa]
  end
  subgraph D["Bloco D — Depois do 1.0"]
    P14[14 Som e acabamento] --> P15[15 Extras]
  end
  A --> B --> C --> D
  B -.-> P16[16 Vitrine do projeto]
  P16 -.-> D
```

| Parte | Nome | Resultado para o jogador | Versão | Tamanho |
|---|---|---|---|---|
| 1 | Medir e acelerar | o mesmo jogo, mais fluido | v0.2 | M |
| 2 | Controle melhor | acelerador analógico, volante ajustável | v0.3 | P |
| 3 | Jogo em dados | nada muda na tela, mas tudo fica pronto para crescer | v0.4 | M |
| 4 | Física 2.0 | drift mais gostoso, pontuação nova, fumaça bonita | v0.5 | G |
| 5 | Menus e oldschool | escolher tudo pelo celular, papel de parede animado, primeiras músicas | v0.6 | M |
| 6 | Primeiros mapas | 4 mapas + Drift Solo com fantasma + música que reage ao combo | v0.7 | G |
| 7 | Montanhas e noite | serra, touge japonês, garagem espiral, noite e chuva | v0.8 | G |
| 8 | Garagem de carros | 11 carros diferentes para escolher | v0.9 | G |
| 9 | Adversários | primeira corrida contra a IA, com nitro | v0.10 | G |
| 10 | Carreira v1 | Lista dos Reis até vencer o 1º rival e ganhar o carro dele | v0.11 | G |
| 11 | Duelos | tandem, juiz, batalha de touge, rivais 9 a 7 | v0.12 | G |
| 12 | Cidade viva | trânsito, semáforos, eventos (trem, apagão) | v0.13 | G |
| 13 | A Coroa | rivais 6 a 1, mapas do Interior | **v1.0** | G |
| 14 | Som e acabamento | motor, replay, HUD animado | v1.1 | M |
| 15 | Extras | layouts, temas, pista do dia, sua rua, 2 jogadores | v1.x | — |
| 16 | Vitrine do projeto | README completo com banners, trailer e galerias (refeito a cada versão) | — | M |

**Tamanho:** P = pequeno, M = médio, G = grande. Uma parte G pode ser
entregue em 2 metades (a e b) se ficar comprida.

---

## Regras de "pronto" (valem para toda parte)

1. ✅ Compila para o M5StickS3 sem erros nossos.
2. ✅ `./sim/run.sh` passa (**ALL OK**), com os testes novos da parte.
3. ✅ Capturas novas em `docs/` quando a imagem muda.
4. ✅ **Teste no aparelho:** FPS ≥ 25 no pior trecho e controle sem atraso
   perceptível. *Este passo depende de você, com o M5Stick na mão.*
5. ✅ README, plano e esta lista atualizados; commit com a versão.

> **Como rodamos cada parte:** eu implemento e testo no simulador e você testa
> no M5Stick e no celular e conta o que achou. Ajustamos e só então passamos para
> a próxima parte.

---

## Bloco A — Base sólida

### Parte 1 · Medir e acelerar → v0.2
- **Objetivo:** saber quanto o jogo aguenta no aparelho e ganhar folga.
- **Itens:**
  - tempo por etapa no overlay do botão B + gráfico no celular (G1);
  - buffer duplo + DMA ou envio em faixas (G2, 1.4);
  - preenchimento por linha em ponto fixo (G2);
  - verificar se tem PSRAM.
- **Pronto quando:** você mandar o FPS antes/depois, com ganho visível.
- **Depende de:** nada. **Precisa do aparelho.**

### Parte 2 · Controle melhor → v0.3
- **Objetivo:** dirigir com precisão.
- **Itens:**
  - acelerador e freio analógicos (Ct1, M2);
  - sensibilidade, curva, zona morta e retorno do volante (Ct1);
  - inclinar com botão de zerar (Ct1);
  - tela sempre acesa e ping na tela (Ct1);
  - mensagens binárias a 60 Hz e reconexão (Ct9);
  - **teste de contexto seguro** (inclinar e vibração em Android/iPhone) (Ct9).
- **Pronto quando:** o Playwright mede < 5 ms do toque ao envio e você consegue
  segurar um drift só dosando o acelerador.
- **Depende de:** nada (pode ser feita junto com a 1).

### Parte 3 · Jogo em dados → v0.4
- **Objetivo:** preparar o terreno; nada muda na tela.
- **Itens:**
  - pista como dado: `TrackDef` + `Theme` (Mp1, 1.1);
  - carro como ficha: `CarModel` + showroom no simulador (K1);
  - modos como `ModeDef` (1.3);
  - salvamento de recorde por mapa e modo (1.6);
  - **CI no GitHub**: compilar e rodar o simulador a cada push.
- **Pronto quando:** as capturas saem **idênticas** às da v0.3 e o CI fica verde.
- **Depende de:** 1.

### Parte 4 · Física 2.0 → v0.5
- **Objetivo:** o drift ficar gostoso.
- **Itens:**
  - física nova: dois eixos, curva de pneu, transferência de peso (M1);
  - pontuação 2.0 com cor do ângulo no HUD (M3);
  - assistências e dificuldade (M4);
  - fumaça com transparência e cor por piso, marcas que somem, faíscas e linhas
    de velocidade (G4).
- **Pronto quando:** o bot completa a pista com o mesmo tempo ±10%, e você acha
  o drift melhor que o da v0.4 (teste cego: trocar entre as duas versões).
- **Depende de:** 2 e 3.
- **Feito:** física 2.0 com inércia de giro, curva de pneu, sobre‑esterço com
  acelerador, transferência de peso e freio de mão (parâmetros achados por busca
  automática contra os testes de `sim/phys_test.cpp`); bot em 114,5 s (meta
  112,5 ± 10%); pontuação 2.0 (distância × ângulo × velocidade, multiplicador
  de 0,5 com transição, muro, "salvou" e decaimento, conta completa no
  celular); ajudas Pro/Normal/Iniciante e troca de física pelo celular (teste
  A/B); fumaça com transparência, poeira na grama, marcas que somem, faíscas e
  linhas de velocidade. Falta o teste cego no aparelho real.

---

## Bloco B — Conteúdo e cara

### Parte 5 · Menus e oldschool → v0.6
- **Objetivo:** o celular vira o menu, e o jogo ganha cara retrô.
- **Itens:**
  - telas do celular: início, modo, mapa, carro e ajustes (Ct4, 1.5);
  - papel de parede animado (Estrada Infinita e Grade Synthwave), filtro CRT e
    fonte pixel (Ct2);
  - modo atração, TOP 10 com iniciais e musiquinhas no M5Stick (Ct6);
  - céu sem faixas (pontilhado), paleta por mapa e qualidade automática (G3);
  - **trilha sonora:** sequenciador no celular + 2 faixas ("Garagem 2AM" e
    "Horizonte Roxo") (S1), chiptune no M5Stick no modo atração (S3).
- **Pronto quando:** dá para escolher tudo sem tocar no M5Stick, e o fundo anima
  sem atrasar o controle.
- **Depende de:** 3.
- **Feito:** menus no celular (início, jogar rápido, modo → mapa → carro,
  TOP 10, ajustes) com catálogo enviado pelo M5Stick; fundo animado Estrada
  Infinita e Grade Synthwave (30 fps, para com a aba escondida e com "menos
  movimento"), filtro CRT e fonte pixel 5×7 própria; modo atração (título,
  demo, TOP 10, como jogar), TOP 10 com 3 iniciais por mapa e modo, chiptune
  de 2 vozes no M5Stick ("Horizonte Roxo" e 4 vinhetas); céu com pontilhado de
  Bayer, qualidade automática pela distância de visão e filtro de linhas;
  sequenciador Web Audio com "Garagem 2AM" e "Horizonte Roxo"; página e músicas
  servidas com gzip (51 KB → 18 KB). Toque→envio com o fundo ligado: 0,1 ms no
  teste. Falta testar no celular real.

### Parte 6 · Primeiros mapas → v0.7
- **Objetivo:** variedade.
- **Itens:**
  - objetos de cenário + **Orla**, **Porto** e **Grade Neon** (Mp2);
  - sprites escalados, nuvens, estrelas e silhuetas (G7);
  - zonas de drift e pontos de clipping (M5);
  - **Drift Solo com fantasma** + desafios por estrelas (M7);
  - **música reativa ao combo** (filtro, camadas ×2…×5, "fita parando") (S2),
    **sua trilha** com músicas do celular (S4) e faixas de **phonk brasileiro**
    da Orla e do Porto (S5).
- **Pronto quando:** 4 mapas jogáveis com FPS ≥ 25, e o fantasma corre junto.
- **Depende de:** 4 e 5.
- **Feito:** Orla (coqueiros, quiosques, prédios, mar), Porto (contêineres,
  guindastes, navio) e Grade Neon (grade no chão, montanhas de arame, muro de
  luz), com objetos gerados por regras e sprites escalados; céu com nuvens
  pontilhadas, estrelas, sol listrado e silhuetas por tema. Zonas de drift com 3
  estrelas e pontos de clipping (pista, minimapa e HUD; o bot mira o clipping).
  Drift Solo (2 voltas) com fantasma do melhor percurso a cada 100 ms (4–9 KB,
  salvo em LittleFS) e estrelas por mapa no celular. Música reativa no celular
  (filtro, camadas pelo multiplicador no compasso seguinte, fita parando,
  arpejo no banco, +2 semitons na última volta), "sua trilha" com arquivo do
  celular e os phonks "Orla Proibida" e "Contêiner 808" (cowbell e 808). No
  simulador, os 4 mapas custam de 0,9× a 1,2× o Pôr do Sol para desenhar.
  Depois do primeiro teste, os traçados foram refeitos com muito mais curvas
  (16 a 26 por volta: S, grampos e chicanes), e as zonas, os cones e as metas
  de estrelas foram recalibrados com o bot.
  Falta medir o FPS no aparelho.

### Parte 7 · Montanhas e noite → v0.8
- **Objetivo:** subidas, descidas e a noite.
- **Itens:**
  - altura e largura por ponto: **Zigue‑Zague** e **Garagem Espiral** (Mp3);
  - **Monte Kiri** (touge) com valeta e medalhas de grampo; a batalha vem na
    parte 11 (Mp3b);
  - hora do dia, chuva e neblina (Mp5);
  - faróis, poças de luz, brilho e asfalto molhado (G6);
  - câmeras: campo de visão dinâmico, balanço no drift, para‑choque, vista de
    cima e olhar para trás (G8);
  - faixas de **eurobeat** do touge e synthwave da noite (S5).
- **Pronto quando:** descer o Monte Kiri à noite com chuva a ≥ 25 fps.
- **Depende de:** 6.
- **Feito:** altura e largura em cada ponto da pista (interpoladas como o
  traçado), com gravidade na ladeira (14% no trecho mais íngreme do Kiri) e a
  câmera inclinando com o morro. Três mapas novos: **Zigue‑Zague** (serra de
  dia, grampos em cascata, guard‑rail, cedros e placas), **Monte Kiri** (touge
  noturno de mão dupla estreita, com **valeta** no lado de dentro das curvas e
  **medalhas** de bronze/prata/ouro em 5 grampos pelo ângulo e pela velocidade)
  e **Garagem Espiral** (duas rampas em hélice de 2,5 voltas, pilares e a
  cidade à noite). **Hora do dia** (do mapa, dia, tarde, noite) e **clima**
  (seco, chuva com aderência −25% e spray, neblina), escolhidos no celular antes
  de correr. À noite: **faróis** que somam luz ao asfalto, **poças de luz** dos
  postes, **brilho** nas lâmpadas e nas lanternas; na chuva: riscos na tela,
  reflexo do carro e das luzes no asfalto molhado. **Câmeras**: atrás (campo de
  visão que abre com a velocidade e balanço para fora no drift), para‑choque e
  de cima; botão **TRÁS** no celular olha para trás enquanto segura. Faixas
  originais: os eurobeats **"Descida de Kiri"** e **"Valeta Turbo"** (baixo em
  oitavas, metais e supersaw) e o synthwave **"Neon na Chuva"**. No simulador,
  o Kiri à noite com chuva custa 1,3× o Pôr do Sol (limite 1,6×; a medida
  agora compara cada quadro com um quadro de referência, sem ruído da máquina).
  Falta medir o FPS no aparelho.

### Parte 8 · Garagem de carros → v0.9
- **Objetivo:** escolher entre vários carros que dirigem diferente.
- **Itens:**
  - peças da malha: alargadores, faróis, aerofólios e cambagem (K2);
  - os **11 carros** com pinturas (K3);
  - `CarSpec` por carro e classe D→S (K5);
  - vários carros na física, com colisão entre eles (1.2);
  - LOD + cache de malha (K4);
  - rodas girando, suspensão, sombra pelo sol e luz de freio (G5).
- **Pronto quando:** a folha do showroom está aprovada por você, e 6 carros na pista
  mantêm ≥ 25 fps.
- **Depende de:** 3 e 4.
- **Feito:** um **gerador** único (`carmesh.cpp`) monta todos os carros a partir
  da ficha: carroceria por seções, faróis fixos, **escamoteáveis** (sobem à
  tarde, à noite e na neblina), redondos duplos ou em barra; lanternas em faixa,
  redondas, em barras verticais ou inteiriças; aerofólio GT ou em arco;
  alargadores, splitter, saias, difusor, linha de 4 portas, aros de 5 raios,
  malha ou disco, e cambagem dianteira. **12 carros** (o Protótipo e os 11 do
  CARROS.md), cada um com pintura assinatura em 6 padrões (faixa, bicolor,
  capô e teto, racing, frente, porta) e `CarSpec` (potência, velocidade,
  aderência, esterço, drift e massa) com **classe D→S**, aplicado nas duas
  físicas. **Níveis de detalhe** (≤ 420, ~150 e ~55 triângulos) num cache com
  vértices em ponto fixo (RAM: 58%). Modo **Trem de Drift** com 5 bots guiados
  pelo piloto automático e **colisão** carro‑carro (dois círculos por carro,
  impulso pela massa, giro por batida fora do centro). **Animações**: rodas
  girando (as de trás patinam no drift e travam no freio de mão), mergulho na
  freada, luz de freio, sombra projetada pelo sol (longa à tarde). Tela
  **GARAGEM** no celular com atributos em barras, cores e padrão (`pt`, salvo no
  M5Stick). No simulador, a classe S chega a 207 km/h contra 138 do Pardal R, e
  os 5 bots na tela somam até 0,32× do Pôr do Sol ao quadro (os de longe viram
  caixas), e o quadro inteiro fica em até 1,56×. Falta você aprovar a
  folha do showroom e medir o FPS no aparelho.

---

## Bloco C — Rivais e carreira

### Parte 9 · Adversários → v0.10
- **Objetivo:** correr contra alguém.
- **Itens:**
  - IA em camadas: linha, velocidade, ultrapassagem e erro humano (M8);
  - nitro carregado pelo drift (M8);
  - **modo Corrida** contra 3 a 5 carros.
- **Pronto quando:** a IA completa 50 corridas no simulador sem travar, e você
  ganha às vezes e perde às vezes.
- **Depende de:** 8.
- **Feito:** cada mapa ganha uma **linha de corrida** (elástico de 120
  passadas que corta as curvas, com a velocidade de cada ponto pelo raio e
  duas passadas de frenagem para trás). A IA, em camadas (MECANICAS 6.4):
  persegue a linha alguns pontos à frente, controla a velocidade pela menor
  velocidade da linha adiante, sai para o lado com mais espaço para
  **ultrapassar**, se afasta de quem está ao lado, e **erra** nos pontos de
  frenagem (freia tarde ou abre a curva). Personalidade por nível (ritmo,
  chance de erro, agressividade) e por piloto. Equilíbrio sem trapaça: a
  distância para o jogador muda só a chance de erro e o ritmo (até −5% quem
  está na frente), nunca a física. Presa? Dá ré; depois de 6 s, volta para a
  linha. **Nitro** carregado pelo drift (pontos para o jogador, tempo e drift
  para a IA): +30% de força e +15% de velocidade máxima nas duas físicas.
  **Modo Corrida**: grade de 2 em 2 com rivais de classe parecida, posição e
  barra de nitro no M5Stick, ordem de chegada com bônus por posição, e no
  celular o botão NITRO, POS, a chegada e a escolha de RIVAIS e NÍVEL
  (`ai,<nível>,<quantos>`). No simulador: 50 corridas sem travar (o piloto
  automático ficou 11 vezes em 1º e 6 em último), 270 voltas da IA sem
  rodar, e os níveis em 144 / 136 / 131 s (5,4% e 4,1% de diferença). De
  quebra, corrigido um erro antigo: na contagem regressiva o freio virava ré
  e os carros recuavam; agora todos esperam parados. Falta jogar no aparelho.
- **Dois modos** (pedido depois da Parte 9): **Drift**, só nos mapas de
  curvas (Orla, Grade Neon, Garagem Espiral e Monte Kiri), ganha quem fizer
  mais pontos: sozinho com fantasma e estrelas, ou com 1 a 5 rivais que
  derrapam e pontuam pela mesma conta (o Drift Attack, o Drift Solo e o Trem
  de Drift viraram este modo). **Corrida**, nos mapas com retas (Pôr do Sol,
  Porto Brasa, Zigue‑Zague e Monte Kiri), ganha quem chegar primeiro. Cada
  modo tem a sua lista de mapas (`ModeDef.maps`). No simulador, 24 provas de
  drift com 1 a 5 rivais: o piloto automático ganhou 11 e ficou em último 6,
  e os rivais fazem 11,8 / 15,7 / 22,0 mil pontos por nível.

### Parte 10 · Carreira v1 → v0.11
- **Objetivo:** o coração do jogo: vencer o rival = ganhar o carro dele.
- **Itens:**
  - tabelas da carreira + `CareerSave` (C1);
  - Lista dos Reis no celular + tela de desafio 3D (C2);
  - eventos da liga com REP, créditos e estrelas (C3);
  - **batalha contra o rival #10 e ganhar o Lince S** (C4);
  - garagem com peças e pinturas (C5);
  - HUD completo no celular: conta‑giros, ângulo, mini‑mapa (Ct3).
- **Pronto quando:** a partir de uma carreira nova, você vence o Duda e dirige o
  carro dele, e desligar/ligar mantém tudo.
- **Depende de:** 9.
- **Feito:** `career.h/.cpp` com a Lista dos Reis (10 rivais, só o #10 Duda
  jogável por enquanto), 4 eventos da liga com REP, créditos e estrelas
  (repetir paga metade), a batalha de 3 rodadas contra o Duda e o Lince S como
  prêmio, mais uma ficha (créditos, +20% de REP ou motor 3). Garagem com 6 peças
  em 3 níveis, índice de desempenho por carro com limite de classe, e pintura.
  Tudo fica no `CareerSave` de 324 bytes (chave `cr1`). No M5Stick, a **tela de
  desafio** mostra o carro do rival girando num estúdio com número, nome,
  classe e a provocação. No celular, **CARREIRA** tem as abas Lista dos Reis
  (requisitos, rodadas, VER NO M5STICK e DESAFIAR), Liga e Garagem, e os
  pop‑ups da história, do resultado e da batalha. O **painel do carro** no
  celular mostra o conta‑giros com a marcha, a barra do ângulo de drift e o
  mini‑mapa com você e os rivais (dá para esconder nos ajustes). No
  simulador, o piloto automático vence o Duda em cerca de 15 minutos de
  corrida a partir de uma carreira nova e o save volta igual. Falta jogar no
  aparelho.

### Parte 11 · Duelos → v0.12
- **Objetivo:** os formatos de duelo de drift.
- **Itens:**
  - IA de drift, **tandem** e juiz (M9);
  - **batalha de touge** no Monte Kiri (Mp3b);
  - iniciações e superfícies: clutch kick, terra, neve (M6);
  - mapa **Festival** (Mp8, parte 1);
  - **rivais 9, 8 e 7** (C6);
  - temas dos rivais, vinhetas e camada de tensão no tandem e no touge (S6).
- **Pronto quando:** 4 rivais vencíveis na carreira.
- **Depende de:** 10.
- **Feito:** `duel.cpp` com o **Tandem** (duas baterias com os papéis
  trocados; o juiz dá nota de Linha, Ângulo e Estilo, e o perseguidor ganha
  pela proximidade e por imitar o ângulo do líder) e o **Touge** no Monte Kiri
  (gato e rato: o perseguidor ganha a diferença de tempo, e quem passa e segura
  a frente leva 5 s). Empate pede "MAIS UMA" com mais duas baterias. A IA
  persegue mantendo a distância, e o celular mostra LÍDER/PERSEGUIDOR com a
  proximidade ou a diferença, e o resultado por bateria. **M6:** clutch kick
  (tirar e pisar duas vezes no acelerador joga a traseira), iniciações
  reconhecidas (embreagem, pêndulo, freio, power over: +0,5 no multiplicador),
  um **trecho de terra** no Zigue‑Zague (marrom, sem faixa, poeira, menos
  aderência) e a **neve** como novo clima (céu e chão brancos, flocos, aderência
  de 55%). O mapa **Festival** é uma pista de gincana num estacionamento, com
  arquibancadas cheias, tendas, fumaça colorida e uma torcida que pula e dispara
  flashes num combo ×4, com som no M5 e no celular. Na carreira, **Mika (#9),
  Barbosa (#8) e Iara (#7)** são jogáveis, cada um com uma liga de 4 eventos
  (Drift Attack, tandem, touge, contrarrelógio e corridas) e **feitos** pedidos
  antes do desafio (combo de 5.000, 3 estrelas numa zona, vencer no Porto, volta
  sem grama, 10 s colado num tandem, 3 transições num combo). O save continua com
  324 bytes: os feitos ocupam 2 bytes que eram enchimento, e um save da Parte 10
  abre sem perder nada. **S6:** vinhetas de vitória e derrota no M5, um tema
  curto para cada um dos 4 primeiros rivais na tela de desafio, e uma camada de
  tensão no celular (zumbido grave e batida de coração que crescem com a
  proximidade). No simulador, o piloto automático vence os 4 rivais em cerca de
  55 minutos de corrida a partir de uma carreira nova. Falta jogar no aparelho.

### Parte 12 · Cidade viva → v0.13
- **Objetivo:** a cidade ganhar vida.
- **Itens:**
  - **trânsito**, raspões e Hora do Rush (Mp4);
  - **Centro** com semáforos, Sprint A→B e atalhos (Mp6);
  - **Cidade Neon** e **Elevado**;
  - eventos vivos: trem, ponte, guindaste e apagão (Mp7);
  - ordem de desenho correta (G10).
- **Pronto quando:** a Orla com trânsito roda a ≥ 25 fps, e não há erro de desenho
  no Elevado.
- **Depende de:** 9 (os carros da IA) e 7.
- **Feito:** `traffic.cpp` põe 8 carros civis na **Hora do Rush** (Orla, Porto,
  Pôr do Sol e Centro). Eles seguem a faixa, dão seta para trocar de faixa, param
  no sinal vermelho e reaparecem à frente. Passar raspando de lado enquanto
  derrapa dá **+250** e +0,5 no multiplicador, e o terceiro raspão do combo é uma
  **COSTURA** (+1.500). Encostar corta os pontos do combo pela metade, e bater
  forte acaba com ele. `city.cpp` traz o **Centro**: um mapa de quarteirões
  com 3 semáforos (verde, amarelo e vermelho; passar no vermelho dá +600 com
  risco de trânsito cruzando), o **Sprint A→B** (largada num ponto e chegada em
  outro) e um **atalho** pelo meio do quarteirão que economiza uns 10 s. O
  **Elevado** é uma pista que passa por cima de si mesma, e a **Cidade Neon**
  é um labirinto de avenidas à noite. **Mp7:** no Centro, uma passagem de nível
  com cancela e trem (passar no último segundo dá +1.000); no Porto, uma **ponte
  levadiça** que sobe (dá para esperar ou pegar o desvio) e um **guindaste** que
  baixa um contêiner numa das faixas; na Cidade Neon, um **apagão** que deixa
  só os faróis. A IA, o piloto automático e o trânsito param ou desviam.
  **G10:** um buffer de profundidade (1/z por triângulo, em PSRAM) liga só
  quando o cruzamento do Elevado está à vista. No simulador, o Elevado tem 0
  quadros com erro de desenho (eram 72 só com a ordem do pintor), com um custo
  de 1,29× o Pôr do Sol. A Orla com trânsito custa 1,10×. Falta medir o FPS no
  aparelho.

### Parte 13 · A Coroa → **v1.0**
- **Objetivo:** a carreira completa.
- **Itens:**
  - Batalha de Pressão e maestria (M10);
  - mapas do Interior (Canavial, Pátio de Trem, Aeroporto, Deserto, Lago
    Congelado) + Iroha Duplo, Turnpike, Sete Curvas e Passo Velho;
  - **rivais 6 a 1 e O Rei** (C7);
  - faixas das regiões restantes + tema **"Coroa"** do Rei (S5, S6).
- **Pronto quando:** o "jogador bot" do simulador termina a carreira inteira, sem
  muro de progressão, e você vence O Rei.
- **Depende de:** 11 e 12.
- **Feito:** **M10:** a **Batalha de Pressão** (duas baterias, uma barra que
  cai para quem fica para trás, mais rápido se o da frente está de lado;
  batida, grama e rodada tiram um pedaço, e zerou perdeu) e a **maestria** de
  cada carro (5 níveis por XP: esterço, potência, combo começando em ×1,5 e
  nitro mais longo). O save da carreira foi para a versão 2 (400 bytes) e
  converte o antigo. **Mapas:** Canavial (terra), Pátio de Trem (com trem),
  Aeroporto, Deserto (a areia não corta o combo), Lago Congelado (gelo com
  metade da aderência), Iroha Duplo, Turnpike, Sete Curvas (Sprint A→B) e
  Passo Velho, com 9 objetos novos. **C7:** os rivais #6 a #1 e O Rei, com
  ligas de 4 eventos, batalhas de corrida, drift, tandem, touge e pressão, e 8
  feitos novos (juiz, clips seguidos, nitro, drift longo, Monte Kiri, classe
  A, Lago e pressão); o cartão final **O NOVO REI**. **S5/S6:** quatro faixas
  novas no celular (Poeira Vermelha, Trilho de Ferro, Lago de Cristal e Aurora
  na Turnpike), os temas de Theo, Nina, Kenji, Orca e Rex e o tema **"Coroa"**
  no M5Stick. No simulador, o bot joga a carreira inteira do Pardal R até O
  Rei, vencendo cada rival na primeira tentativa, em 188 minutos de corrida
  (nenhum rival passa de 37). Os testes de nível da IA agora passam por todos
  os mapas nos três níveis.

---

## Bloco D — Depois do 1.0

### Parte 14 · Som e acabamento → v1.1
- **Itens:**
  - som de motor no alto‑falante (ROADMAP Fase 7);
  - som do motor no celular (Ct8);
  - HUD animado e transições (G9);
  - faróis escamoteáveis e suspensão animados (K6);
  - replay com câmeras de TV + modo foto (G11);
  - **rádios oldschool** com chiado entre estações (S7).
- **Pronto quando:** no simulador, a nota do motor sobe com o giro, as marchas
  trocam, o escapamento estoura e o pneu só canta de lado; a cortina, a
  contagem, o combo e o multiplicador aparecem animados; o replay segue o
  carro pelas câmeras de TV e o modo foto gira em volta da cena parada. No
  Playwright, o rádio troca de estação, o motor do celular segue o giro e a
  foto do M5Stick vira um PNG.
- **Feito:** **Motor (Fase 7):** `engine.cpp` sintetiza o motor no
  alto‑falante do M5Stick em três canais (motor, pneu e escapamento): a nota
  vai de 110 Hz em marcha lenta a 620 Hz no corte, cai um instante na troca de
  marcha, o pneu canta só derrapando no asfalto e o escapamento estoura 2 a 4
  vezes ao tirar o pé em giro alto. O som do motor sai no M5Stick, no celular,
  nos dois ou em nenhum (Ajustes). **Ct8:** no celular, o motor é feito no Web
  Audio (dente de serra e quadrada num filtro, ruído para o pneu, assobio do
  turbo e estouros), seguindo o giro da telemetria. **S7:** o botão 📻 troca
  de rádio (Touge FM, Phonk 808, Neon Wave, Fita K7 e Rádio Garagem) com
  chiado entre as estações e o nome da faixa num letreiro; a estação troca de
  faixa a cada duas voltas da música. **G9:** uma cortina diagonal cobre as
  trocas de cena (largada, fim e volta ao título), a contagem cai com um
  "soco" em vermelho, amarelo e verde, o combo guardado sobe do carro e
  apaga, o multiplicador pisca quando sobe e as faixas de aviso entram e saem
  deslizando. **K6** já estava feito desde a Parte 8. **G11:** o jogo guarda
  os últimos 10 s de todos os carros (25 vezes por segundo) e separa a janela
  do melhor drift da corrida; no fim, **REPLAY** no celular mostra esse drift
  com cortes a cada 3 s entre duas câmeras na beira da pista (com zoom),
  helicóptero e uma câmera baixa no lado do carro, em formato de TV. O **modo
  foto** congela a cena: o volante gira a câmera em volta do carro, os pedais
  aproximam e afastam, e **SALVAR** manda o quadro (RGB565, em faixas de 20
  linhas) para o celular, que baixa um PNG 4× maior. Sem PSRAM, o replay só
  reserva os 60 KB se sobrar memória.

### Parte 15 · Extras (escolher à vontade)
- Layouts do controle (Ct5) e temas VHS, Fliperama, Painel anos 90 e LCD (Ct7).
- Gamepad físico, 2º celular, foto, backup da carreira e OTA (Ct10).
- **Quarto Gigante** (Mp8), **Pista do Dia** (Mp9) e **Sua Rua** com GPX +
  editor de pista (Mp10).
- Pós‑jogo: revanches, versões Lenda e Nova Coroa+ (C8).
- 2 jogadores (ESP‑NOW).
- Gouraud no carro, texturas e sujeira (G12).
- Mini editor de faixas de música + créditos da comunidade (S8).
- **Feito na Parte 15:** Quarto Gigante, Pista do Dia, Sua Rua (GPX e
  desenho), pós‑jogo C8 (revanches, Lenda, Nova Coroa+), a **Fumaça 2.0**
  (pedido: duas rodas, volume, cor do vinil no combo ×5), os layouts Canhoto,
  Arcade e Uma mão (Ct5), os temas VHS, Fliperama, Painel 90 e LCD (Ct7),
  gamepad e backup da carreira (Ct10). Ficam para quando houver o aparelho em
  mãos: 2º celular, OTA e 2 jogadores (ESP‑NOW); e, opcionais, layout
  personalizado, Gouraud/texturas (G12) e o editor de música (S8).

### Parte 16 · Vitrine do projeto (README completo)
- **Objetivo:** quem abre o repositório entende o jogo em 10 segundos e quer
  jogar: um README bonito, com banners, trailer e galerias.
- **Quando:** pode ser feita a qualquer momento (a partir da Parte 8 já há
  conteúdo de sobra); depois, o material é **regenerado a cada versão** por
  script, sem trabalho manual.
- **Itens:**
  - **banners** gerados pelo próprio renderizador (`tools/banner/`): o
    principal (animado em GIF/WebP, com fumaça e luzes piscando), um por
    **mapa** (céu, cenário e o nome no estilo do jogo) e um da **garagem**
    com os carros lado a lado;
  - **trailer** curto (30 a 45 s, MP4 + GIF leve para o README) montado pelo
    simulador: o piloto automático corre, uma "direção" escolhe as câmeras
    (atrás, para‑choque, de cima, câmera de TV na beira da pista), cortes no
    ritmo de uma faixa da trilha, letreiros ("12 CARROS", "7 MAPAS", "CONTROLE
    PELO CELULAR") e o logo no fim; quadros salvos pelo `sim` e unidos com
    `ffmpeg`;
  - **GIFs curtos** de cada mecânica: drift com combo subindo, zona de drift
    com estrelas, clipping, valeta e medalha do Monte Kiri, chuva à noite,
    faróis escamoteáveis levantando, Trem de Drift com batida;
  - **vídeo do controle** no celular (Playwright grava a tela): menu, garagem
    trocando a pintura, volante e pedais, vibração nos eventos;
  - **foto/montagem do aparelho**: M5Stick ao lado do celular (foto real
    sua, quando houver; até lá, uma montagem com as capturas);
  - **README reorganizado**: banner animado no topo, trailer logo abaixo,
    selos (CI, versão, licença), "em 3 passos" para jogar, galeria de mapas e
    de carros (tabela com miniatura, classe e arquétipo), "como jogar" com os
    GIFs das mecânicas, controles, tecnologia (diagrama do renderizador e da
    física), estrutura, desenvolvimento, roadmap e créditos;
  - **versão em inglês** (`README.en.md`) com as mesmas imagens;
  - `tools/showcase/make_all.sh` gera tudo, e o CI confere se o README aponta
    só para arquivos que existem; os vídeos ficam leves (GIFs ≤ 3 MB, trailer
    como MP4 anexado ao lançamento no GitHub).
- **Pronto quando:** você abre o README no celular e no PC, o trailer e os
  banners carregam rápido, e aprova a página.
- **Depende de:** 8 (refazer depois de 13 e 14).
- **Feito na Parte 16:** `tools/showcase/showcase.cpp` filma o núcleo do jogo
  (o mesmo código do M5Stick) e `make_all.py` monta tudo em `docs/showcase/`:
  `hero.gif` (banner animado: Raijin 7 de lado na Orla ao entardecer, logo à
  esquerda), um PNG por mapa e `mapas.png`, os carros e `garagem.png`, 8 GIFs
  de mecânica (combo, zona, Monte Kiri, chuva, trem, fumaça colorida, corrida,
  faróis escamoteáveis), o trailer de 33 s (16 tomadas com câmeras de TV e
  letreiros; `trailer.mp4` sem áudio e `trailer.gif` 480×270) e a montagem do
  aparelho. `phone.js` grava o controle com o Playwright e o servidor falso
  (`controle.gif`). `make_all.sh` roda tudo e `check_links.py` confere os links
  e o limite de 3 MB dos GIFs (também no CI, junto com a compilação da
  vitrine). O MP4 (3 MB) ficou no repositório para o link do README funcionar;
  se quiser, anexe-o a um lançamento no GitHub e troque o link.

---

## Atalhos (se quiser algo divertido antes)

Algumas partes podem ser adiantadas sem quebrar a ordem:

| Quer… | Faça antes | Requisito mínimo |
|---|---|---|
| ver o papel de parede oldschool já | Ct2 sozinho | nenhum (só o celular) |
| ouvir a música reagindo ao drift já | S1 + S2 | nenhum: usa os eventos que o jogo já manda (mult, bank, wipe, crash) |
| um mapa novo rápido | Grade Neon | Parte 3 |
| o modo atração com TOP 10 | Ct6 | nenhum |
| um README de vitrine já | Parte 16 | nenhum: tudo sai do simulador |

---

## Progresso

- [x] Parte 1 · Medir e acelerar *(código pronto; falta medir no aparelho)*
- [x] Parte 2 · Controle melhor *(falta testar no celular real)*
- [x] Parte 3 · Jogo em dados
- [x] Parte 4 · Física 2.0 (falta o teste cego no aparelho)
- [x] Parte 5 · Menus e oldschool (falta testar no celular real)
- [x] Parte 6 · Primeiros mapas (falta medir o FPS no aparelho)
- [x] Parte 7 · Montanhas e noite (falta medir o FPS no aparelho)
- [x] Parte 8 · Garagem de carros (falta aprovar o showroom e medir o FPS no aparelho)
- [x] Parte 9 · Adversários (falta jogar no aparelho)
- [x] Parte 10 · Carreira v1 (falta jogar no aparelho)
- [x] Parte 11 · Duelos (falta jogar no aparelho)
- [x] Parte 12 · Cidade viva (falta medir o FPS no aparelho)
- [x] Parte 13 · A Coroa (v1.0)
- [x] Parte 14 · Som e acabamento (v1.1)
- [x] Parte 15 · Extras (o que dá sem o aparelho; ESP‑NOW, OTA e 2º celular ficam para depois)
- [x] Parte 16 · Vitrine do projeto (falta você aprovar a página e trocar a montagem por uma foto real)

**Próximo passo:** Parte 1 (precisa do M5Stick) e, em paralelo, Parte 2 (dá
para fazer quase toda no simulador e no Playwright).
