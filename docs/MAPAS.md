# DRIFT KING — Plano de mapas e cenários

**Objetivo:** cada mapa precisa **mudar o jeito de dirigir**, não só as cores.
Os mapas ficam agrupados em **regiões** (cidades, serra, interior e as **montanhas do Japão**), com **trânsito**, **hora do
dia**, **clima** e **eventos vivos** (trem cruzando, ponte subindo, apagão).
Também há ideias fora do comum: pista nova todo dia, pista feita a partir da
sua rota real e um carro de brinquedo num quarto gigante.

Este plano detalha a Fase 2 do [ROADMAP.md](ROADMAP.md) e alimenta a
[carreira](CARREIRA.md) (cada rival tem uma casa).

---

## 1. Regiões e mapas

### 🌆 Região 1 — Porto Brasa (cidade costeira)

A cidade principal da carreira, com trânsito na maioria das pistas.

| Mapa | Cenário | O que muda na direção |
|---|---|---|
| **Orla** | avenida da praia, calçadão de ondas, coqueiros, quiosques, mar ao lado | retas longas com curvas abertas; **trânsito em 2 faixas**; ao amanhecer o sol nasce no mar |
| **Elevado** | via expressa suspensa sobre o centro, prédios colados, rampas de acesso | estreita, muro dos dois lados; **subidas e descidas** nas rampas; fechada aos domingos = sem trânsito |
| **Centro** | quarteirões, semáforos, faixa de pedestre, ônibus | **esquinas de 90°** em série; **semáforos** que o trânsito respeita (você pode furar) |
| **Porto** | containers, guindastes, galpões, navio atracado | curvas muito abertas = drifts longos; **guindaste que se move** e fecha uma faixa |
| **Garagem Espiral** | estacionamento de 6 andares em hélice, pilares, luz fria | **subida em espiral** com drift contínuo, pilares para *clipping*; termina no terraço com a cidade à noite |
| **Cidade Neon** | bairro noturno, letreiros, asfalto molhado com reflexo | a casa do Rei: curvas fechadas e muro perto; **apagão** no meio da corrida (ver 4) |

### ⛰️ Região 2 — Serra

| Mapa | Cenário | O que muda |
|---|---|---|
| **Zigue‑Zague** | estrada de serra com dezenas de grampos, mirante, guard‑rail | grampos de 180° em sequência; **descida** acelera o carro |
| **Serra na Neblina** | a mesma serra à noite com neblina | neblina perto (enxerga ~80 m); os olhos de gato da pista mostram a curva |
| **Túnel e Viaduto** | túneis escuros e um viaduto alto | entrar no túnel muda a luz e o eco do motor; vento lateral no viaduto |

### 🗻 Região 3 — Touge (montanhas do Japão)

*Touge* (峠, "passo de montanha") é o nome das estradas de serra japonesas onde
a cultura do drift nasceu, nos anos 70 e 80. Os mapas abaixo são **originais**,
**inspirados** em estradas reais famosas: o traçado e o clima lembram o lugar,
mas os nomes, as curvas e o cenário são nossos.

| Mapa (nosso) | Inspiração real | Cenário | O que muda na direção |
|---|---|---|---|
| **Monte Kiri** | **Monte Haruna** (Gunma): a montanha que inspirou o "Akina" dos mangás de drift | lago vulcânico no topo, cedros altos, guard‑rail branco, máquinas de bebida iluminadas no estacionamento | descida noturna com **5 grampos seguidos** no meio; **valeta** de concreto na beira das curvas (ver mecânica abaixo) |
| **Iroha Duplo** | **Irohazaka** (Nikko): 2 estradas de mão única com 48 grampos, cada um com uma placa | floresta de outono (folhas vermelhas e amarelas), cachoeira, mirante | **2 pistas**: a de **descida** (mais fechada) e a de **subida**; cada grampo tem uma **placa numerada de 1 a 48** e vale uma medalha |
| **Turnpike** | **Hakone Turnpike**: asfalto liso, curvas rápidas e longas | serra aberta, **vulcão nevado** ao fundo, céu limpo ao amanhecer | o touge **mais rápido**: drifts em alta velocidade, pouca margem; ótimo para Time Attack |
| **Sete Curvas** | **Hakone Nanamagari** ("sete curvas"), apontado como berço do drift | grampos empilhados na encosta, muro de pedra, ponte em curva | sprint curto com **7 grampos em escada** e muito desnível; recorde em segundos |
| **Passo Velho** | **Passo de Usui** (Gunma): estrada antiga, rota desde o século VIII, com curvas numeradas | estrada estreita e antiga, musgo, bambuzal, lanternas de pedra, ponte de arcos | **dezenas de curvas curtas numeradas** (placa "C‑1, C‑2…"); estreito: punir erro, premiar ritmo |

#### Cara de touge japonês (elementos de cenário)
- **Placas amarelas de curva** com setas e **espelhos convexos laranja** nos
  grampos.
- **Guard‑rail branco** e muro de concreto do lado da montanha; **valetas** na
  beira.
- **Máquinas de bebida** brilhando no escuro (ponto de luz barato e muito
  "Japão").
- Cedros e bambus como objetos low‑poly; **lanternas de pedra**; portal de
  madeira na entrada de um templo (só cenário de fundo).
- **Estações:** outono (folhas vermelhas), inverno (neve na beira), verão à
  noite (vaga‑lumes como partículas) e neblina de madrugada.
- **Estacionamento do topo:** encontro noturno de carros. Vira a **tela de
  escolha** da região, com os carros parados e os faróis acesos.

#### Mecânicas próprias do touge
| Mecânica | Como funciona |
|---|---|
| **Descida × subida** | a mesma serra nos dois sentidos: na **descida** o peso acelera e os freios sofrem; na **subida** o motor importa mais |
| **Batalha de touge** (gato e rato) | 2 carros: o **líder** sai na frente e o **perseguidor** tenta grudar. O perseguidor vence se **ultrapassar** ou se terminar a menos de 1 s; o líder vence se **abrir 3 s**. Depois os dois trocam de posição |
| **Valeta** | a roda de dentro na valeta "segura" a curva: mais velocidade no grampo, mas a carroceria trepida e o combo de drift não sobe ali (é técnica, não estilo) |
| **Medalhas de grampo** | cada grampo tem meta de ângulo e velocidade; 48 medalhas no Iroha Duplo |
| **Só faróis** | à noite, a pista fica quase sem luz: os faróis e os olhos de gato mostram o caminho, e os faróis do rival aparecem no retrovisor (aviso no celular) |
| **Placa de curva no HUD** | o número da próxima curva e a seta aparecem no celular, como um navegador de rali |

#### Técnico
- Usa o `y` (altura) por ponto da Mp3: **descidas fortes** e grampos em
  "escada" (pontos de controle bem próximos e com desnível).
- Grampo de 180° com 30–40 de raio exige o reamostrador mais fino nas curvas
  (mais pontos onde a curvatura é alta).
- **Iroha Duplo** = 2 `TrackDef` sprint (`loop = false`) que compartilham o
  cenário.
- **Valeta**: nova `surface` na borda interna, com aderência lateral maior e
  vibração.
- Paleta noturna com névoa azulada e pontos de luz (máquinas e postes) para
  ficar bonito sem muitos polígonos.

### 🏜️ Região 4 — Interior

| Mapa | Cenário | O que muda |
|---|---|---|
| **Canavial** | estrada de terra entre canaviais, poeira | terra = pouca aderência e **poeira** no lugar de fumaça |
| **Pátio de Trem** | estação de cargas, trilhos, passagem de nível | **trem cruza a pista** em horários fixos: passar antes ou esperar |
| **Aeroporto Abandonado** | pista de pouso enorme, hangares, cones | área aberta para **gymkhana** e zonas de drift de alta velocidade |
| **Deserto** | canyon, dunas | pista larga, fora dela é areia (escorrega, mas não zera o combo) |
| **Lago Congelado** | lago de gelo, pinheiros, neve | aderência mínima: drift fácil, difícil controlar |

### ✨ Região 5 — Fora do comum

| Mapa | Ideia | Por que é legal |
|---|---|---|
| **Quarto Gigante** | o carro vira **brinquedo** num quarto: tapete, livros como rampas, lápis como guard‑rail, pista de papelão | mesma física e mesmo carro, só a escala do cenário muda; muito diferente e barato de fazer |
| **Grade Neon** | mundo abstrato estilo synthwave: chão em grade, pista de linhas de luz, sol listrado | quase sem objetos = **o mapa mais rápido** no M5Stick, perfeito para Time Attack |
| **Pista do Dia** | pista **gerada por sorteio** a partir da data | todo mundo recebe a mesma pista no mesmo dia, com recorde diário |
| **Sua Rua** | importar uma rota **GPX** (Strava, Google etc.) pelo celular e virar pista | correr de drift na sua própria rua ou no caminho do trabalho |
| **Festival** | estacionamento de evento de drift: arquibancada, tendas, fumaça colorida | público que **vibra** (som e flash) quando o combo é alto |

---

### Como ficaram o Interior e os touges (Parte 13, v1.0)

Nove mapas novos, cada um com o seu tema de céu e luz, objetos próprios e a
sua faixa no celular:

| Mapa | Como é | Detalhe |
|---|---|---|
| **Canavial** | estrada de terra entre paredes de cana, à tarde | a pista inteira é terra (pouca aderência, poeira) |
| **Pátio de Trem** | pátio de manobras ao anoitecer, vagões e contêineres | 9 postes de luz e um **trem** que cruza a pista (evento vivo) |
| **Aeroporto** | pista larga (46 px) entre hangares, cones de gincana | o mapa mais largo: drifts longos em alta |
| **Deserto** | cânion com rochas e cactos, retas até o horizonte | a **areia** fora da pista desliza mas não corta o combo (e freia menos) |
| **Lago Congelado** | um oval de gelo à noite, cercado de pinheiros | **gelo**: metade da aderência; drifts lentos e longos |
| **Iroha Duplo** | descida de outono com bordos vermelhos e amarelos | 7 grampos com medalha e placa |
| **Turnpike** | serra aberta ao amanhecer, curvas rápidas e longas | o touge mais rápido, com relevo |
| **Sete Curvas** | sete grampos seguidos, floresta de cedros | Sprint A→B (chegada em 68% da volta), 7 grampos com medalha |
| **Passo Velho** | estrada estreita (20 px) de bambu e lanternas ao anoitecer | as lanternas acendem à noite; a pista mais estreita do jogo |

Objetos novos (sprites e caixas de colisão): cana, hangar, rocha (mesa),
cacto, pinheiro, bordo (vermelho e amarelo), bambu, lanterna e vagão. O
`TrackDef` ganhou `grip` (aderência em %, o gelo usa 50) e `sandOff` (a areia
do Deserto). No simulador, o piloto automático termina os nove, faz combos em
todos, e o mais pesado (Iroha Duplo) custa 1,37× o Pôr do Sol para desenhar.
As pistas foram desenhadas com um polígono de cantos arredondados e um teste
de que nenhum trecho encosta em outro (`check` do construtor de pistas).

## 2. Trânsito

### Como funciona
- **Carros civis** de 5 tipos: hatch, sedã, van, ônibus e caminhão. São malhas
  simples do mesmo padrão do [CARROS.md](CARROS.md), com 30 a 80 triângulos.
- Cada carro segue uma **faixa** (posição ao longo da pista + deslocamento
  lateral) a 30–70 km/h, troca de faixa às vezes (com pisca) e respeita os
  semáforos do Centro.
- **Só existem perto do jogador:** até 8 carros num raio de ~250 unidades.
  Quando um fica para trás, ele reaparece lá na frente. Custo baixo, sem
  física completa.
- **Densidade pela hora:** madrugada vazia, hora do rush cheia.
- **Determinístico:** o trânsito usa uma semente por partida, então o fantasma e
  o replay continuam válidos.

### Pontuação no trânsito
| Ação | Efeito |
|---|---|
| **Raspão** (passar de lado a < 1,5 m de um carro) | +bônus e +0,5 no multiplicador |
| **Costura** (3 raspões no mesmo combo) | bônus grande e aviso no celular |
| **Encostar** num carro | perde metade do combo |
| **Bater** | zera o combo e roda |
| **Furar o semáforo** em drift | bônus de risco |

### Modos com trânsito
- **Hora do Rush:** drift attack com trânsito pesado; o placar valoriza os
  raspões.
- **Sprint A→B:** de um ponto a outro da cidade (sem voltas), corrida contra
  rivais no meio do trânsito.
- **Fuga do Ônibus:** chegar antes do ônibus no ponto final, por atalhos.
- **Os adversários da IA** também desviam do trânsito (mudam o deslocamento
  lateral), e às vezes batem, o que abre chance de ultrapassar.

### Como ficou (Parte 12, v0.13)
- `traffic.cpp`: 8 carros civis (caixas com lanternas e pisca) nos mapas que
  têm faixas (`TrackDef::lanes`: Orla, Porto, Pôr do Sol e Centro). Eles seguem
  o carro da frente, dão seta e trocam de faixa, param no vermelho e reaparecem
  entre 160 px atrás e 1.100 px à frente. A semente muda por partida, mas a
  mesma partida se repete igual.
- **Raspão:** passar de lado a até 7 px de um carro em drift dá +250 × mult e
  +0,5 no multiplicador; o 3º raspão do combo é a **COSTURA** (+1.500 × mult).
  Encostar (acima de 12 px/s) corta os pontos do combo pela metade; bater
  (acima de 60) zera o combo e roda o carro.
- **Hora do Rush** é um Drift Attack com trânsito; **Sprint A→B** é uma
  corrida do ponto A ao ponto B do Centro, com o atalho no meio do quarteirão.
  A IA e o piloto automático desviam e freiam atrás do trânsito.

---

## 3. Hora do dia e clima

| Opção | Efeito visual | Efeito na direção |
|---|---|---|
| Manhã / Tarde / Pôr do Sol / Noite | cor do céu, posição do sol, névoa, cor da luz no carro | à noite, **faróis** iluminam o asfalto à frente e postes fazem poças de luz |
| **Chuva** | gotas riscando a tela, asfalto com reflexo, spray atrás das rodas | aderência −25%, drift mais longo |
| **Neblina** | névoa muito perto | menos visão |
| **Neve** | flocos, chão branco | aderência baixa |
| **Hora real** | o celular envia a hora local ao conectar | jogar à noite = mapa à noite |

O trânsito, a densidade e o público seguem a hora escolhida.

---

## 4. Eventos vivos nos mapas

Coisas que acontecem durante a corrida e obrigam a reagir:

| Evento | Mapa | O que acontece |
|---|---|---|
| **Trem** | Centro (Pátio de Trem depois) | cancela desce e o trem passa; dá para cruzar no último segundo (bônus) |
| **Ponte levadiça** | Porto | a ponte sobe; o caminho alternativo é mais longo |
| **Guindaste** | Porto | container pendurado fecha uma faixa por alguns segundos |
| **Apagão** | Cidade Neon | as luzes da cidade apagam; só os faróis iluminam |
| **Chuva chegando** | qualquer | começa seco e vai molhando volta a volta |
| **Atalhos** | Centro, Interior | bifurcações: o atalho é mais curto e mais estreito |
| **Público** | Festival | barulho e flash no M5Stick quando o combo passa de ×5 |

**Como ficou (Parte 12):** cada mapa guarda os eventos como dados
(`LiveDef`: tipo, ponto da volta em ‰, período e início, em segundos), e um
relógio único, zerado na largada, toca tudo junto com os semáforos.

- **Trem** (Centro, a cada 34 s): a cancela desce por 3 s, o trem passa por 6 s
  e a cancela sobe. Quem cruza enquanto ela desce ganha **+1.000 × mult** ("NO
  ÚLTIMO SEGUNDO!"); com a cancela fechada o carro para.
- **Ponte levadiça** (Porto, a cada 40 s): sobe, fica no alto 10 s e desce. Dá
  para esperar ou pegar o **desvio** pela beira do cais, que é mais longo.
- **Guindaste** (Porto, a cada 22 s): baixa um contêiner numa das faixas
  (alternando o lado) por 6 s; o trânsito e a IA trocam de faixa.
- **Apagão** (Cidade Neon, a cada 90 s): as luzes piscam e apagam por 11 s;
  sobram os faróis e a neblina escura.

---

## 5. Como fazer (técnico)

### Formato do mapa (`TrackDef`)

Extensão do que existe hoje: pontos de controle Catmull‑Rom.

```cpp
struct TrackPoint { int16_t x, z, y; uint8_t width, bank, surface; };
struct Prop       { uint16_t seg; int8_t side, off; uint8_t kind, scale; };

struct TrackDef {
  const char* name; uint8_t region;
  const TrackPoint* pts; uint8_t npts;
  bool loop;                         // false = sprint A→B
  const Prop* props; uint16_t nprops;
  Theme theme;                       // céu, névoa, chão, luzes, cores dos objetos
  uint8_t lanes;                     // faixas para o trânsito (0 = sem)
  const Branch* branches;            // atalhos
  const LiveEvent* events;           // trem, ponte, guindaste, apagão
};
```

- **Altura (y)** por ponto: subidas, rampas, garagem espiral. A câmera e a
  física usam a inclinação.
- **Largura e superfície** por ponto: estreitar na serra, terra no canavial.
- **Objetos do cenário** (props) são caixas e cilindros low‑poly com 1 a 3 faces
  visíveis: prédio, coqueiro, container, pinheiro, poste, livro e lápis gigantes.
- **Prédios distantes** são só fachadas (1 quadrilátero com faixas de janelas).
- **Viaduto/cruzamento:** o desenho por profundidade precisa separar "embaixo" e
  "em cima". Na primeira versão, evitar que uma pista passe sobre ela mesma.
- **Túnel:** teto e paredes como polígonos escuros + luz e som abafados.

### Orçamento de desempenho no M5Stick
- Até **40 objetos visíveis** + 8 carros de trânsito + 6 carros de corrida.
- **Nível de detalhe (LOD)** para objetos e trânsito; tudo além da névoa é
  ignorado.
- O mapa fica na flash como `const`. Os mapas que vêm do celular (GPX, editor)
  ficam no LittleFS.
- Medir no simulador cada mapa no pior trecho e ajustar a distância da névoa por
  mapa.

### Pista do Dia e Sua Rua
- **Pista do Dia:** gerador com semente = data. Sorteia pontos num círculo
  deformado e corrige curvas fechadas demais e trechos que se cruzam (já existe
  o teste de distância mínima no simulador). O tema também é sorteado.
- **Sua Rua:** o celular lê um arquivo **GPX**, simplifica a rota (algoritmo de
  Douglas‑Peucker) para até 26–60 pontos, ajusta a escala, fecha o circuito ou
  vira sprint, e envia como JSON ao M5Stick. Tudo no navegador: o M5Stick não
  tem internet.

---

## 6. Ligação com a carreira

| Região | Rivais (CARREIRA.md) |
|---|---|
| Porto Brasa | #10 Duda (Orla), #8 Barbosa (Porto), #6 Theo (Centro), #1 O Rei (Cidade Neon) |
| Serra | #7 Iara (Zigue‑Zague) |
| Touge | #4 Kenji (Monte Kiri, batalha de touge na descida); Iroha Duplo, Turnpike, Sete Curvas e Passo Velho liberados ao vencer o Kenji |
| Interior | #5 Nina (Deserto), #3 Tom (Porto, Pátio e Aeroporto), #2 Rex (Lago Congelado) — na Parte 13 as ligas desses rivais correm nos mapas do Interior e nos touges novos |
| Fora do comum | #9 Mika (Festival); Pista do Dia e Sua Rua no pós‑jogo |

Vencer o rival de uma região libera o mapa seguinte dela. O Quarto Gigante e a
Grade Neon são bônus por estrelas.

---

## 7. Etapas

| # | Etapa | Pronto quando |
|---|---|---|
| Mp1 | `TrackDef` + `Theme` com os dados de hoje; escolher o mapa pelo celular | o Pôr do Sol sai idêntico pelo novo formato |
| Mp2 | Objetos de cenário + 3 temas novos (**Orla**, **Porto**, **Grade Neon**) | 3 mapas jogáveis e medidos no simulador |
| Mp3 | Altura e largura por ponto: **Zigue‑Zague**, **Garagem Espiral** | subir e descer com a física da inclinação |
| Mp3b | **Touge:** Monte Kiri + batalha de touge (gato e rato) + valeta | descer o Monte Kiri à noite contra a IA |
| Mp4 | **Trânsito** + raspões + modo Hora do Rush | Orla com trânsito sem cair o FPS — feito na Parte 12 (1,10× o Pôr do Sol no simulador) |
| Mp5 | Hora do dia, faróis à noite, chuva e neblina | mesma pista em 4 horários |
| Mp6 | Centro com semáforos + Sprint A→B + atalhos | feito na Parte 12, com o Elevado e a Cidade Neon |
| Mp7 | Eventos vivos: trem, ponte, guindaste, apagão | feito na Parte 12: ninguém fica dentro de via fechada no simulador |
| Mp8 | **Quarto Gigante** e Festival | Festival feito na Parte 11 (gincana no estacionamento, arquibancadas, tendas, fumaça colorida, torcida que vibra num combo ×4). **Quarto Gigante feito na Parte 15:** carro de brinquedo no tapete, muro de lápis, rampas de livros, blocos e caneca; janela, pôsteres, cama, escrivaninha e estante ao fundo |
| Mp9 | **Pista do Dia** (gerador com semente) | **Feito (Parte 15):** o celular manda a data; o aparelho gera o traçado (gen.cpp), o cenário, zonas e clipping points; os 365 dias de 2027 passam no teste de pista válida; recordes do dia zeram quando a data muda |
| Mp10 | **Sua Rua** (GPX) + editor de pista no navegador | **Feito (Parte 15):** GPX ou desenho com o dedo no celular, simplificado para até 36 pontos; o aparelho escala para uma volta de ~4,8 km de jogo, suaviza e recusa rotas que se cruzam ou ficam estreitas; salvo na memória |

## Fontes (touge)

- [Monte Haruna / "Akina" e as estradas de touge (Samurai Car Japan)](https://samuraicarjapanjdm.jp/mount-akina-drifting-initial-d-touge-guide/)
- [Irohazaka Winding Road (japan-guide)](https://japan-guide.com/e/e3816.html)
- [Iroha‑zaka Road (MLIT, governo do Japão)](https://www.mlit.go.jp/tagengo-db/en/R2-00023.html)
- [Nikko's Irohazaka Sightseeing Road (Japan Travel)](https://www.japan.travel/en/japans-local-treasures/nikkos-irohazaka-sightseeing-road)
- [Usui Pass (Wikipedia)](https://en.wikipedia.com/wiki/Usui_Pass)
- [Best Japanese roads to drive or drift (DMARGE)](https://www.dmarge.com/?p=75080)
- [Hakone Turnpike (Detour)](https://detour-roadtrips.com/home/detour-61-hakone-turnpike-japan)
- [Touge driving (The Apex)](https://apex.custodian.club/touge-driving/)
- [Japan mountain passes (Japan Royal Service)](https://japanroyalservice.com/blog/japan-luxury-driving-tours-mountain-passes)

**Ordem sugerida:** Mp1 → Mp2 → Mp4. Com 3 mapas novos e o trânsito na Orla, o
jogo já ganha outra cara.
