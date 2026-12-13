# DRIFT KING — Plano de melhorias

Este plano é para ir fazendo aos poucos. Cada etapa é pequena o bastante para
virar um commit ou PR, pode ser testada no simulador do PC (`./sim/run.sh`) e
deixa o jogo jogável no fim.

As melhorias de **mecânica** (física de dois eixos, acelerador analógico,
pontuação 2.0, linha, juiz, tandem, nitro, desafios) estão detalhadas em
[MECANICAS.md](MECANICAS.md). O **modo carreira** (Lista dos Reis: vencer o
rival dá o carro dele) está em [CARREIRA.md](CARREIRA.md), e a **modelagem dos
carros** (11 carros originais no mesmo padrão low‑poly) em [CARROS.md](CARROS.md).

## Onde estamos

| Feito | Detalhe |
|---|---|
| Jogo em 3D | câmera de perseguição que segue a direção do movimento (o carro aparece de lado no drift), céu ao entardecer com sol, montanhas e cidade em parallax, grama listrada (sensação de velocidade), zebras, muro de pneus, postes, marcas de pneu, fumaça, sombra, neblina de distância |
| Renderizador 3D próprio | `render3d.cpp`: câmera, recorte no plano próximo, preenchimento de polígonos, neblina, carro low‑poly com rodas que esterçam |
| Física de drift | 2D (vista de cima) a 120 Hz; o 3D só desenha |
| Modo atual | "Drift Attack": 3 voltas somando pontos de drift, recorde salvo |
| Controle | página no celular via Wi‑Fi do M5Stick (WebSocket) |
| Tela de loading 3D | carro em destaque, cidade neon, asfalto molhado |

**Antes de tudo:** medir o FPS real no M5StickS3 (segure o botão B) e anotar
aqui. Se ficar abaixo de ~25 FPS, a etapa 1.4 (desempenho) sobe para a frente.

---

## Fase 1 — Fundação (pré‑requisito de mapas, modos e adversários)

Hoje o jogo tem 1 carro, 1 pista e 1 modo embutidos no código. Antes de crescer
é preciso deixar isso orientado a dados.

| # | Tarefa | Pronto quando |
|---|---|---|
| 1.1 | **Pista como dado** (`TrackDef`): pontos de controle, largura, voltas, tema (cores do céu/grama/muro, neblina), objetos de cenário, posição de largada | a pista atual vira `TRACKS[0]` e nada muda visualmente |
| 1.2 | **Vários carros na física** (`std::array<Car, 6>`), cada um com `CarSpec` (potência, aderência, esterço, facilidade de drift, cor) | jogador + 1 carro parado na pista, colisão carro‑carro simples (círculos com impulso) |
| 1.3 | **Modos como máquina de estados** (`ModeDef`: regras de início, pontuação, fim e HUD) | Drift Attack reescrito como um modo |
| 1.4 | **Desempenho**: `pushSprite` com DMA e dois buffers (desenha um enquanto o outro vai para a tela), limite de 30–40 FPS estável, LOD (carro distante com malha simples, segmentos distantes sem zebra) | FPS estável com 6 carros na tela |
| 1.5 | **Menus no celular**: o celular vira o "menu" (escolher modo, mapa, carro), o M5Stick mostra a prévia em 3D | escolher modo e mapa sem tocar no M5Stick |
| 1.6 | **Salvamento** em `Preferences`/LittleFS: recorde por mapa e por modo, progresso de carreira, créditos, carros comprados | desligar e ligar mantém tudo |

## Fase 2 — Mapas

Cada mapa tem um tema visual e um jeito diferente de dirigir. Todos usam o
mesmo renderizador, só mudam dados e cores.

> **Plano detalhado em [MAPAS.md](MAPAS.md):** regiões (Porto Brasa, Serra,
> Touge japonês, Interior, Fora do comum), **trânsito** com raspões, hora do dia e clima,
> eventos vivos (trem, ponte, apagão), Quarto Gigante, Pista do Dia e Sua Rua (GPX).

| Mapa | Tema | Jogabilidade |
|---|---|---|
| **Pôr do Sol** (atual) | circuito ao entardecer | equilibrado, para aprender |
| **Serra** (touge) | montanha, guard‑rail, precipício, pinheiros | estreito, curvas em S encadeadas, **subidas e descidas** (o 3D já aceita altura; a física usa a inclinação para acelerar/frear) |
| **Cidade Neon** | noite, prédios ao lado da pista, letreiros, asfalto molhado com reflexo | esquinas de 90°, muro perto: pune erro |
| **Porto** | containers, guindastes, galpões | grandes curvas abertas para drift longo e multiplicador alto |
| **Deserto** | canyon, terra, dunas | pista larga, fora da pista é terra (escorrega mas não zera o combo) |
| **Gelo** | neve caindo, pinheiros brancos | aderência baixa: drift fácil, difícil de controlar |
| **Gymkhana** | estacionamento aberto com cones | sem voltas: **zonas de drift**, **pontos de clipping** (passar perto de um cone/muro no ápice dá bônus) e portões |

Recursos de pista que entram junto:
- **Zonas de drift** com multiplicador extra e **pontos de clipping** (bônus por
  passar rente ao ápice/muro de lado).
- **Objetos de cenário** por tema (árvores, prédios, cones, containers),
  desenhados como caixas ou sprites com LOD.
- **Editor de pista no navegador** (celular ou PC): desenha os pontos de
  controle, testa a sobreposição e envia o JSON para o M5Stick, que salva no
  LittleFS. Mapas da comunidade sem recompilar.

## Fase 3 — Modos de jogo

| Modo | Como funciona |
|---|---|
| **Drift Solo / Treino livre** | sem tempo e sem voltas, pontuação contínua, reset rápido para a curva anterior (botão no celular), **fantasma** do seu melhor drift, painel de estatísticas (ângulo médio, maior combo) |
| **Drift Attack** (atual) | 3 voltas, maior pontuação |
| **Time Attack** | menor tempo de volta; drift não pontua, só o tempo |
| **Corrida** | contra 3–5 adversários da IA; posição, voltas, linha de chegada |
| **Batalha de Drift (tandem)** | você e um rival em dupla: na 1ª bateria você lidera, na 2ª persegue. Pontos por ângulo, linha e **proximidade** do líder; quem bate ou fica longe perde |
| **Modo Carreira** | campeonato em ligas, ver Fase 5 |
| **2 jogadores** (futuro) | dois celulares, dois carros: no mesmo M5Stick (câmera de cima ou tela dividida) ou **dois M5Sticks ligados por ESP‑NOW**, cada um com sua câmera |

## Fase 4 — Adversários (IA)

Os adversários usam a mesma física do jogador e recebem `Input` como se fossem
um controle, então não trapaceiam.

1. **Linha de corrida pré‑calculada** por mapa: para cada ponto da pista, um
   deslocamento lateral ideal (por dentro no ápice, por fora na entrada/saída)
   e a velocidade alvo pela curvatura.
2. **Piloto da IA** (evolução do `autopilot` atual): mira em um ponto à frente
   na linha, freia antes de curvas fechadas e, no modo drift, puxa o freio de
   mão e contra‑esterça para manter um ângulo alvo.
3. **Personalidade** por rival: velocidade, agressividade, ângulo de drift
   preferido, taxa de erro (às vezes erra a tangência), reação.
4. **Tráfego**: detectar carro à frente e desviar da linha para ultrapassar,
   evitar colisão lateral, defender posição.
5. **Equilíbrio**: "elástico" leve (quem está muito atrás ganha um pouco de
   aderência), ajustável por dificuldade.
6. **Tandem**: o perseguidor mira um ponto atrás e por dentro do líder, copiando
   o ângulo dele.
7. **Desenho**: o mesmo carro 3D com outras cores; HUD com posição (1º/5º),
   nome do rival acima do carro próximo e setas no minimapa.

## Fase 5 — Carreira

- **Ligas**: Novato → Amador → Pro → Lenda. Cada liga tem 4–6 eventos
  espalhados pelos mapas e modos (corrida, drift attack, tandem, gymkhana) e um
  **chefe** no final: um rival com nome, carro próprio e tandem decisivo.
- **Objetivos com estrelas** (bronze/prata/ouro) por evento; estrelas destravam
  a próxima liga.
- **Créditos** ganhos nos eventos para comprar carros, peças e pinturas.
- **Rivais recorrentes** com personalidade (o agressivo, o técnico, o
  showman), que reaparecem e ficam mais fortes.
- **Progresso salvo** no M5Stick; o celular mostra o mapa da carreira.

## Fase 6 — Carros, tuning e garagem

- 4–6 carros (cupê leve, sedã turbo, muscle car, kei car, carro de time attack),
  cada um com outra malha (mesmo sistema de seções do carro atual) e `CarSpec`.
- Peças: motor, turbo, pneus, suspensão (rolagem), **ângulo de esterço** (mais
  ângulo = drift mais fácil), diferencial.
- **Garagem 3D**: a cena da tela de loading vira o showroom (girar o carro,
  trocar cor e vinil pelo celular).

## Fase 7 — Som e sensação

- **Som de motor contínuo** sintetizado no alto‑falante (onda com frequência
  pelo RPM, troca de marcha), cantada de pneu proporcional ao ângulo,
  estouro de escape ao soltar o acelerador.
- Tremor de câmera em batidas, faíscas no muro, poeira na terra, neve no gelo.
- Vibração no celular com intensidade pelo ângulo do drift.
- Replay dos últimos 10 s depois de um combo grande, com câmeras de TV.

> **Gráficos:** plano detalhado em [GRAFICOS.md](GRAFICOS.md) (medir no
> aparelho, DMA, pontilhado, luzes à noite, partículas, câmeras, HUD).

## Fase 8 — Controle no celular e infraestrutura

> **Plano detalhado em [CONTROLE.md](CONTROLE.md):** acelerador analógico,
> layouts, vibração com padrões, HUD com mini‑mapa, **papel de parede animado**
> e visual **oldschool** (CRT, VHS, synthwave, fliperama, TOP 10 com iniciais),
> além de melhorias gerais (foto do jogo, backup, OTA, tutorial).

- Acelerador **analógico** (deslizar o dedo no pedal), layout configurável
  (canhoto, tamanho dos botões), sensibilidade do volante.
- Telas no celular: menus, carreira, garagem, ranking, estatísticas.
- **Atualização OTA** pela página web (enviar o `.bin` pelo celular).
- **CI no GitHub Actions**: compilar o firmware e rodar o simulador
  (`./sim/run.sh`) a cada push; publicar as capturas.

---

## Ordem sugerida das próximas entregas

| Entrega | Conteúdo | Resultado jogável |
|---|---|---|
| 1 | medir FPS + 1.4 (DMA/LOD) + 1.1 (pista como dado) | mesmo jogo, mais fluido, pronto para novos mapas |
| 2 | 1.3 + 1.5 + **Drift Solo** com fantasma | escolher modo pelo celular |
| 3 | **mapa Serra** + **mapa Cidade Neon** + recorde por mapa | 3 mapas |
| 4 | 1.2 + IA básica + **Corrida** contra 3 rivais | primeira corrida com adversários |
| 5 | IA de drift + **Batalha tandem** | duelo de drift contra a IA |
| 6 | **Carreira v1** (2 ligas, créditos, estrelas) + 1.6 | progressão |
| 7 | mapas Porto, Deserto, Gelo, Gymkhana + zonas de drift/clipping | 7 mapas |
| 8 | carros, peças, garagem 3D | personalização |
| 9 | som de motor, replay, polish | acabamento |
| 10 | 2 jogadores (ESP‑NOW), editor de pista, OTA | extras |

## Riscos e limites conhecidos

- **FPS no aparelho ainda não medido.** No PC o quadro 3D leva ~0,13 ms; no
  ESP32‑S3 a estimativa é de 5–10 ms de desenho mais ~13 ms para enviar a tela.
  Muitos carros e objetos exigem LOD.
- **RAM**: ~200 KB livres hoje. Pistas maiores e replays devem ir para a PSRAM
  (o StickS3 tem) ou LittleFS.
- **Painter's algorithm**: com muitos objetos perto um do outro podem aparecer
  erros de ordem de desenho. Se incomodar, a saída é ordenar por objeto e dividir
  polígonos grandes.
- **Inclinação no iPhone**: o giroscópio no navegador exige HTTPS, que o
  M5Stick não serve bem. O volante por toque continua sendo o padrão.
