# DRIFT KING — Plano de melhorias de mecânica de jogo

Este documento trata de **como o jogo se joga**: física, pontuação,
risco × recompensa, duelos e desafios. Mapas, modos e carreira ficam no
[ROADMAP.md](ROADMAP.md). Aqui está o que faz cada um deles ser divertido.

A base é uma pesquisa de jogos de corrida e drift e das regras de drift de
verdade. A ideia é aproveitar **padrões de design** do gênero, não copiar
nenhum jogo: cada mecânica abaixo é adaptada ao nosso caso (tela de 240×135,
controle no celular, ESP32‑S3).

---

## 1. O que a pesquisa mostrou

| Referência | Mecânica | O que aproveitamos |
|---|---|---|
| **VDrift** (open source) | regras explícitas: o drift começa com ângulo > 0,2 rad e velocidade > 10 m/s e termina com ângulo < 0,1 rad; pontuação base = **distância percorrida de lado**, com bônus no fim por comprimento, velocidade máxima e ângulo máximo; sair da pista ou rodar perde o drift | histerese de início e fim (já temos algo parecido); trocar "tempo de lado" por **distância de lado**; **bônus de fechamento** mostrados no fim |
| **FR Legends** (análises da comunidade) | o ângulo que pontua mais é o **ângulo útil**, não o máximo; velocidade constante vale mais que pico | curva de ângulo com **faixa ideal** (25–50°) em vez de "quanto mais ângulo, melhor" |
| **Gran Turismo 7 – Drift Trial** | pontos por ângulo e velocidade, com **desconto por fugir da linha ideal** | linha ideal por pista e pontuação de **linha** |
| **Formula Drift / Drift Masters** (regulamentos) | juízes dão nota de **Linha, Ângulo e Estilo**. Linha = pontos de *clipping* internos e zonas externas. Estilo = iniciação, fluidez e comprometimento. No tandem, o perseguidor ganha por **proximidade** e por imitar o líder; empate gera "One More Time". Em 2026 a categoria passou a medir proximidade, ângulo e velocidade comparativos por telemetria | **nota de juiz automática** (Linha/Ângulo/Estilo) no modo competição; **clipping points e zonas**; tandem com **proximidade medida** e desempate |
| **Forza Horizon** (cadeia de habilidades, zonas de drift) | a cadeia junta manobras variadas; o multiplicador sobe e **zera se você demora**; para garantir os pontos é preciso **parar sem bater**; bater perde tudo; zonas de drift com estrelas, que falham se você sai da área | multiplicador por **variedade** e com **decaimento**; risco de perder o combo; **zonas de drift com 3 estrelas** |
| **Absolute Drift** (top‑down, minimalista) | mundo aberto com **missões** (donuts em volta de objetos, passar entre dois objetos, ficar perto de postes, saltos, coletáveis), modo *Driftkhana*, e depois **replay e carro fantasma** | **desafios por mapa** (gymkhana), **fantasma** e replay; dirigir bem é a recompensa, sem vidas |
| **Mario Kart** (mini‑turbo) | derrapar **carrega um impulso** que é liberado ao sair da curva | no modo corrida, drift **enche o nitro**: drift passa a ser estratégia, não só pontuação |
| **Tokyo Xtreme Racer** (batalha de SP) | duelo contra um rival em que uma **barra de "moral"** cai para quem fica atrás | ideia de **duelo com barra**: nossa versão é a "Batalha de Pressão" (seção 6.3) |
| **Pure** (Black Rock, artigo de design de IA) | evitar o *rubber band* de velocidade (IA rápida ou lenta demais de forma visível); equilibrar com **comportamento** | equilibrar a IA mudando **erros e agressividade**, não a física |
| **GameAIPro** – arquitetura de IA de corrida | a IA segue de perto a **linha de corrida ideal** e tem camadas de comportamento (seguir linha, ultrapassar, evitar) | arquitetura da nossa IA em camadas |
| Física de pneus (Beckman, tutoriais) | a força lateral cresce com o ângulo de deriva até um **pico** e depois cai; curvas com pico muito agudo deixam o carro arisco; o drift aparece quando a **traseira perde aderência** antes da frente | trocar a aderência "liga/desliga" por uma **curva de pneu** e separar **eixo dianteiro e traseiro** |

---

## 2. Diagnóstico do jogo hoje

O que existe (`DriftKing/game.cpp`):

- **Aderência binária**: lateral 9/s com grip normal, 1,6/s em drift e 0,9/s
  no freio de mão. A transição é um **degrau**, não uma curva: o carro "estala"
  para dentro e para fora do drift.
- **Um eixo só**: o carro é um ponto com direção. Não existe frente × traseira,
  então não há sobre‑esterço natural, transferência de peso, *lift‑off* nem
  *power over* de verdade.
- **Acelerador e freio binários** no celular: não dá para dosar o acelerador,
  que é **a** ferramenta principal de quem controla um drift.
- **Pontuação** = velocidade × ângulo × multiplicador, acumulada no tempo. O
  ângulo maior sempre vale mais (até rodar), e o multiplicador só depende de
  tempo contínuo.
- **Risco**: perder o combo saindo da pista, batendo ou rodando. Isso é bom e
  deve ficar.
- **Sem linha**: a pontuação não liga para onde você passa na curva.
- **Feedback**: banner de texto, bipes e vibração simples.

---

## 3. Pilares de design

1. **Fácil de começar, difícil de dominar.** Puxar o freio de mão e fazer o
   primeiro drift no 1º minuto; transições, linha e tandem para quem joga há
   semanas.
2. **Risco × recompensa sempre visível.** O combo pendente é dinheiro na mesa:
   quanto mais tempo você segura, mais vale, e mais dói perder.
3. **Legível numa tela de 1,14".** Uma informação forte por vez: combo, ângulo
   (cor), aviso de manobra. O resto vai para o celular.
4. **O celular é o volante e o painel.** Sem force feedback: o tato vem da
   **vibração** e do **som**; os detalhes (notas, estatísticas) aparecem na tela
   do celular.
5. **Mesma física para todos.** Jogador e IA usam o mesmo carro e o mesmo
   `Input`, então a IA não trapaceia.

---

## 4. Física e sensação de direção

### F1 — Modelo de dois eixos com curva de pneu (prioridade máxima)

Trocar o "ponto com grip" por um **modelo de bicicleta** simplificado:

- estado: posição, velocidade (mundo), direção, **velocidade angular (yaw rate)**;
- em cada eixo calcula o ângulo de deriva:
  `α_frente = atan2(v_lat + ω·a, |v_long|) − esterço`,
  `α_tras = atan2(v_lat − ω·b, |v_long|)`;
- força lateral de cada eixo por uma **curva de pneu**: sobe linear até o pico
  (~8°) e cai suavemente até ~70% (sem pico agudo, para não ficar arisco);
- a força lateral dos dois eixos gera **torque de guinada** → o carro gira
  sozinho quando a traseira escorrega (sobre‑esterço) e **contra‑esterçar**
  funciona de verdade.

Parâmetros iniciais (unidades do jogo; o carro tem 16 px):

| Parâmetro | Valor | Efeito |
|---|---|---|
| entre‑eixos (a + b) | 10 px, CG 55% atrás | estabilidade |
| pico da curva | 8° (0,14 rad) | ponto de perder aderência |
| queda depois do pico | até 70% em 30° | drift controlável |
| aderência traseira / dianteira | 0,92 | tendência a sobre‑esterçar |
| inércia de guinada | ajustar no simulador | resposta do giro |

Pronto quando: o simulador mostra que (a) sem freio de mão, entrar rápido com
esterço total ainda gera drift; (b) segurar o drift exige contra‑esterço; (c)
soltar tudo endireita o carro em < 1 s.

### F2 — Transferência de peso

Carga em cada eixo = estática ± `k · aceleração_longitudinal`:

- **acelerar** joga peso para trás → a frente perde aderência (sai de frente
  se exagerar);
- **frear ou tirar o pé** joga peso para a frente → a traseira fica leve
  (*lift‑off oversteer*), dá para **iniciar drift com freio** (*brake drift*);
- esterçar para um lado e depois para o outro faz o **pêndulo** (*feint* ou
  *Scandinavian flick*). Isso surge sozinho com F1 + F2.

### F3 — Acelerador analógico e patinagem da traseira

- No celular, o pedal ACELERA vira **analógico**: a altura do dedo no botão
  (embaixo = 30%, em cima = 100%), com indicador de nível.
- Com muito acelerador e pouca velocidade, a traseira **patina**: a aderência
  traseira cai proporcional ao excesso de torque (*power over*). Dosar o
  acelerador passa a ser o jeito de **segurar o ângulo**.
- Opcional: dois toques rápidos no acelerador = **"embreagem"** (*clutch kick*),
  um tranco que tira a traseira por 0,3 s.

### F4 — Técnicas de iniciação reconhecidas

O jogo detecta **como** o drift começou e dá bônus de estilo:

| Iniciação | Detecção |
|---|---|
| Freio de mão | freio de mão nos 0,3 s antes do início |
| Power over | acelerador > 80% e traseira patinando |
| Pêndulo (*feint*) | esterço com sinal trocado e ângulo cruzando zero em < 0,6 s |
| Freio (*brake drift*) | freio ou tirada de pé com esterço |
| Embreagem | gatilho F3 |

### F5 — Assistências com troca de pontos

| Assistência | Efeito | Pontos |
|---|---|---|
| Contra‑esterço automático | corrige até 40% do ângulo | ×0,6 |
| Estabilidade | limita o ângulo a 55° | ×0,8 |
| Acelerador automático | segura o ângulo dosando o acelerador | ×0,7 |
| Nenhuma (Pro) | — | ×1,0 |

Iniciante joga com todas ligadas e vai desligando para ganhar mais.

### F6 — Rodou, salvou

- Ângulo > 90° com velocidade = **rodou** (perde o combo, como hoje).
- Passou de 70° e voltou abaixo de 30° sem rodar = **"SALVOU!"** (+bônus de
  estilo e +0,5 no multiplicador). É a jogada de quem domina.

### F7 — Superfícies

| Superfície | Aderência | Outros |
|---|---|---|
| Asfalto | 1,0 | — |
| Zebra | 0,9 | vibração forte no celular, som de "trrr" |
| Grama | 0,6 | freia e **zera o combo** (como hoje) |
| Terra (Deserto) | 0,7 | poeira, **não zera** o combo |
| Molhado (Cidade Neon) | 0,8 | spray atrás do carro |
| Gelo | 0,45 | — |

### F8 — Câmera que conversa com a física

- O campo de visão abre um pouco com a velocidade.
- No drift, a câmera **puxa para fora da curva** para mostrar o ângulo.
- Tremor curto em batidas e na zebra.
- Hoje a câmera já segue a direção do movimento, o que deixa o drift visível.

---

## 5. Pontuação e risco × recompensa

### P1 — Nova fórmula de pontos

Por passo de física, durante o drift:

```
pontos += distância_de_lado × f_ângulo(θ) × f_velocidade(v) × multiplicador
```

- `f_ângulo`: 0 abaixo de 10°, sobe até **1,0 entre 25° e 50°** (faixa ideal),
  cai para 0,6 em 70°. É a ideia do **ângulo útil**, não do máximo.
- `f_velocidade`: 0,5 a 50 km/h até 1,3 a 150 km/h.
- Usar **distância** (como no VDrift) em vez de tempo premia drifts rápidos e
  longos, e não ficar parado de lado.

No HUD, o ângulo ganha **cor** (cinza fora da faixa, verde na faixa ideal,
laranja/vermelho no limite).

### P2 — Fechamento com bônus

Ao somar o combo, mostrar a conta (no M5Stick, rapidinho; no celular, completa):

```
DRIFT        2.340
Comprimento  +420   (metros de lado)
Ângulo máx.  +180   (52°)
Velocidade   +150   (138 km/h)
Transições   +300   (3×)
─────────────────
× 3,5      = 11.865
```

### P3 — Multiplicador por variedade, com decaimento

Hoje o multiplicador sobe só com tempo. A proposta:

| Ação | Multiplicador |
|---|---|
| Cada 2 s de drift contínuo | +0,5 |
| **Transição** (trocar o lado do drift sem endireitar) | +0,5 |
| **Rente ao muro** (passar a menos de 4 px do muro de lado) | +0,5 |
| **Clipping point** acertado (P4) | +0,5 |
| **Salvou!** (F6) | +0,5 |
| Limite | ×5 (×8 em zona de drift) |

- Sem drift por 1,2 s, o combo é somado (como hoje).
- **Decaimento**: entre 0,6 s e 1,2 s sem drift, o multiplicador cai 0,5/s.
  Emendar drifts rápido mantém o multiplicador alto.

### P4 — Linha: clipping points e zonas externas

Cada pista ganha marcadores, como nas competições reais:

- **Clipping point interno** (cone ou poste na parte de dentro): passar com a
  **frente** a menos de X px dele, de lado → bônus.
- **Zona externa** (faixa pintada por fora): passar com a **traseira** dentro
  dela → bônus.
- Os marcadores aparecem em 3D na pista e no minimapa. Errar não tira pontos no
  modo livre, só deixa de ganhar.

### P5 — Nota de juiz (modo competição)

Em eventos de competição, cada passada recebe uma nota de 0 a 100,
calculada pela telemetria:

| Critério | Peso | Como medir |
|---|---|---|
| **Linha** | 35 | % de clipping points e zonas acertados, distância média deles |
| **Ângulo** | 30 | ângulo médio na faixa ideal e constância (desvio padrão baixo) |
| **Estilo** | 35 | iniciação (F4), fluidez (transições sem endireitar, sem correções bruscas de esterço) e comprometimento (velocidade na entrada, proximidade do muro) |

Isso dá um jeito de jogar diferente do "Drift Attack": não basta acumular
pontos, tem que fazer a curva **bonita**.

### P6 — Feedback de cada manobra

| Evento | M5Stick | Celular |
|---|---|---|
| Transição | "TRANSIÇÃO +0,5" | vibração dupla curta |
| Rente ao muro | "RENTE!" | vibração forte |
| Clipping | "CLIP!" + cone pisca | vibração curta |
| Salvou | "SALVOU!" | padrão longo‑curto |
| Combo somado | fechamento P2 | tela de fechamento + som |
| Perdeu o combo | tela pisca vermelho | vibração longa |

Vibração **contínua fraca** proporcional ao ângulo (Android), para "sentir" o
drift sem olhar a tela.

---

## 6. Drift com adversários

### 6.1 Nitro carregado por drift (modo Corrida)

- Drift enche a barra de **nitro** (proporcional aos pontos do drift).
- Botão **NITRO** no celular: +25% de potência por até 3 s.
- Assim, na corrida contra a IA, drift **compensa**: é mais lento na curva, mas
  rende velocidade na reta. Quem faz drift ruim (muito ângulo) perde.

### 6.2 Tandem (Batalha de Drift)

Duas baterias: na 1ª o jogador lidera, na 2ª persegue (ou o contrário).

- **Líder**: ganha por linha, ângulo e estilo (P5) e por **abrir distância**
  sem errar.
- **Perseguidor**: ganha por **proximidade** (distância ao líder, medida a cada
  quadro), por **imitar o ângulo** (diferença de ângulo) e por acertar as mesmas
  zonas.
- Penalidades: bater no outro, rodar, sair da pista, ficar muito longe.
- **Empate** (diferença < 5%) → "**MAIS UMA!**", repete as duas baterias.
- HUD: barra de proximidade e "fantasma" do ângulo do líder.

### 6.3 Batalha de Pressão (duelo de estrada)

Um formato de duelo um contra um nas pistas abertas (Serra, Cidade):

- Cada piloto tem uma **barra de pressão** (100%).
- Quem está **atrás** perde pressão por segundo, mais rápido quanto mais longe
  estiver. Quem está na frente **e** fazendo drift drena mais.
- Batida, grama ou rodada tiram um pedaço grande.
- A barra de alguém chega a zero, ou o rival abre 400 px → fim do duelo.
- É o "chefe de liga" natural da carreira.

### 6.4 IA dos adversários

Arquitetura em camadas, com a mesma física do jogador:

1. **Linha de corrida** pré‑calculada por pista (deslocamento lateral e
   velocidade alvo por ponto, a partir da curvatura).
2. **Controlador**: mira um ponto à frente na linha (*pure pursuit*), PID de
   velocidade.
3. **Controlador de drift** (para tandem e eventos de drift): ângulo alvo por
   curva, entra com freio de mão ou pêndulo, segura dosando o acelerador
   (precisa de F1–F3).
4. **Tráfego**: desvio para ultrapassar, evitar batida lateral, defender a
   linha.
5. **Personalidade**: velocidade, agressividade, ângulo preferido, chance de
   errar (passar do ponto de freada, alargar a curva).
6. **Equilíbrio sem trapaça visível**: em vez de deixar a IA mais rápida ou mais
   lenta que a física, mexer na **chance de erro** e na **agressividade** de
   acordo com a distância para o jogador.

---

## 7. Desafios, fantasma e progressão

### 7.1 Desafios por mapa (gymkhana)

Cada mapa ganha de 6 a 10 desafios de 3 estrelas:

| Desafio | Objetivo |
|---|---|
| Zona de drift | pontos num trecho marcado; sair da faixa falha |
| Donut | N voltas de drift em volta de um poste |
| Slalom | drift alternando lados entre cones |
| Portão | passar de lado entre dois objetos |
| Rente | ficar perto do muro por X metros |
| Tandem com fantasma | seguir o fantasma de um piloto da IA |
| Sem tocar | completar a volta sem grama nem muro |

### 7.2 Fantasma e replay

- **Fantasma** do seu melhor drift ou volta por mapa (posição e direção a cada
  50 ms ≈ 2 KB por volta; cabe no LittleFS).
- **Replay** dos últimos 10 s depois de um combo grande, com câmera lateral.

### 7.3 Maestria do carro

- Pontos de estilo viram **XP do carro**.
- Cada nível libera uma vantagem pequena: ângulo de esterço maior, mais
  potência, multiplicador inicial ×1,5, nitro maior, pintura.
- Dá motivo para repetir pistas e liga com a carreira do ROADMAP.

---

## 8. Ordem de implementação

| # | Entrega | Inclui | Impacto | Esforço |
|---|---|---|---|---|
| M1 | **Física nova** | F1 + F2 + F6, ajuste no simulador com o bot | ★★★ | médio |
| M2 | **Controle analógico** | F3 (pedal analógico no celular) + vibração contínua P6 | ★★★ | baixo |
| M3 | **Pontuação 2.0** | P1 + P2 + P3 + cor do ângulo no HUD | ★★★ | baixo |
| M4 | **Assistências** | F5 + menu de dificuldade no celular | ★★ | baixo |
| M5 | **Linha** | P4 (clipping/zonas) nos dados da pista + desenho 3D | ★★ | médio |
| M6 | **Iniciação e superfícies** | F4 + F7 + F8 | ★★ | médio |
| M7 | **Desafios e fantasma** | 7.1 + 7.2 | ★★★ | médio |
| M8 | **IA e nitro** | 6.4 (camadas 1, 2, 4, 5) + 6.1 + modo Corrida | ★★★ | alto |
| M9 | **Tandem e juiz** | 6.4 (camada 3) + 6.2 + P5 | ★★★ | alto |
| M10 | **Pressão e maestria** | 6.3 + 7.3 | ★★ | médio |

M1 vem primeiro porque quase tudo depende dele: contra‑esterço, transições,
IA de drift e tandem só ficam bons com dois eixos e transferência de peso.

**Como ficaram M6 e M9 (Parte 11, v0.12):**

- **M6:** o carro guarda o que o piloto fez antes do drift. Tirar o pé e pisar
  de novo em menos de 0,45 s acima de 40 km/h é um **clutch kick**: por 0,3 s a
  traseira perde 70% da aderência e ganha um empurrão de giro. Ao começar um
  drift, ele é classificado como embreagem, pêndulo (troca de lado do volante
  em até 0,6 s), freio (freou em até 0,4 s) ou power over (acelerador no fundo
  abaixo de 120 km/h); essas iniciações valem +0,5 no multiplicador e um aviso
  na tela, e no tandem somam até 16 pontos no Estilo. A **terra** é um trecho do
  mapa (`TrackDef::dirtFrom/dirtTo`, em % da volta; hoje no Zigue‑Zague): 80% da
  aderência, um pouco mais de arrasto, poeira no lugar de fumaça, e o combo
  continua valendo. A **neve** é o clima 3: aderência de 55%, céu e chão claros,
  neve nas zebras e flocos caindo.
- **M9:** em `duel.cpp`. **Tandem:** duas baterias de 1 volta; o rival lidera a
  primeira. O juiz mede de cada carro a Linha (tempo derrapando nas curvas), o
  Ângulo (médio, ideal 38° e penalidade acima de 55°) e o Estilo (transições,
  velocidade, iniciações, menos 15 por saída da pista ou rodada). Nota =
  40% Linha + 35% Ângulo + 25% Estilo. O perseguidor vale 45% juiz + 40%
  proximidade (110 px ou menos, medida nas curvas) + 15% de ângulo igual ao do
  líder, e perde Estilo por batida. Diferença menor que 4 pontos dá **MAIS UMA**
  (mais duas baterias). **Touge:** o perseguidor ganha a diferença em segundos
  na linha de chegada; ultrapassar e segurar a frente por 1,5 s encerra a
  bateria com 5 s para quem passou, e abrir 900 px também. A IA perseguidora
  segura uma distância que diminui com a habilidade (22 px a mais de 50 px) e
  freia se chegar perto demais.

**Trânsito (Parte 12, v0.13):** o raspão entra como mais uma manobra de
risco: passar a até 7 px de um carro civil em drift vale +250 × mult e +0,5 no
multiplicador, e 3 no mesmo combo fazem a **costura** (+1.500 × mult).
Encostar corta os pontos do combo pela metade, e bater zera. Furar o sinal
vermelho do Centro em drift vale +600 × mult, e cruzar a cancela do trem no
último segundo, +1.000 × mult. O detalhamento do combo no celular mostra os
raspões.

**Como ficou M10 (Parte 13, v1.0):** a **Batalha de Pressão** é um duelo de
2 baterias (líder e perseguidor trocam). Cada carro tem uma barra de 100%. Quem
fica atrás (por mais de um comprimento de segmento) perde `1 + distância/50` %
por segundo, ×1,5 se o da frente estiver em drift. Uma batida (velocidade cai
mais de 25 de uma vez) tira 12%, entrar na grama 10% e rodar 15%. Ficar mais
de 400 px atrás zera a barra. A bateria acaba quando uma barra zera ou na
chegada. O resultado é a soma das barras que sobraram, e uma diferença menor
que 5 pede **MAIS UMA!** O celular mostra as duas barras e a tensão sobe com a
sua. A **maestria** dá XP a cada carro (pontos de estilo / 100) em 5 níveis
(0, 60, 160, 320 e 560 XP): nível 2 esterça 4% mais, nível 3 tem 3% mais
potência (sem mudar a classe), nível 4 começa o combo em ×1,5 e nível 5 tem um
nitro que dura 30% a mais. A garagem do celular mostra o nível, as estrelas,
o XP e o próximo bônus. O save da carreira passou para a versão 2 (400 bytes),
e um save da versão 1 é convertido quando carrega.

### Como testar cada entrega

O simulador (`./sim/run.sh`) ganha testes de mecânica:

- **M1**: um script de entradas (entrar a 150 km/h, esterço total, contra‑esterço)
  precisa gerar drift de 25–50° e recuperar sem rodar; sem contra‑esterço, rodar.
- **M3**: pontuar o mesmo drift a 30° e a 70°: o de 30° precisa valer mais por
  metro.
- **M8/M9**: a IA completa 10 voltas sem rodar, em 3 níveis, com diferença de
  tempo entre níveis de 3–8%.
- Gráficos de ângulo, velocidade e multiplicador por tempo, salvos junto das
  capturas, para ajustar os números.

---

## Fontes

- VDrift — [Drift scoring](https://raw.githubusercontent.com/VDrift/vdrift/master/docs/Drift_scoring.md)
- FR Legends — [análise do sistema de pontuação (comunidade)](https://loganhayes2.github.io/frlegnds)
- Gran Turismo 7 — [Drift Trial (manual)](https://gran-turismo.com/us/gt7/manual/worldcircuit/06)
- Formula Drift — [Judging Regulations 2024](https://www.formulad.com/storage/rulebooks/April2024/2024%20Formula%20Drift%20Judging%20Regulations_V1.2.pdf), [Judging Regulations 2026](https://www.formulad.com/storage/rulebooks/April2026/2026%20Formula%20Drift%20Judging%20Regulations%20V1.21.pdf), [mudanças de 2026 (RACER)](https://racer.com/2026/04/08/formula-drift-announces-major-competition-format-changes-in-partnership-with-race-data-labs), [regras explicadas (GTPlanet)](https://www.gtplanet.net/forum/threads/formula-d-d1-rules-explained-for-gt6-drift-comps-drift-olr.306688/)
- Drift Masters — [regras de julgamento 2024](https://dm.gp/media/pkmbve3r/dm2024-judging-rules.pdf)
- Forza Horizon — [Drift Zones (Forza Wiki)](https://forza.fandom.com/wiki/Drift_Zone), [Skill Chains (GameRant)](https://gamerant.com/forza-horizon-5-get-skill-points-how-car-mastery-perks/), [risco e recompensa (GamesRadar)](https://gamesradar.com/forza-horizon-3-skill-points-reward-you-for-dangerous-driving)
- Absolute Drift — [GOG](https://gog.com/game/absolute_drift), [MobyGames](https://www.mobygames.com/game/76365), [análise de usuário (GameSpot)](https://gamespot.com/absolute-drift/user-reviews/2200-12833572/), [discussão sobre multiplicador (Steam)](https://steamcommunity.com/app/320140/discussions/0/535152276584627954)
- Mario Kart — [Mini‑Turbo (Super Mario Wiki)](https://www.mariowiki.com/Mini_Turbo)
- Tokyo Xtreme Racer — [página na Steam](https://store.steampowered.com/app/2634950)
- IA de corrida — [Pure: IA avançada de corrida (Game Developer)](https://gamedeveloper.com/design/the-pure-advantage-advanced-racing-game-ai), [GameAIPro cap. 38](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter38_An_Architecture_Overview_for_AI_in_Racing_Games.pdf), [rubber banding como requisito (Game Developer)](https://gamedeveloper.com/design/rubber-banding-as-a-design-requirement)
- Física de pneus — [The Physics of Racing, parte 10 (Beckman)](https://gamedev.net/tutorials/programming/math-and-physics/the-physics-of-racing-part-10-grip-angle-r1619), [Car Physics for Games](https://rsms.me/etc/car-physics/), [Workshop de força lateral (GDSim)](https://lupine-vidya.itch.io/gdsim/devlog/677587/workshop-iii-rays-go-round-lateral-force-mirror)
