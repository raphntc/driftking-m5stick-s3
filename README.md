<p align="center">
  <img src="docs/showcase/hero.gif" alt="DRIFT KING — drift 3D no M5StickS3 com controle pelo celular" width="100%">
</p>

<p align="center">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-M5StickS3-ff6a0a?style=for-the-badge">
  <img alt="Arduino" src="https://img.shields.io/badge/Arduino-core%203.x-00b4ff?style=for-the-badge&logo=arduino&logoColor=white">
  <img alt="3D por software" src="https://img.shields.io/badge/3D-por%20software-ff2aa8?style=for-the-badge">
  <a href="../../actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/z3r4kdev/DRIFTKING-M5STICK-S3/ci.yml?style=for-the-badge&label=CI"></a>
  <img alt="23 mapas" src="https://img.shields.io/badge/mapas-23-ffd600?style=for-the-badge">
  <img alt="12 carros" src="https://img.shields.io/badge/carros-12-ff2aa8?style=for-the-badge">
  <img alt="7 modos" src="https://img.shields.io/badge/modos-7-00e676?style=for-the-badge">
  <img alt="Licença MIT" src="https://img.shields.io/badge/licen%C3%A7a-MIT-3ee55e?style=for-the-badge">
</p>

<p align="center">
  <b>Jogo de drift em 3D que roda inteiro dentro de um M5StickS3.</b><br>
  O próprio M5Stick cria uma rede Wi‑Fi e vira o servidor do controle:
  conecte o celular, abra a página e pilote. Sem internet, sem app.<br>
  <sub><a href="README.en.md">English version</a></sub>
</p>

<p align="center">
  <a href="docs/showcase/trailer.mp4"><img src="docs/showcase/trailer.gif" alt="Trailer do DriftKing: mapas, carros, noite, chuva, corrida e câmeras de TV" width="720"></a><br>
  <sub>▶ trailer de 33 s, filmado pelo próprio jogo (clique para o <a href="docs/showcase/trailer.mp4">MP4</a>; sem áudio)</sub>
</p>

---

## Índice

- [Em 3 passos](#em-3-passos)
- [Veja em ação](#veja-em-ação)
- [Os 23 mapas](#os-23-mapas)
- [Os 12 carros](#os-12-carros)
- [Modos de jogo](#modos-de-jogo)
- [Carreira: a Lista dos Reis](#carreira-a-lista-dos-reis)
- [Todos os recursos](#todos-os-recursos)
- [Do que você precisa](#do-que-você-precisa)
- [Instalação](#instalação)
- [Como jogar](#como-jogar)
- [Como funciona](#como-funciona)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Desenvolvimento e simulador](#desenvolvimento-e-simulador)
- [Roadmap](#roadmap)
- [Solução de problemas](#solução-de-problemas)
- [Créditos](#créditos)
- [Licença](#licença)

## Em 3 passos

<p align="center">
  <img src="docs/showcase/aparelho.png" alt="O M5StickS3 ao lado do celular, que é o volante e os pedais" width="760">
</p>

1. **Grave** o `DriftKing/DriftKing.ino` no M5StickS3 ([instalação](#instalação)).
2. **Conecte** o celular no Wi‑Fi `DriftKing-XXXX` pelo QR code da tela; a página do controle abre em `http://192.168.4.1`.
3. **Pilote**: celular na horizontal, volante na esquerda, pedais na direita, e segure o drift.

## Veja em ação

Tudo abaixo foi filmado pelo próprio jogo (o mesmo código do M5Stick, rodando no PC) com
`tools/showcase/make_all.sh`.

<table>
<tr>
<td align="center" width="50%"><img src="docs/showcase/combo.gif" alt="Combo de drift subindo o multiplicador"><br><b>Combo</b> · segure o drift e o multiplicador sobe até ×5</td>
<td align="center" width="50%"><img src="docs/showcase/zona.gif" alt="Zona de drift e clipping point"><br><b>Zonas e clipping points</b> · passe perto dos cones para ganhar mais</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/fumaca.gif" alt="Fumaça dos pneus na cor do vinil"><br><b>Fumaça</b> · das duas rodas, mais grossa com ângulo; com ×5 fica na cor do vinil</td>
<td align="center"><img src="docs/showcase/kiri.gif" alt="Descida do Monte Kiri à noite"><br><b>Touge</b> · Monte Kiri com valeta e medalhas</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/corrida.gif" alt="Corrida com 5 rivais"><br><b>Corrida</b> · até 5 rivais com IA, nitro carregado pelo drift</td>
<td align="center"><img src="docs/showcase/chuva.gif" alt="Chuva à noite com reflexos"><br><b>Clima e hora</b> · chuva, neblina, noite com faróis</td>
</tr>
<tr>
<td align="center"><img src="docs/showcase/trem.gif" alt="Evento vivo: o trem cruzando"><br><b>Mapas vivos</b> · trem, ponte, guindaste e apagão</td>
<td align="center"><img src="docs/showcase/farois.gif" alt="Faróis escamoteáveis subindo ao anoitecer"><br><b>Detalhes</b> · faróis escamoteáveis, rodas girando, luz de freio</td>
</tr>
</table>

<p align="center">
  <img src="docs/showcase/controle.gif" alt="O controle no celular: menu, garagem com pintura, volante, pedais e tema Painel 90" width="560"><br>
  <sub>O controle no celular: menus, garagem com pintura ao vivo, volante, pedais e o tema <i>Painel 90</i></sub>
</p>

## Os 23 mapas

<table>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/sol.png" alt="Por do Sol"><br><b>Por do Sol</b><br><sub>Entardecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/orla.png" alt="Orla"><br><b>Orla</b><br><sub>Amanhecer na praia</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/porto.png" alt="Porto"><br><b>Porto</b><br><sub>Porto ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/neon.png" alt="Grade Neon"><br><b>Grade Neon</b><br><sub>Grade Neon</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/zigue.png" alt="Zigue-Zague"><br><b>Zigue-Zague</b><br><sub>Tarde na serra</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/kiri.png" alt="Monte Kiri"><br><b>Monte Kiri</b><br><sub>Noite no Monte Kiri</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/garagem.png" alt="Garagem Espiral"><br><b>Garagem Espiral</b><br><sub>Garagem à noite</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/festival.png" alt="Festival"><br><b>Festival</b><br><sub>Festival</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/centro.png" alt="Centro"><br><b>Centro</b><br><sub>Centro à tarde</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/elevado.png" alt="Elevado"><br><b>Elevado</b><br><sub>Elevado ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/cneon.png" alt="Cidade Neon"><br><b>Cidade Neon</b><br><sub>Cidade Neon</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/cana.png" alt="Canavial"><br><b>Canavial</b><br><sub>Canavial à tarde</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/patio.png" alt="Pátio de Trem"><br><b>Pátio de Trem</b><br><sub>Pátio de trem ao anoitecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/aero.png" alt="Aeroporto"><br><b>Aeroporto</b><br><sub>Aeroporto abandonado</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/deserto.png" alt="Deserto"><br><b>Deserto</b><br><sub>Canyon do deserto</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/lago.png" alt="Lago Congelado"><br><b>Lago Congelado</b><br><sub>Lago congelado à noite</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/iroha.png" alt="Iroha Duplo"><br><b>Iroha Duplo</b><br><sub>Outono em Iroha</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/turnpike.png" alt="Turnpike"><br><b>Turnpike</b><br><sub>Amanhecer na Turnpike</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/sete.png" alt="Sete Curvas"><br><b>Sete Curvas</b><br><sub>Sete Curvas</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/passo.png" alt="Passo Velho"><br><b>Passo Velho</b><br><sub>Passo Velho ao anoitecer</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/mapas/quarto.png" alt="Quarto Gigante"><br><b>Quarto Gigante</b><br><sub>Quarto à tarde</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/dia.png" alt="Pista do Dia"><br><b>Pista do Dia</b><br><sub>Entardecer</sub></td><td align="center" width="25%"><img src="docs/showcase/mapas/rua.png" alt="Sua Rua"><br><b>Sua Rua</b><br><sub>Centro à tarde</sub></td></tr>
</table>

## Os 12 carros

<p align="center">
  <img src="docs/showcase/garagem.png" alt="Os 12 carros lado a lado" width="760">
</p>

<table>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/00_proto.png" alt="Protótipo DK"><br><b>Protótipo DK</b> · classe C<br><sub>o carro do primeiro dia</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/01_pardal.png" alt="Pardal R"><br><b>Pardal R</b> · classe D<br><sub>hatch leve anos 80</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/02_lince.png" alt="Lince S"><br><b>Lince S</b> · classe D<br><sub>cupê compacto anos 90</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/03_kitsune.png" alt="Kitsune G"><br><b>Kitsune G</b> · classe D<br><sub>cupê compacto moderno</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/04_daimyo.png" alt="Daimyo X"><br><b>Daimyo X</b> · classe C<br><sub>sedã de luxo 4 portas</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/05_lincesx.png" alt="Lince SX"><br><b>Lince SX</b> · classe C<br><sub>fastback anos 90 com faróis escamoteáveis</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/06_toro.png" alt="Toro E3"><br><b>Toro E3</b> · classe B<br><sub>cupê europeu 3 volumes</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/07_kumo.png" alt="Kumo R"><br><b>Kumo R</b> · classe B<br><sub>GT anos 90 quadradão</sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/showcase/carros/08_raijin.png" alt="Raijin 7"><br><b>Raijin 7</b> · classe A<br><sub>cupê curvilíneo rotativo</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/09_orca.png" alt="Orca 4"><br><b>Orca 4</b> · classe A<br><sub>GT curvilíneo anos 90</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/10_bisao.png" alt="Bisão GT"><br><b>Bisão GT</b> · classe S<br><sub>muscle fastback</sub></td><td align="center" width="25%"><img src="docs/showcase/carros/11_fera.png" alt="Fera V8"><br><b>Fera V8</b> · classe S<br><sub>esportivo moderno largo</sub></td></tr>
</table>

Todos originais, low‑poly e no mesmo padrão ([docs/CARROS.md](docs/CARROS.md)).
Vencer um rival da carreira dá o carro dele; depois da coroa, cada um ganha a versão **Lenda**.

## Modos de jogo

| Modo | Como se ganha | Onde |
|---|---|---|
| 🌀 **Drift** | mais pontos em 3 voltas; sozinho com **fantasma** e 3 estrelas por mapa, ou contra até 5 rivais | 14 mapas de curva (Orla, Grade Neon, Monte Kiri, Festival, Lago Congelado…) |
| 🏁 **Corrida** | quem cruza primeiro; até 5 rivais com IA e **nitro** carregado pelo drift | 12 mapas com retas (Pôr do Sol, Porto, Elevado, Deserto, Turnpike…) |
| 🤝 **Tandem** | duas baterias trocando líder e perseguidor; um juiz dá nota de linha, ângulo, estilo e proximidade | 9 mapas |
| ⛰️ **Touge** | gato e rato na descida: o perseguidor ganha a diferença, quem ultrapassa leva vantagem | Monte Kiri, Zigue‑Zague, Iroha Duplo, Turnpike, Sete Curvas, Passo Velho |
| 📉 **Pressão** | uma barra cai para quem fica para trás; zerou, perdeu | 8 mapas de estrada |
| 🚕 **Hora do Rush** | Drift Attack no trânsito: raspões dão bônus, batidas custam | Orla, Porto, Pôr do Sol, Centro |
| 🅰️➡️🅱️ **Sprint A→B** | do ponto A ao B contra 3 rivais, com atalhos e trânsito leve | Centro, Sete Curvas |

Todos aceitam **hora do dia** (dia, tarde, noite) e **clima** (seco, chuva,
neblina, neve), escolhidos no celular. A **Pista do Dia** e **Sua Rua** entram
em Drift e Corrida.

## Carreira: a Lista dos Reis

Dez rivais, do #10 ao **O Rei**. Corra a liga de cada um (4 eventos) para juntar
**REP** e créditos, cumpra os **feitos** que ele pede e desafie: a batalha tem
3 rodadas e, vencendo, **o carro dele vai para a sua garagem**. Na garagem da
carreira, peças (motor, turbo, pneus, suspensão, esterço, diferencial) sobem o
índice do carro até o limite da classe. Tudo fica salvo no M5Stick, e o celular
faz **backup** num arquivo.

| # | Rival | Estilo | Carro (o prêmio) | Batalha em 3 rodadas |
|:-:|---|---|:-:|---|
| 10 | **Duda "Careca"** | novato falastrão, freia tarde | <img src="docs/showcase/carros/02_lince.png" width="120" alt="Lince S"><br>Lince S | Corrida · Pôr do Sol → Drift · Orla → Corrida · Zigue-Zague |
| 9 | **Mika Sato** | estilosa, ângulo alto | <img src="docs/showcase/carros/03_kitsune.png" width="120" alt="Kitsune G"><br>Kitsune G | Drift · Orla → Tandem · Festival → Drift · Grade Neon |
| 8 | **Barbosa "Daimyo"** | pesado e constante, nunca bate | <img src="docs/showcase/carros/04_daimyo.png" width="120" alt="Daimyo X"><br>Daimyo X | Corrida · Porto → Contrarrelógio · Pôr do Sol → Corrida · Zigue-Zague |
| 7 | **Iara Vento** | mestre do tandem, cola no para‑choque | <img src="docs/showcase/carros/05_lincesx.png" width="120" alt="Lince SX"><br>Lince SX | Tandem · Orla → Tandem · Monte Kiri → Corrida · Zigue-Zague |
| 6 | **Theo "Professor" Lange** | técnico, linha perfeita | <img src="docs/showcase/carros/06_toro.png" width="120" alt="Toro E3"><br>Toro E3 | Tandem · Aeroporto → Drift · Grade Neon → Tandem · Orla |
| 5 | **Nina Raio** | agressiva na reta, nitro no limite | <img src="docs/showcase/carros/07_kumo.png" width="120" alt="Kumo R"><br>Kumo R | Corrida · Deserto → Pressão · Canavial → Corrida · Turnpike |
| 4 | **Kenji Mori** | lenda do touge, desce à noite | <img src="docs/showcase/carros/08_raijin.png" width="120" alt="Raijin 7"><br>Raijin 7 | Touge · Monte Kiri → Tandem · Iroha Duplo → Pressão · Turnpike |
| 3 | **Tom "Orca"** | velocidade pura, defende posição | <img src="docs/showcase/carros/09_orca.png" width="120" alt="Orca 4"><br>Orca 4 | Corrida · Porto → Corrida · Pátio de Trem → Drift · Aeroporto |
| 2 | **Rex Bisão** | força bruta, fumaça infinita | <img src="docs/showcase/carros/10_bisao.png" width="120" alt="Bisão GT"><br>Bisão GT | Drift · Lago Congelado → Pressão · Deserto → Corrida · Canavial |
| 1 | **O Rei** | completo, muda de estilo a cada rodada | <img src="docs/showcase/carros/11_fera.png" width="120" alt="Fera V8"><br>Fera V8 | Corrida · Turnpike → Tandem · Iroha Duplo → Pressão · Zigue-Zague |

Depois da coroa: **revanches** com cada rival no melhor dele (a vitória dá a
versão **Lenda** do carro, dourada e com todas as peças) e a **Nova Coroa+**,
a lista de novo com rivais mais fortes e prêmios maiores. Detalhes em
[docs/CARREIRA.md](docs/CARREIRA.md).

## Todos os recursos

<details>
<summary><b>A lista completa (física, modos, carreira, gráficos, som, controle)</b></summary>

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
- 🎯 **Sete modos**: Drift, Corrida, Tandem com juiz, Touge, Pressão, Hora do
  Rush e Sprint A→B (veja [Modos de jogo](#modos-de-jogo)).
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

</details>

<details>
<summary><b>Mais imagens (telas, traçados, controle)</b></summary>

<p align="center">
  <img src="docs/screens.png" alt="Telas do jogo: título com QR code, largada, drift, HUD e fim de corrida" width="720">
</p>

<p align="center">
  <img src="docs/showcase/mapas.png" alt="Os 23 mapas" width="900">
  <img src="docs/tracados.png" alt="Traçado dos 4 primeiros mapas" width="900">
  <img src="docs/montanhas.png" alt="Zigue-Zague, Monte Kiri e Garagem Espiral; noite, chuva, neblina e as câmeras de cima e de para-choque" width="900">
  <img src="docs/garagem.png" alt="Os 12 carros da garagem com classe e pintura, e o Trem de Drift com 6 carros na pista" width="900">
</p>

<p align="center">
  <img src="docs/controle.png" alt="Controle virtual no celular" width="600">
  <img src="docs/controle_menu.png" alt="Menu no celular" width="600">
</p>

</details>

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
| **NITRO** | aparece no modo Corrida: segure para queimar a barra que o drift encheu |
| 📻 | troca de rádio (Touge FM, Phonk 808, Neon Wave, Fita K7, Rádio Garagem) |
| START / REINICIAR | começa ou recomeça a corrida |

Nos ajustes também dá para trocar o **layout**: **Clássico**, **Canhoto**
(pedais à esquerda), **Arcade** (◀ ▶ no lugar do volante) e **Uma mão**. Um
**gamepad** Bluetooth funciona sozinho ao apertar um botão (analógico
esquerdo ou setas: volante; gatilhos: acelerador e freio; A ou RB: freio de
mão; X ou LB: nitro; Y: câmera; Start: largada).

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
tools/showcase/        filma a vitrine do README (mapas, GIFs, trailer, controle) e confere os links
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
python3 tools/banner/make_banner.py  # regenera o banner antigo
./tools/showcase/make_all.sh         # refaz toda a vitrine do README (g++, Pillow, ffmpeg, Playwright)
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

As **16 partes** de **[docs/PLANO.md](docs/PLANO.md)** estão feitas (o que precisa do aparelho está anotado lá). O plano
completo está em **[docs/ROADMAP.md](docs/ROADMAP.md)**; as mecânicas em
**[docs/MECANICAS.md](docs/MECANICAS.md)**, a carreira em
**[docs/CARREIRA.md](docs/CARREIRA.md)**, os carros em
**[docs/CARROS.md](docs/CARROS.md)**, os mapas em **[docs/MAPAS.md](docs/MAPAS.md)**,
o controle em **[docs/CONTROLE.md](docs/CONTROLE.md)**, os gráficos em
**[docs/GRAFICOS.md](docs/GRAFICOS.md)** e a trilha em **[docs/TRILHA.md](docs/TRILHA.md)**.

| Área | Estado |
|---|---|
| 🧱 Fundação | ✅ pista como dado, vários carros, modos, menus no celular, saves, buffer duplo com DMA |
| 🗺️ Mapas | ✅ 23 mapas em 5 regiões, trânsito, clima e hora, eventos vivos, Pista do Dia e Sua Rua |
| 🎮 Modos | ✅ Drift, Corrida, Tandem, Hora do Rush, Sprint, touge, Batalha de Pressão, Carreira |
| 🤖 Adversários | ✅ IA com linha de corrida, personalidade, ultrapassagem e perseguição no tandem |
| 🏆 Carreira | ✅ Lista dos Reis com 10 rivais e O Rei, peças, revanches, Lenda e Nova Coroa+ |
| 🚗 Carros | ✅ 12 carros originais low‑poly com classes D→S e níveis de detalhe |
| 🕹️ Controle | ✅ pedais analógicos, 4 layouts, gamepad, temas oldschool, backup da carreira |
| 🎵 Som | ✅ músicas originais que reagem ao combo, tema por rival, rádios e som do motor |
| 🎬 Vitrine | ✅ banner animado, trailer, GIFs das mecânicas e vídeo do controle gerados pelo jogo |

Ficaram para depois (precisam do aparelho): medir o FPS em cada mapa, fotos
e vídeo do aparelho de verdade, ESP‑NOW, atualização pelo Wi‑Fi (OTA) e um
segundo celular.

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

## Créditos

- **Jogo, código, carros, mapas e músicas:** originais deste projeto; nenhuma
  marca, carro ou pista real é reproduzido (os arquétipos estão em
  [docs/CARROS.md](docs/CARROS.md)).
- **Bibliotecas:** [M5Unified/M5GFX](https://github.com/m5stack/M5Unified) e
  [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets).
- **Ferramentas:** Arduino‑ESP32, Pillow, ffmpeg e Playwright (testes e vitrine).
- **Imagens do README:** filmadas pelo próprio jogo com `tools/showcase/`; a
  foto do aparelho é uma montagem até existir uma foto real.

## Licença

[MIT](LICENSE) © 2026 Raphael Marques
