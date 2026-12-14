<p align="center">
  <img src="docs/banner.png" alt="DRIFT KING — drift 3D no M5StickS3 com controle pelo celular" width="100%">
</p>

<p align="center">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5StickS3-ff6a0a?style=for-the-badge">
  <img alt="Arduino" src="https://img.shields.io/badge/Arduino-core%203.x-00b4ff?style=for-the-badge&logo=arduino&logoColor=white">
  <img alt="3D por software" src="https://img.shields.io/badge/3D-por%20software-ff2aa8?style=for-the-badge">
  <a href="../../actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/raphntc/driftking-m5stick-s3/ci.yml?style=for-the-badge&label=CI"></a>
  <img alt="Licença MIT" src="https://img.shields.io/badge/licen%C3%A7a-MIT-3ee55e?style=for-the-badge">
</p>

<p align="center">
  <b>Jogo de drift em 3D que roda inteiro dentro de um M5StickS3.</b><br>
  O próprio M5Stick cria uma rede Wi‑Fi e vira o servidor do controle:
  conecte o celular, abra a página e pilote. Sem internet, sem app.
</p>

<p align="center">
  <img src="docs/loading.gif" alt="Tela de carregamento 3D" width="480">
</p>

---

## Índice

- [Destaques](#destaques)
- [Do que você precisa](#do-que-você-precisa)
- [Instalação](#instalação)
- [Como jogar](#como-jogar)
- [Como funciona](#como-funciona)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Desenvolvimento e simulador](#desenvolvimento-e-simulador)
- [Roadmap](#roadmap)
- [Solução de problemas](#solução-de-problemas)
- [Licença](#licença)

## Destaques

- 🏎️ **Corrida em 3D** na telinha de 240×135, com câmera atrás do carro que
  segue a direção do movimento. No drift, o carro aparece de lado na sua frente.
- 🔧 **Motor 3D próprio, por software**: recorte, preenchimento de polígonos,
  neblina e um carro low‑poly com rodas que esterçam. Não usa GPU nem
  biblioteca 3D.
- 💨 **Física de drift 2.0** a 120 Hz: inércia de giro, curva de pneu que solta a
  traseira, acelerador que controla o ângulo, freio de mão, contra‑esterço e
  três níveis de ajuda. Combos com multiplicador até **x5**, fumaça das duas
  rodas traseiras que engrossa com o ângulo, sobe e se espalha (e ganha a cor
  do vinil no combo ×5), poeira na grama, marcas que somem e faíscas no muro.
- 📱 **Controle virtual no celular** pelo Wi‑Fi do M5Stick: volante (toque ou
  inclinação), acelerador, freio, freio de mão, placar ao vivo e vibração.
  O celular também é o **menu**: modo, mapa, carro, recordes e ajustes.
  Layouts Clássico, **Canhoto**, **Arcade** (◀ ▶) e **Uma mão**; **gamepad**
  Bluetooth (gatilhos analógicos) e **backup da carreira** num arquivo.
- 🕹️ **Visual oldschool**: fundo animado no controle (Estrada Infinita, Grade
  Synthwave, **Fita VHS**, **Fliperama**, **Painel anos 90** ou **LCD de
  bolso**) que acelera com o carro, filtro CRT, fonte pixel própria, céu
  pontilhado no M5Stick e filtro de linhas opcional.
- 🎵 **Trilha original e reativa**: sequenciador próprio no celular (Web Audio,
  sem arquivos de áudio) com "Garagem 2AM" nos menus e uma faixa por mapa na
  corrida ("Horizonte Roxo", os phonks "Orla Proibida" e "Contêiner 808", os
  eurobeats do touge "Descida de Kiri" e "Valeta Turbo" e o synthwave "Neon na
  Chuva"). A
  música segue o combo: abafada andando reto, abre no drift, ganha camadas
  até o ×5, sobe 2 tons na última volta e "para a fita" quando você perde o
  drift. Dá para usar **sua trilha** (um arquivo do celular) com o mesmo filtro.
  O M5Stick toca chiptune no modo atração e vinhetas na largada, na volta mais
  rápida, no recorde, na vitória e na derrota de um duelo, e cada rival tem um
  tema curto na tela de desafio (o do Rei é a fanfarra **"Coroa"**, que toca
  de novo quando você o vence). Cada região tem as suas faixas no celular:
  phonk brasileiro no Interior, phonk industrial no Pátio e no Aeroporto,
  synthwave gelada no Lago e eurobeat nos touges. No duelo, o celular soma uma **camada de
  tensão** (zumbido grave e coração) que cresce quando os carros se colam.
- 🗺️ **23 mapas cheios de curva** (16 a 28 por volta, com S, grampos e
  chicanes): Pôr do Sol, **Orla** (praia, coqueiros, quiosques e prédios),
  **Porto** (contêineres, guindastes e navio), **Grade Neon** (synthwave com
  grade no chão) e três com **subidas e descidas**: **Zigue‑Zague** (serra com
  grampos em cascata), **Monte Kiri** (touge estreito à noite, com valeta e
  medalhas de grampo) e **Garagem Espiral** (rampas em hélice). E o
  **Festival**: gincana num estacionamento, com arquibancadas cheias, tendas e
  fumaça colorida; a torcida pula e dispara flashes num combo ×4. O Zigue‑Zague
  tem um **trecho de terra** que escorrega mais. Céu com nuvens, estrelas e
  silhuetas que acompanham a curva. Na cidade: o **Centro** (quarteirões com
  esquinas de 90°, semáforos e um atalho pelo meio do quarteirão), o
  **Elevado** (via expressa que passa por cima de si mesma) e a **Cidade
  Neon** (avenidas apertadas à noite). No **Interior**: o **Canavial** (estrada
  de terra entre a cana), o **Pátio de Trem** (vagões, contêineres e um trem
  que cruza a pista), o **Aeroporto** (pista larga entre hangares), o
  **Deserto** (cânion com cactos; a areia desliza mas não corta o combo) e o
  **Lago Congelado** (gelo com metade da aderência). E mais quatro touges:
  **Iroha Duplo** (outono, 7 grampos com medalha), **Turnpike** (curvas
  rápidas ao amanhecer), **Sete Curvas** (sete grampos, do ponto A ao B) e
  **Passo Velho** (estreito, entre bambus e lanternas). O **Quarto Gigante**
  (carrinho no tapete, muro de lápis e rampas de livros), a **Pista do Dia**
  (um traçado novo gerado a cada data) e **Sua Rua** (um GPX ou um desenho
  com o dedo vira pista).
- 🚕 **Cidade viva**: **trânsito** com seta, freio e sinal vermelho; raspar
  num carro em drift dá bônus, e 3 raspões fazem a **costura**. **Eventos
  vivos**: o trem fecha a cancela no Centro (passe no último segundo), a ponte
  levadiça sobe no Porto (espere ou pegue o desvio), o guindaste baixa um
  contêiner numa faixa e a Cidade Neon sofre um **apagão**.
- 🌧️ **Hora do dia e clima**: dia, tarde ou noite, seco, chuva (menos aderência,
  spray e asfalto molhado com reflexo), neblina ou **neve** (chão branco, flocos
  e aderência pela metade). À noite, faróis iluminam o
  asfalto, postes fazem poças de luz e as lâmpadas brilham.
- 🎥 **Câmeras**: atrás (o campo de visão abre com a velocidade e a câmera
  balança para fora no drift), para‑choque e de cima, e um botão para **olhar
  para trás**. No fim da corrida, o **REPLAY** passa o seu melhor drift com
  câmeras de TV (beira da pista com zoom, helicóptero, câmera baixa) e o
  **modo foto** congela a cena para girar a câmera em volta do carro e salvar
  um PNG no celular.
- 🔊 **Som do motor**: sintetizado no alto‑falante do M5Stick e/ou no celular,
  com a nota pelo giro, troca de marcha, pneu cantando no drift e estouros do
  escapamento ao tirar o pé. O botão 📻 troca de **rádio** (Touge FM, Phonk
  808, Neon Wave, Fita K7, Rádio Garagem) com chiado entre as estações.
- ✨ **HUD animado**: cortina nas trocas de cena, contagem com "soco", combo
  que sobe do carro e multiplicador que pisca ao subir.
- 🎯 **Linha de drift**: **zonas de drift** com 3 estrelas (portais na pista e
  no minimapa) e **pontos de clipping** (cones) que valem +0,5 no multiplicador.
- 🚗 **Garagem com 12 carros** originais, inspirados nos clássicos do drift
  (hatch dos anos 80, cupês dos anos 90, sedã de luxo, GT quadradão, rotativo,
  muscle car e esportivo moderno largo), cada um com **classe D a S** e um
  jeito de dirigir: potência, velocidade, aderência, esterço e facilidade de
  drift. Todos saem do mesmo gerador low‑poly, com alargadores, faróis
  **escamoteáveis** que levantam à noite, faróis redondos, aerofólio GT ou em
  arco, kit aerodinâmico e cambagem. No celular, a tela **GARAGEM** mostra os
  atributos e troca a pintura (carroceria, vinil e 6 padrões).
- 🎯 **Modos**: **Drift**, nos mapas só de curvas (Orla, Grade Neon,
  Garagem Espiral, Monte Kiri e Festival), em que **ganha quem fizer mais
  pontos**; **Corrida**, nos mapas com retas (Pôr do Sol, Porto Brasa,
  Zigue‑Zague e Monte Kiri), em que **ganha quem chegar primeiro**; **Tandem**,
  duas baterias contra um rival trocando de líder e perseguidor, com um juiz que
  dá nota de linha, ângulo e estilo (e proximidade para quem persegue); e
  **Touge**, gato e rato na descida do Monte Kiri, em que o perseguidor ganha a
  diferença e quem ultrapassa leva vantagem; **Pressão**, duas baterias com
  uma barra que cai para quem fica para trás (zerou, perdeu); **Hora do Rush**, Drift
  Attack no meio do trânsito; e **Sprint A→B**, do ponto A ao ponto B do
  Centro, com atalho.
- 🦶 **Iniciações**: clutch kick (tire e pise de novo no acelerador), pêndulo,
  freio de mão, freio e power over; as técnicas valem bônus no multiplicador.
- 🚦 **Rivais no Drift**: de 1 a 5 carros que também derrapam e pontuam pela
  mesma conta que você (o nível decide o quanto eles emendam os drifts), com
  **colisão** entre os carros (batida forte quebra o combo). Rodas giram (as de trás patinam no drift), a carroceria mergulha na freada,
  acende a **luz de freio** e a sombra se alonga com o sol da tarde.
- 🏁 **Corrida contra a IA**: 3 a 5 rivais de classe parecida com a do seu
  carro, em 3 níveis (fácil, normal, difícil). A IA segue uma **linha de
  corrida** calculada para cada mapa, freia antes das curvas, abre por fora
  para **ultrapassar**, desvia de quem está ao lado e às vezes **erra** (freia
  tarde ou abre demais). Quem está na frente erra um pouco mais, e quem está
  atrás alivia um pouco: dá para ganhar e dá para perder. **Nitro** carregado
  pelo drift (segure o botão NITRO no celular: +30% de força por até 3 s).
- 👑 **Carreira: a Lista dos Reis**: dez rivais, cada um com carro, mapa e
  provocação. Corra os eventos da liga para juntar REP e créditos, desafie o
  rival numa batalha de 3 rodadas (corrida, drift e desempate) e, vencendo,
  **o carro dele é seu**. Na garagem da carreira dá para comprar peças (motor,
  turbo, pneus, suspensão, esterço e diferencial) que sobem o índice do carro
  até o limite da classe, e trocar a pintura. Os **dez rivais** estão prontos,
  do #10 Duda até **O Rei**: cada um com sua liga de 4 eventos, sua batalha
  (corrida, drift, tandem, touge, contrarrelógio e pressão) e os **feitos** que
  ele pede antes de aceitar o desafio (nota de juiz 70, 5 clips seguidos,
  vencer com nitro, drift de 300 m, 3 vitórias com carro classe A…). O Rei
  pede todos os rivais vencidos e 30 estrelas. Cada carro ganha **maestria**
  (5 níveis) conforme você pontua com ele. O progresso fica salvo no M5Stick.
  Depois da coroa: **revanches** (o rival no melhor dele) que dão a versão
  **Lenda** do carro dele, e a **Nova Coroa+**, a lista de novo com a
  garagem e rivais mais fortes.
- ⏱️ **Painel do carro no celular**: conta‑giros com a marcha, ângulo do drift
  e mini‑mapa com você e os rivais.
- 👻 **Drift sozinho com fantasma**: o melhor percurso do mapa corre junto com
  você (salvo no M5Stick) e cada mapa tem um desafio de 3 estrelas.
- 🔳 **QR codes na tela** para entrar no Wi‑Fi e abrir o controle sem digitar nada.
- 🌆 **Tela de carregamento 3D**: carro em destaque, cidade neon, asfalto
  molhado com reflexo e ronco de motor.
- 🏆 **TOP 10 com iniciais** estilo fliperama, por mapa e modo, salvo no
  M5Stick. Sem ninguém jogando, ele roda o **modo atração**: título,
  demonstração, TOP 10 e "como jogar".
- 🧪 **Simulador no PC** que roda o jogo sem o hardware, para testes e capturas de tela.

<p align="center">
  <img src="docs/screens.png" alt="Telas do jogo: título com QR code, largada, drift, HUD e fim de corrida" width="720">
</p>

<p align="center">
  <img src="docs/mapas.png" alt="Os 4 mapas: Por do Sol, Orla, Porto e Grade Neon" width="720">
  <img src="docs/tracados.png" alt="Traçado dos 4 mapas" width="900">
  <img src="docs/montanhas.png" alt="Zigue-Zague, Monte Kiri e Garagem Espiral; noite, chuva, neblina e as câmeras de cima e de para-choque" width="900">
  <img src="docs/garagem.png" alt="Os 12 carros da garagem com classe e pintura, e o Trem de Drift com 6 carros na pista" width="900">
</p>

<p align="center">
  <img src="docs/controle.png" alt="Controle virtual no celular" width="600">
  <img src="docs/controle_menu.png" alt="Menu no celular" width="600">
</p>

## Do que você precisa

| | |
|---|---|
| **Hardware** | M5StickS3 (ESP32‑S3, 8 MB de flash) e um cabo USB‑C |
| **Celular** | qualquer smartphone com navegador (Android ou iPhone) |
| **Software** | Arduino IDE 2.x, PlatformIO ou arduino-cli |
| **Bibliotecas** | M5Unified ≥ 0.2.8 (traz o M5GFX) e WebSockets (Markus Sattler) |

## Instalação

### Arduino IDE

1. Instale a placa **esp32 by Espressif** (versão 3.x) no Gerenciador de Placas.
2. Instale as bibliotecas **M5Unified** e **WebSockets** (de Markus Sattler).
3. Abra `DriftKing/DriftKing.ino`.
4. Placa **M5StampS3** (mesmo ESP32‑S3 do StickS3), com:
   - *USB CDC On Boot*: **Enabled**
   - *Flash Size*: **8MB**
   - *Partition Scheme*: **8M with spiffs (3MB APP/1.5MB SPIFFS)**
5. Faça o upload.

### PlatformIO

```sh
pio run -t upload
```

### arduino-cli

```sh
arduino-cli compile -u -p /dev/ttyACM0 \
  --fqbn "esp32:esp32:m5stack_stamp_s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB" DriftKing
```

> A senha do Wi‑Fi fica em `AP_PASS`, no arquivo `DriftKing/app.cpp`
> (mínimo de 8 caracteres). O padrão é `drift1234`.

## Como jogar

1. **Ligue o M5Stick.** Depois da tela de carregamento (o botão A pula), aparece
   um **QR code do Wi‑Fi** `DriftKing-XXXX`. Aponte a câmera do celular e conecte.
2. Com o celular na rede, o QR code passa a ser o do endereço
   **http://192.168.4.1**. Muitos celulares abrem a página sozinhos.
3. Gire o celular na horizontal e toque em **START**.
4. Faça **3 voltas** somando o máximo de pontos de drift.

### Controles no celular

| Área | Função |
|---|---|
| Volante (lado esquerdo) | arraste para os lados para virar; solte para centralizar |
| **ACELERA** | acelerador **analógico**: quanto mais alto o dedo no pedal, mais pé (o nível aparece no botão) |
| **FREIO** | freio analógico; parado, dá ré |
| **FREIO DE MÃO** | trava a traseira e inicia o drift |
| **CÂM** (canto do volante) | troca a câmera: atrás, para‑choque, de cima |
| **◀◀ TRÁS** (canto do volante) | olha para trás enquanto você segura |
| TOQUE / INCLINAR | troca para direção por inclinação (giroscópio), quando o navegador permite |
| Painel do carro (no volante) | conta‑giros com a marcha, barra do ângulo do drift e mini‑mapa com você (amarelo) e os rivais (vermelho); dá para esconder nos ajustes |
| MENU | início: jogar rápido, **carreira** (Lista dos Reis, liga e garagem com peças), modos (modo → mapa → carro, com **hora** e **clima**), **garagem** (carro, atributos e pintura), recordes (TOP 10) e ajustes. Abre sozinho na tela inicial; depois de um recorde, pede as **3 iniciais** |
| ⚙ | ajustes: sensibilidade, curva, zona morta e volta ao centro do volante; ângulo máximo e "zerar" do inclinar; pedais analógicos ou liga/desliga; **ajudas** (Iniciante, Normal, Pro), **física** (2.0 ou clássica) e **câmera**, salvas no M5Stick; fundo animado, filtro CRT, fonte pixel, volume da música, música e filtro de linhas no M5Stick; diagnóstico (ping, pacotes, sensores) |
| ⛶ | tela cheia |
| logo DRIFT KING | abre o painel de desempenho do M5Stick (FPS e tempo de cada etapa) |
| START / REINICIAR | começa ou recomeça a corrida |

Ao somar um combo, o celular mostra a **conta completa** (pontos do drift,
bônus de comprimento, ângulo, velocidade e transições, multiplicador). Ele vibra
(Android) ao fechar um combo, ao bater, ao perder o drift e a
cada volta. Placar, combo, velocidade, volta e o **ping** aparecem no topo do
controle. Os ajustes ficam salvos no celular. O controle envia os comandos
60 vezes por segundo e tenta manter a tela acesa durante o jogo.

### Botões do M5Stick

| Botão | Clique | Segurar |
|---|---|---|
| **A** (frente) | começa a corrida / pula o loading | volta à tela inicial |
| **B** (lateral) | liga/desliga o som | mostra o desempenho (FPS e ms por etapa) |

### Pontuação

- Andar de lado acima de ~50 km/h gera pontos por **distância percorrida de
  lado × fator do ângulo × fator da velocidade × multiplicador**.
- O ângulo que vale mais é o **útil**, entre **25° e 50°** (verde no HUD).
  Abaixo de 10° não pontua (cinza); acima de 50° vale menos (laranja e
  vermelho).
- O multiplicador sobe **+0,5** a cada 2 s de drift, a cada **transição** (trocar
  o lado sem endireitar), ao passar **rente ao muro** e ao **salvar** um carro
  que quase rodou. O limite é **x5**.
- Fique 1,2 s sem derrapar e o combo é **somado** com bônus. Entre 0,6 s e 1,2 s
  sem drift, o multiplicador começa a cair, então emende os drifts.
- Sair da pista, bater no muro ou rodar (ângulo acima de ~80°) **perde o combo**
  que ainda não foi somado.
- As ajudas trocam pontos por facilidade: **Pro ×1,0** (nenhuma), **Normal
  ×0,8** (contra‑esterço automático leve e limite de ângulo) e **Iniciante
  ×0,6** (contra‑esterço forte).

- **Zona de drift** (portal amarelo na pista, traço amarelo no minimapa):
  conta os pontos feitos entre os portais. Sair da pista, rodar ou ficar 1,2 s
  sem drift dentro dela **falha a zona**. Cada estrela dá +0,5 no multiplicador.
- **Ponto de clipping** (cone com bandeira na parte de dentro da curva): passe
  com a **frente** do carro perto dele, de lado, para ganhar +0,5. A bandeira
  fica verde até a próxima volta.
- **Modo Drift** (3 voltas, mapas só de curvas): ganha quem fizer mais pontos.
  Na escolha do carro, **RIVAIS** vai de **Sozinho** a 5.
  - **Sozinho**: o fantasma azul é o seu melhor percurso no mapa. No fim, 0 a 3
    estrelas pelos pontos; as estrelas aparecem na lista de mapas.
  - **Com rivais**: eles largam na grade com você, cada um com um carro e a sua
    pintura (pontinhos coloridos no minimapa), e pontuam como você (pontos por
    metro de lado, multiplicador, transições e os bônus de cada drift). Quem
    ainda não terminou quando você cruza a linha é julgado pelo ritmo (os
    pontos esticados para a prova inteira). O M5Stick mostra a sua posição nos
    pontos; o celular mostra, no fim, os pontos de todos. Encostar não tira
    pontos; bater forte quebra o combo.
- **Modo Corrida** (3 voltas, mapas com retas): ganha quem chegar primeiro. Você larga em último numa grade de 2 em 2. Vale a
  posição: o 1º ganha +5000 pontos, o 2º +3000, o 3º +1500 (e menos até o 6º).
  O M5Stick mostra a posição e a barra de nitro; o celular mostra POS e, na
  chegada, a ordem com os tempos de todos. Na escolha do carro, **RIVAIS**
  (3, 4 ou 5) e **NÍVEL** ficam salvos no M5Stick.
- **Nitro**: o drift enche a barra (no modo Corrida). Segure **NITRO** para
  queimar: +30% de aceleração e +15% de velocidade máxima, 3 s com a barra
  cheia. A IA usa o dela nas retas. No modo Drift não há nitro.
- **Valeta** (Monte Kiri): a canaleta de concreto no lado de dentro das curvas.
  Com as rodas nela o carro "trilha" a curva e passa mais rápido, mas a valeta
  é técnica, não estilo: não sobe o multiplicador. O celular trepida.
- **Medalhas de grampo** (Monte Kiri): em cada grampo, bronze, prata ou
  **ouro** pelo ângulo máximo e pela velocidade de saída; o ouro dá +0,5.
- **Chuva**: a aderência cai 25%; o drift fica mais longo e mais fácil de
  perder.

> **Dica:** entre na curva rápido, dê um toque no freio de mão, contra‑esterce e
> segure o acelerador para manter o carro de lado.

## Como funciona

```
 Celular (navegador)                         M5StickS3 (ESP32-S3)
 ┌──────────────────┐   HTTP :80  (página)   ┌───────────────────────────┐
 │ controller.html  │ ◄───────────────────── │ WebServer + DNS cativo    │
 │ volante/pedais   │   WebSocket :81        │ WebSocketsServer          │
 │                  │ ── "i,steer,gas,..." ─►│   └► Input                │
 │ placar/vibração  │ ◄── JSON telemetria ── │ Game: física 2D 120 Hz    │
 └──────────────────┘     e eventos          │ 3D por software → 240x135 │
                                             └───────────────────────────┘
```

- **Rede**: o M5Stick é um access point (`DriftKing-XXXX`, IP 192.168.4.1) com
  DNS cativo, então qualquer endereço leva ao controle. O Wi‑Fi fica sem
  economia de energia para ter menos latência.
- **Protocolo**: o celular manda
  `i,<volante -100..100>,<acelerador 0..100>,<freio 0..100>,<freio de mão 0|1>`
  na hora em que algo muda e a cada 33 ms (30 Hz). Sem pacotes por 400 ms, todos
  os comandos são soltos. O M5Stick responde com telemetria JSON a 10 Hz e com
  eventos (`bank`, `wipe`, `crash`, `lap`, `go`, `finish`...). Se o controle cair
  no meio da corrida, o jogo pausa.
- **Física** (`game.cpp`): plana, vista de cima. O carro tem velocidade e
  direção separadas. A cada passo a velocidade é decomposta em longitudinal e
  lateral, e a aderência lateral cai com o freio de mão ou quando o ângulo de
  deslizamento passa de ~13°. É isso que gera o drift.
- **3D** (`render3d.cpp`, `game3d.cpp`): a câmera fica atrás e acima do carro,
  olhando à frente. O chão (grama listrada, zebras, asfalto, faixa, marcas de
  pneu) é desenhado primeiro. Depois vêm muros, postes e o carro, ordenados pela
  distância (algoritmo do pintor). Polígonos que cruzam a câmera são recortados,
  e a neblina esconde o horizonte. Os carros saem de um gerador
  (`carmesh.cpp`) que monta a carroceria por seções e as peças a partir da
  ficha de cada carro, em 3 níveis de detalhe (até 420, ~150 e ~55
  triângulos), guardados num cache. Rodas, faróis escamoteáveis e a
  carroceria (rolagem e mergulho) são animados no desenho, com sombreamento
  facetado e luzes relativas à câmera.
- **Pista**: 20 a 30 pontos de controle por mapa, suavizados por Catmull‑Rom e
  reamostrados a cada 12 px (até 500 pontos, cerca de 1,2 a 1,6 km na escala
  do carro).

## Estrutura do projeto

```
DriftKing/
  DriftKing.ino        sketch (vazio; a Arduino IDE precisa dele)
  app.cpp              setup/loop, Wi-Fi, servidor, WebSocket, som, botões, boot
  game.h / game.cpp    jogo: pista, física, pontuação, IA de demonstração, HUD
  game3d.cpp           desenho 3D da corrida (câmera, céu, pista, cenário)
  duel.cpp             duelos: tandem com juiz, touge, baterias e IA perseguidora
  traffic.cpp          trânsito: carros civis, faixas, raspões e colisão
  city.cpp             cidade: semáforos, Sprint A→B, atalhos e eventos vivos
  palette.h            cores do HUD (compartilhadas por game.cpp e duel.cpp)
  scenery.h / .cpp     objetos de cenário (sprites escalados e caixas 3D)
  render3d.h / .cpp    renderizador 3D: câmera, polígonos (direto no buffer), neblina
  carmesh.cpp          gerador das malhas dos carros, níveis de detalhe, cache e desenho
  content.h / .cpp     mapas, temas visuais e modos de jogo como dados
  cars.h / .cpp        fichas dos 12 carros (seções, peças, pintura, CarSpec e classe)
  career.h / .cpp      carreira: rivais, eventos, batalha, peças, índice e o save
  chip.h / .cpp        tocador chiptune de 2 vozes e as músicas do M5Stick
  engine.h / .cpp      som do motor: nota pelo giro, marchas, pneu e escapamento
  replay.cpp           replay do melhor drift com câmeras de TV e o modo foto
  gen.cpp              Pista do Dia e Sua Rua: traçados gerados e conferidos no aparelho
  loading.h / .cpp     tela de carregamento 3D
  gfx.h                camada gráfica (M5GFX no aparelho, mock no PC)
  controller_html.h    página do controle e músicas embutidas com gzip (gerado)
web/controller.html    fonte da página do controle
web/music/*.json       faixas da trilha (formato de tracker próprio, servidas em /m/)
tools/embed_html.py    gera controller_html.h (gzip) a partir de web/; --check no CI
tools/banner/          gera docs/banner.png com o próprio renderizador
sim/                   simulador para PC: testes, capturas e showroom dos carros
tools/ctltest/         teste automático do controle (servidor falso + Playwright)
.github/workflows/     CI: firmware, simulador e controle a cada push
docs/                  imagens e planos (PLANO, ROADMAP, MAPAS, TRILHA…)
```

## Desenvolvimento e simulador

```sh
./sim/run.sh                         # testes + capturas + showroom (g++, python3, Pillow; qrcode é opcional)
python3 tools/embed_html.py          # depois de editar web/controller.html ou web/music/
./tools/ctltest/run.sh               # testa o controle (Playwright + servidor falso)
python3 tools/banner/make_banner.py  # regenera o banner do README
```

O simulador roda o jogo sem o hardware. Ele confere se a pista não se
sobrepõe, faz um "bot" completar as 3 voltas pontuando drifts, testa a pausa e o
freio de mão, e salva as telas em `sim/out/` e `sim/out_loading/`. Ele também
roda os testes da física 2.0 (`sim/phys_test.cpp`): entrar em drift sem freio de
mão, rodar sem contra‑esterço, segurar o ângulo com contra‑esterço, endireitar
ao soltar tudo, curva suave sem derrapar, ajuda de iniciante e a fórmula de
pontos. Em cada mapa, o bot corre a prova inteira e o teste confere zonas,
clipping e o custo de desenho (no máximo 1,6× o do Pôr do Sol); no Drift sozinho,
confere as estrelas e se o fantasma gravado corre junto na segunda corrida.
Na garagem, cada carro corre uma prova (a classe S tem de ser mais rápida que a
D), a colisão entre dois carros é conferida, e o Drift com 5 rivais roda em 3 mapas
com 5 bots (nenhum pode travar; os carros podem somar no máximo 0,40× do Pôr
do Sol aos mesmos quadros desenhados sem eles). No modo Corrida, **50
corridas** com 3 a 5 rivais em todos os mapas (a IA tem de terminar todas, e o
piloto automático, um jogador médio, tem de ganhar algumas e perder outras) e
os 3 níveis sem o equilíbrio pela distância: a IA dá 270 voltas sem rodar, e
cada nível fica 3–8% mais rápido que o anterior. Na cidade, a Hora do Rush
roda em 4 mapas (a Orla com trânsito custa no máximo 1,6× o Pôr do Sol, e o
placar se repete igual), o Elevado é desenhado sem nenhum quadro com erro na
pista, o Sprint termina no ponto B e o atalho economiza tempo, e nos eventos
vivos ninguém fica dentro de uma via fechada (o trem do Pátio também). Na
carreira, o bot parte do Pardal R e joga **a carreira inteira**: as dez ligas,
os feitos e as dez batalhas, até vencer O Rei, sempre com o melhor carro da
garagem que o evento permite e sem nenhum rival passando de 45 minutos de
corrida. No som e no acabamento, a nota do motor segue o giro (com trocas de
marcha, estouros e o pneu cantando só de lado), o HUD anima a cortina, a
contagem, o combo e o multiplicador, e o replay segue o carro pelas quatro
câmeras de TV em 100% dos quadros. O showroom (`sim/out_cars/showroom.png`) mostra cada carro de
lado, em 3/4 com faróis abertos, de trás freando, de cima e nos 3 níveis de
detalhe.


### Adicionar um mapa, modo ou carro

Tudo é dado, não código:

- **Mapa:** em `DriftKing/content.cpp`, crie os pontos de controle (circuito
  fechado, sentido horário) e uma entrada em `TRACKS` com largura, distância do
  muro e um `Theme` (cores do céu, chão, pista e neblina; estilo do céu, do chão
  e do muro; nuvens e estrelas). Objetos de cenário entram como regras
  (`PropRule`: tipo, a cada quantos pontos, lado, distância), zonas e clipping
  como frações da volta (`ZoneDef`, `ClipDef`), mais a faixa de música e as
  metas de estrelas do Drift Solo. O simulador acusa se a pista encostar nela
  mesma.
- **Modo:** uma entrada em `MODES` (voltas, se o drift pontua, se o recorde é de
  pontos ou de tempo).
- **Carro:** uma ficha em `DriftKing/cars.cpp` (seções da carroceria, eixos,
  estilo de faróis, lanternas, aerofólio e aro, kit, alargadores, cambagem,
  pintura e `CarSpec` com a classe). Rode `./sim/run.sh` e veja o resultado
  em `sim/out_cars/showroom.png`; o teste reprova carros com mais de 420
  triângulos (160 e 60 nos níveis 1 e 2) ou que não caibam no cache.

Os recordes ficam salvos por mapa e por modo.

## Roadmap

A **ordem de execução em 16 partes** está em **[docs/PLANO.md](docs/PLANO.md)**.
O plano completo está em **[docs/ROADMAP.md](docs/ROADMAP.md)**, e o plano de
mecânicas de jogo (física, pontuação, tandem, IA, desafios), baseado em pesquisa
de jogos e das regras de drift real, em **[docs/MECANICAS.md](docs/MECANICAS.md)**. O modo carreira está em
**[docs/CARREIRA.md](docs/CARREIRA.md)** e a modelagem dos carros em
**[docs/CARROS.md](docs/CARROS.md)**. Resumo:

| Próximo | O que vem |
|---|---|
| 🧱 Fundação | pista como dado, vários carros, modos, menus no celular, saves, desempenho |
| 🗺️ Mapas | 5 regiões (cidade costeira, serra, **touge japonês**, interior, fora do comum), **trânsito**, clima e hora do dia, eventos vivos, Pista do Dia e pista da sua rota GPX ([MAPAS.md](docs/MAPAS.md)) |
| 🎮 Modos | Drift Solo com fantasma, Time Attack, Corrida, Batalha tandem, Carreira |
| 🤖 Adversários | IA com linha de corrida, personalidade, ultrapassagem e drift em dupla |
| 🏆 Carreira | Lista dos Reis: 10 rivais, vencer o rival dá o carro dele, garagem e peças |
| 🚗 Carros | 11 carros originais inspirados nos clássicos do drift, mesmo padrão low‑poly, LOD |
| 🕹️ Controle e visual | acelerador analógico, layouts, vibração, mini‑mapa, **papel de parede animado oldschool** (CRT, VHS, synthwave) ([CONTROLE.md](docs/CONTROLE.md)) |
| 🎨 Gráficos | buffer duplo com DMA, céu sem faixas (pontilhado), noite com faróis e reflexos, fumaça transparente, sprites de fliperama, câmeras ([GRAFICOS.md](docs/GRAFICOS.md)) |
| 🎵 Trilha sonora | músicas originais de eurobeat, phonk brasileiro e synthwave que **reagem ao combo**, tema por rival, rádios oldschool e sua própria música ([TRILHA.md](docs/TRILHA.md)) |
| 🔊 Sensação | câmera tremendo nas batidas e vibração pelo ângulo do drift (o motor, o replay e as faíscas já estão no jogo) |

## Solução de problemas

<details>
<summary><b>O celular conecta no Wi‑Fi mas a página não abre</b></summary>

Digite `http://192.168.4.1` (com `http://`). Alguns Androids mandam o tráfego
para os dados móveis quando a rede não tem internet: aceite "manter conexão
sem internet" ou desligue os dados móveis enquanto joga.
</details>

<details>
<summary><b>O botão INCLINAR não funciona no iPhone</b></summary>

O Safari só libera o giroscópio em páginas HTTPS, e o M5Stick serve HTTP. Use o
volante por toque, que é o padrão.
</details>

<details>
<summary><b>A porta USB não aparece para gravar</b></summary>

Confira se *USB CDC On Boot* está **Enabled**, troque o cabo (alguns só
carregam) e, se preciso, coloque o StickS3 em modo de download conforme a
documentação da M5Stack.
</details>

<details>
<summary><b>O jogo parece lento</b></summary>

Segure o botão **B** (ou toque no logo do controle) para ver o FPS e quanto
tempo cada etapa do quadro leva: céu, chão, objetos, efeitos, HUD, física, rede,
espera do DMA e envio. A linha de baixo mostra se o buffer duplo com DMA está
ligado e quanta RAM sobrou. Mande esses números para ajustarmos o desempenho.
</details>

## Licença

[MIT](LICENSE) © 2026 Raphael Marques
