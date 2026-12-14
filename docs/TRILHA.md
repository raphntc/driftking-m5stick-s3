# DRIFT KING — Plano da trilha sonora

**Objetivo:** música com **cara de drift**, que **reage ao que você faz**: cresce
com o combo, para na batida e explode no ×5. Tem um estilo por região e um tema
por rival, e cabe no M5Stick + celular.

**Regra de ouro:** todas as músicas são **composições originais** do jogo.
Nenhuma música, trecho ou sample de artistas existentes; só os **gêneros** servem
de inspiração. A música do próprio jogador toca só no celular dele.

Complementa a Fase 7 do [ROADMAP.md](ROADMAP.md), o [CONTROLE.md](CONTROLE.md)
(som no celular, oldschool) e o [MAPAS.md](MAPAS.md) (regiões).

---

## 1. Pesquisa: o som do drift

| Gênero | Ligação com o drift | Marca registrada | BPM |
|---|---|---|---|
| **Eurobeat** | trilha clássica das batalhas de touge da cultura japonesa (anime e jogos de drift dos anos 90/2000) | sintetizador rápido, metais de sintetizador, baixo em oitavas, **subida de tom no último refrão** | 150–160 |
| **Drift phonk** | nasceu na Rússia no fim dos anos 2010 com vídeos de drift, e explodiu no TikTok; vem do rap de Memphis | **melodia de cowbell** (sino de 808), **baixo 808 pesado e distorcido**, vocais picotados | 130–160 |
| **Phonk brasileiro** | vertente própria, ligada à dança brasileira (funk) | batida do funk + cowbell e 808 do phonk | 125–135 |
| **Synthwave / outrun** | estética de carro à noite e neon dos anos 80 | arpejos, baixo pulsante, bateria eletrônica com eco | 95–118 |
| **Breakbeat / drum'n'bass** | velocidade e jogos de corrida dos anos 90 | bateria quebrada e rápida, baixo grave | 160–175 |
| **City pop / lo‑fi** | clima de garagem, noite na cidade, anos 80 japoneses | acordes jazzísticos, piano elétrico, bateria macia | 80–100 |
| **Chiptune** | fliperama e videogame antigo (oldschool) | ondas quadradas, triangulares e ruído | qualquer |

### Música que reage ao jogo (pesquisa de música adaptativa)
- **Camadas verticais:** a mesma música com instrumentos entrando e saindo
  conforme a intensidade, sem quebrar o ritmo.
- **Trechos horizontais:** trocar de trecho em momentos marcantes (vitória,
  derrota, última volta). A troca acontece no fim do compasso.
- **Valor de intensidade:** um número (no nosso caso, multiplicador + velocidade
  + proximidade do rival) escolhe as camadas.

---

## 2. Onde toca o quê

| Onde | Papel | Por quê |
|---|---|---|
| **Celular** (Web Audio, com fone ou caixinha) | **trilha principal**, som do motor no celular e efeitos musicais | som muito melhor; o celular tem processamento de sobra |
| **M5Stick** (alto‑falante pequeno) | **chiptune** nos menus e no modo atração; na corrida, motor e efeitos | combina com o oldschool e não briga com o motor |
| **Sem celular tocando** | o M5Stick toca uma versão chiptune da faixa da corrida (opcional) | o jogo nunca fica mudo |

---

## 3. Trilha por região e situação

| Região / momento | Gênero | Faixas (nomes provisórios) |
|---|---|---|
| **Menus e garagem** | city pop / lo‑fi | "Garagem 2AM", "Cera e Polimento" |
| **Porto Brasa** (cidade) | **phonk brasileiro** e drift phonk | "Orla Proibida", "Contêiner 808", "Sinal Vermelho" |
| **Cidade Neon / Elevado** | synthwave | "Neon na Chuva", "Viaduto Infinito" |
| **Touge japonês** | **eurobeat** | "Descida de Kiri", "48 Grampos", "Valeta Turbo" |
| **Serra** | rock de sintetizador | "Guard‑Rail" |
| **Interior / Deserto** | breakbeat | "Poeira Alta", "Canavial 170" |
| **Lago Congelado** | trance suave | "Gelo Fino" |
| **Grade Neon** | synthwave/outrun | "Horizonte Roxo" |
| **Quarto Gigante** | chiptune | "Pista de Papelão" |
| **Festival** | phonk pesado | "Fumaça Colorida" |
| **Batalha de rival** | tema do rival (motivo de 4 notas) remixado no gênero da casa dele | 10 temas + **"Coroa"** (tema do Rei) |
| **Vitória / derrota / recorde** | vinhetas curtas | 3 a 5 s cada |

Cada rival tem um **motivo musical** de 4 notas que aparece na tela de desafio,
na batalha e de forma "triste" quando ele perde. É um detalhe barato que dá
personalidade.

---

## 4. Música que reage ao drift

| O que acontece no jogo | O que acontece na música | Tipo |
|---|---|---|
| Contagem 3‑2‑1 | 3 batidas no tempo da música; o "GO" cai no 1º tempo | sincronia |
| Andando sem drift | só bateria e baixo, **com filtro abafado** | camada |
| Drift começa | o filtro abre (o som "acende") | camada |
| Multiplicador ×2 | entram os chimbais e a percussão (cowbell no phonk) | camada |
| ×3 | entra o baixo cheio | camada |
| ×4 | entra a melodia principal | camada |
| **×5** | **"drop"**: tudo + um sintetizador extra e um leve tremor da imagem no celular | camada |
| Pontos guardados (banco) | vinheta curta de "cha‑ching" no tom da música + virada de bateria | efeito |
| Combo perdido / batida | **"fita parando"** (o tom cai e a música para) e volta no próximo compasso, só com bateria | efeito |
| Última volta | **sobe um tom** (clássico do eurobeat) | trecho |
| Rival colado (tandem/touge) | camada de tensão (pulso grave) cresce com a proximidade | camada |
| Batalha de pressão, barra baixa | batida de coração e filtro fechando | camada |
| Chegada | vinheta de vitória ou derrota no fim do compasso | trecho |
| Pausa | filtro bem fechado + volume baixo | — |

**Tempo:** as camadas entram **no próximo compasso** e os efeitos **no próximo
tempo**, para tudo soar musical. A latência da rede (dezenas de ms) não
atrapalha.

---

## 5. "Sua trilha" e rádios

- **Sua trilha:** escolher músicas do próprio celular (botão "arquivo"). Elas
  tocam só no celular e **nunca vão para o M5Stick**. Mesmo sem camadas, o
  **filtro reativo** funciona: abafada fora do drift, aberta no drift, e a "fita
  parando" na batida.
- **Rádios oldschool:** um botão troca de "estação", com **chiado de rádio** entre
  elas, como num rádio de carro anos 90:
  - **Touge FM** (eurobeat);
  - **Phonk 808** (phonk e phonk brasileiro);
  - **Neon Wave** (synthwave);
  - **Fita K7** (sua trilha);
  - **Rádio Garagem** (lo‑fi).
- **Locutor em texto** (sem voz): ao trocar de estação, o nome da faixa rola no
  topo do controle estilo painel de rádio, com "Tocando agora…".

---

## 6. Como fazer (técnico)

### 6.1 No celular: sequenciador próprio (estilo tracker)

- **Sequenciador em JavaScript** sobre Web Audio, no estilo dos trackers
  antigos: padrões de 16 passos × canais, tocados com agendamento à frente
  (*lookahead*) no relógio de áudio, sem engasgo.
- **Instrumentos sintetizados** (sem arquivos de áudio):

  | Instrumento | Como |
  |---|---|
  | Bumbo | seno com queda de tom |
  | Caixa | ruído + tom curto |
  | Chimbal | ruído com filtro passa‑altas |
  | **Cowbell** (phonk) | 2 ondas quadradas (~540 e ~800 Hz) com filtro e queda rápida, como a 808 |
  | **808** | seno com queda de tom + distorção |
  | **Supersaw** (eurobeat/trance) | 3 a 5 serras levemente desafinadas |
  | Metais de sintetizador | serras com filtro que abre rápido |
  | Pad / piano elétrico | senos e triângulos com envelope lento |
  | Chiptune | quadrada, triangular e ruído |
- **Formato da música:** JSON compacto (tempo, instrumentos, padrões, ordem,
  camadas). São **3 a 8 KB por faixa**.
- **Onde ficam:** as faixas ficam no **LittleFS do M5Stick** (`/musica/*.json`)
  e o celular baixa uma faixa por vez quando precisa e guarda em cache. A página
  do controle continua pequena.
- **Mixer:** volumes de música, motor e efeitos; a música abaixa um pouco nos
  efeitos fortes.
- **Cuidados:**
  - o áudio só liga depois de um toque (regra dos navegadores): o botão START
    destrava;
  - no iPhone, a chave de silencioso pode calar a página: mostrar um aviso.

### 6.2 No M5Stick: chiptune

- **3 vozes** (quadrada, triangular, ruído) mixadas a 16 kHz numa tarefa no
  núcleo 0 (o jogo roda no núcleo 1), saindo pelo ES8311.
- Toca as **mesmas faixas** em versão reduzida (o JSON tem uma "redução
  chiptune").
- Cabe junto com o motor sintetizado da Fase 7.

### 6.3 Ferramentas

- **Tocador de teste** (página no PC): carrega uma faixa e tem botões para
  simular ×2…×5, banco, batida e última volta.
- **Mini editor** no navegador (Parte 15): grade de passos para compor e
  exportar o JSON, abrindo espaço para faixas da comunidade.
- **Licença:** todas as faixas do jogo são originais e ficam sob a licença do
  projeto. Contribuições de faixas exigem CC0 ou CC‑BY, registradas em
  `docs/CREDITOS.md`.

---

## 7. Etapas

| # | Etapa | Pronto quando |
|---|---|---|
| S1 | Sequenciador + instrumentos + formato JSON + mixer; faixas **"Garagem 2AM"** (menu) e **"Horizonte Roxo"** (corrida) | música tocando no celular sem engasgo e sem atrasar o controle |
| S2 | **Música reativa**: filtro, camadas ×2…×5, banco, "fita parando", contagem no tempo | jogar e sentir a música seguindo o combo |
| S3 | Chiptune no M5Stick (menus e modo atração) | o M5Stick toca o tema no modo atração |
| S4 | **Sua trilha** (arquivos do celular) com filtro reativo | — |
| S5 | Faixas por região: phonk brasileiro (Porto Brasa) e eurobeat (touge) primeiro | cada região com 2 faixas — Parte 13: **Poeira Vermelha** (phonk brasileiro: Canavial e Deserto), **Trilho de Ferro** (phonk industrial: Pátio e Aeroporto), **Lago de Cristal** (synthwave gelada: Lago Congelado) e **Aurora na Turnpike** (eurobeat: Turnpike, Sete Curvas e Passo Velho; o Iroha Duplo usa a Descida de Kiri) |
| S6 | Temas dos rivais, tema "Coroa", vinhetas de vitória/derrota, subir um tom na última volta, camada de tensão no tandem/touge | Parte 11: vinhetas de vitória e derrota e os temas de Duda, Mika, Barbosa e Iara no chiptune do M5; camada de tensão (zumbido e coração) no celular. Parte 13: os temas de Theo, Nina, Kenji, Orca e Rex, e o tema **"Coroa"** do Rei (fanfarra lenta em si bemol), que toca na tela de desafio do Rei e de novo quando você o vence. Falta subir um tom na última volta |
| S7 | **Rádios oldschool** com chiado entre estações | Parte 14: botão 📻 e Ajustes → Rádio: Faixa do mapa, Touge FM (eurobeat), Phonk 808, Neon Wave (synthwave), Fita K7 (sua trilha) e Rádio Garagem; chiado de rádio entre as estações, letreiro com a faixa, e a estação troca de faixa a cada duas voltas |
| S8 | Mini editor de faixas + créditos da comunidade | — |

---

## Fontes

- [Phonk (Wikipedia)](https://en.wikipedia.org/wiki/Phonk)
- [What is drift phonk (BandLab)](https://blog.bandlab.com/what-is-drift-phonk/)
- [What is Drift Phonk? (eMastered)](https://emastered.com/blog/what-is-drift-phonk)
- [Como uma crise, o drift e o hip hop de Memphis deram origem ao phonk (The Conversation)](https://theconversation.com/how-a-global-crisis-drift-racing-and-memphis-hip-hop-gave-us-phonk-the-music-of-the-tiktok-generation-224960)
- [Genre deep dive: phonk (Epidemic Sound)](https://www.epidemicsound.com/blog/what-is-phonk-music/)
- [Drift phonk vs phonk (Medium)](https://medium.com/@agpzoe/drift-phonk-vs-regular-phonk-a-comparative-analysis-ccfcfd59fa68)
- [How Memphis rap created phonk (Splice)](https://splice.com/blog/?p=30369)
- [Adaptive music (Wikipedia)](https://en.wikipedia.org/wiki/Adaptive_music)
- [The history of adaptive music in video games (Splice)](https://splice.com/blog/adaptive-music-video-games/)
- [Horizontal resequencing (Oak National Academy)](https://www.thenational.academy/teachers/programmes/music-secondary-ks4-aqa/units/computer-game-music/lessons/horizontal-resequencing)
- [Horizontal composition (Epic Games / Fortnite docs)](https://dev.epicgames.com/documentation/fortnite/horizontal-composition)
- [Web Audio API – Advanced techniques: creating and sequencing audio (MDN)](https://developer.mozilla.org/en-US/docs/Web/API/Web_Audio_API/Advanced_techniques)
- [TinyMusic (GitHub)](https://github.com/steffenGit/TinyMusic)
- [modplayer-js (GitHub)](https://www.github.com/warpdesign/modplayer-js)
- [BassoonTracker (GitHub)](https://github.com/jpnance/bassoontracker)
- [Web Chiptune Player (GitHub)](https://www.github.com/Thysbelon/Web-Chiptune-Player)
