# DRIFT KING 🏁 — drift 3D no M5StickS3 com controle pelo celular

Jogo de drift **em 3D** (câmera atrás do carro) que roda **na tela do M5StickS3**. O próprio M5Stick
cria uma rede Wi‑Fi e serve um **controle virtual** (página web): você conecta
o celular na rede, abre a página e pilota pelo celular, com volante,
acelerador, freio e freio de mão. Não precisa de internet nem de app.

![Tela de carregamento 3D](docs/loading.gif)

![Telas do jogo](docs/screens.png)
![Controle no celular](docs/controle.png)

## Tela de carregamento 3D

Ao ligar, o M5Stick mostra uma tela de carregamento com um carro de drift
**3D em tempo real**: um modelo low‑poly próprio (carroceria, vidros, aerofólio,
rodas com aros e as dianteiras contra‑esterçadas), desenhado por um
rasterizador por software (sombreamento facetado, luz principal, luz neon
magenta de contorno, brilho especular e algoritmo do pintor). O cenário é uma
rua à noite com a cidade em parallax, letreiros de neon, asfalto molhado
refletindo o carro, neon por baixo do carro, fumaça dos pneus traseiros e
linhas de velocidade. A barra acompanha as etapas reais do boot (pista, rede
Wi‑Fi...), com um ronco de motor no alto‑falante. O botão A pula a animação.

## Como jogar

1. Ligue o M5StickS3. A tela mostra o nome da rede (`DriftKing-XXXX`), a senha
   (`drift1234`) e um **QR code do Wi‑Fi**: aponte a câmera do celular e conecte.
2. Com o celular na rede, o QR code muda para o endereço do controle:
   **http://192.168.4.1** (muitos celulares abrem a página sozinhos, pelo
   aviso de "fazer login na rede").
3. Gire o celular na horizontal e toque em **START** (ou no botão A do M5Stick).
4. Faça **3 voltas** somando o máximo de pontos de drift.

### Controles no celular

| Área | Função |
|---|---|
| Volante (lado esquerdo) | arraste para os lados para virar; solte para centralizar |
| **ACELERA** | acelerador |
| **FREIO** | freio; parado, dá ré |
| **FREIO DE MÃO** | trava as rodas traseiras e inicia o drift |
| TOQUE / INCLINAR | troca para direção por inclinação (giroscópio), quando o navegador permite |
| ⛶ | tela cheia |
| START / REINICIAR | começa ou recomeça a corrida |

O celular vibra (Android) ao fechar um combo, ao bater, ao perder o drift e a
cada volta. O placar, o combo, a velocidade e a volta também aparecem no topo
do controle.

### Botões do M5Stick

* **A (frente)**: clique para começar a corrida; segure para voltar à tela inicial.
* **B (lateral)**: clique liga ou desliga o som (fica salvo); segure para mostrar o FPS.

### Pontuação

* Andar de lado (ângulo maior que ~10°) acima de ~50 km/h gera pontos:
  **velocidade × ângulo × multiplicador**.
* Encadear drifts sobe o multiplicador até **x5** (a barra abaixo do combo
  mostra quanto falta para o próximo).
* Fique 1,2 s sem derrapar e o combo é **somado** ao placar.
* Sair da pista, bater no muro ou rodar (ângulo acima de ~80°) **perde o
  combo** que ainda não foi somado.
* O recorde fica gravado na memória do M5Stick.

Dica: entre na curva rápido, puxe o freio de mão rapidinho, contra‑esterce e
segure o acelerador para manter o carro de lado.

## Gravar no M5StickS3

### Arduino IDE

1. Instale a placa **esp32 by Espressif** (versão 3.x) no Gerenciador de Placas.
2. Instale as bibliotecas **M5Unified** (0.2.8 ou mais nova, com suporte ao
   StickS3; o M5GFX vem junto) e **WebSockets** (de Markus Sattler).
3. Abra `DriftKing/DriftKing.ino`.
4. Placa: **M5StampS3** (mesmo ESP32‑S3 do StickS3), com
   *USB CDC On Boot: Enabled*, *Flash Size: 8MB* e
   *Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS)*.
5. Faça o upload. Se a porta USB não aparecer, coloque o StickS3 em modo de
   download conforme a documentação da M5Stack e tente de novo.

### PlatformIO

```sh
pio run -t upload
```

### arduino-cli

```sh
arduino-cli compile -u -p /dev/ttyACM0 \
  --fqbn "esp32:esp32:m5stack_stamp_s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB" DriftKing
```

Para mudar a senha do Wi‑Fi, edite `AP_PASS` em `DriftKing/app.cpp` (mínimo de
8 caracteres).

## Como funciona

```
 Celular (navegador)                         M5StickS3 (ESP32-S3)
 ┌──────────────────┐   HTTP :80  (página)   ┌───────────────────────────┐
 │ controller.html  │ ◄───────────────────── │ WebServer + DNS cativo    │
 │ volante/pedais   │   WebSocket :81        │ WebSocketsServer          │
 │                  │ ── "i,steer,gas,..." ─►│   └► Input                │
 │ placar/vibração  │ ◄── JSON telemetria ── │ Game (física 120 Hz)      │
 └──────────────────┘     e eventos          │ M5Canvas 240x135 → LCD    │
                                             └───────────────────────────┘
```

* **Rede**: o M5Stick é um access point (`DriftKing-XXXX`, IP 192.168.4.1) com
  DNS cativo, então qualquer endereço leva ao controle. O Wi‑Fi fica sem
  economia de energia para ter menos latência.
* **Protocolo**: o celular manda `i,<volante -100..100>,<acelerador 0..100>,<freio 0..100>,<freio de mão 0|1>`
  na hora em que algo muda e a cada 33 ms (30 Hz). Sem pacotes por 400 ms,
  todos os comandos são soltos. O M5Stick responde com telemetria JSON a 10 Hz
  e com eventos (`bank`, `wipe`, `crash`, `lap`, `go`, `finish`...). Se o
  controle cair no meio da corrida, o jogo pausa.
* **3D** (`DriftKing/render3d.cpp`, `DriftKing/game3d.cpp`): renderizador por
  software feito para o ESP32‑S3. Câmera de perseguição que segue a direção do
  movimento (no drift o carro aparece de lado), recorte no plano próximo,
  algoritmo do pintor (chão primeiro, depois muros, postes e carro ordenados
  pela distância), neblina de distância, céu e montanhas em parallax, grama
  listrada presa ao mundo para dar sensação de velocidade.
* **Física** (`DriftKing/game.cpp`): continua em 2D, vista de cima, a 120 Hz;
  o 3D só desenha. o carro tem velocidade no mundo e direção
  separadas. A cada passo a velocidade é decomposta em longitudinal e lateral;
  a aderência lateral cai muito com o freio de mão ou quando o ângulo de
  deslizamento passa de ~13°, e é isso que gera o drift. O ângulo de
  deslizamento alimenta a pontuação.
* **Pista**: 26 pontos de controle suavizados por Catmull‑Rom e reamostrados a
  cada 12 px (cerca de 1,2 km na escala do carro), com zebras, faixa central,
  muro de pneus, postes de luz, linha de largada quadriculada, marcas de pneu,
  fumaça e minimapa.

## Próximos passos

O plano de melhorias (mapas, modos Drift Solo e Carreira, adversários com IA,
carros, som...) está em [docs/ROADMAP.md](docs/ROADMAP.md).

## Estrutura

```
DriftKing/DriftKing.ino     sketch (vazio; Arduino IDE precisa dele)
DriftKing/app.cpp           setup/loop, Wi-Fi, servidor, WebSocket, som, botões
DriftKing/game.h/.cpp       jogo: pista, física, pontuação, HUD
DriftKing/game3d.cpp        desenho 3D da corrida (câmera, pista, cenário)
DriftKing/render3d.h/.cpp   renderizador 3D: câmera, polígonos, neblina, carro
DriftKing/loading.h/.cpp    tela de carregamento com o carro 3D
DriftKing/gfx.h             camada gráfica (M5GFX no aparelho, mock no PC)
DriftKing/controller_html.h página do controle embutida (gerada)
web/controller.html         fonte da página do controle
tools/embed_html.py         gera controller_html.h a partir do HTML
sim/                        simulador para PC: testes e capturas de tela
```

Depois de editar `web/controller.html`, rode `python3 tools/embed_html.py`.

## Simulador / testes no PC

```sh
./sim/run.sh     # requer g++ e python3 + Pillow (qrcode é opcional)
```

Roda o jogo sem o hardware: confere se a pista não se sobrepõe, faz um "bot"
completar as 3 voltas pontuando drifts, testa pausa e freio de mão, e salva as
telas em `sim/out/` (é de lá que vem `docs/screens.png`).
