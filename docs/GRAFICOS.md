# DRIFT KING — Plano de melhorias de gráficos

**Objetivo:** deixar o 3D do M5Stick mais bonito **sem perder fluidez**. A tela
é pequena (240×135, 16 bits) e o desenho é todo feito pelo processador, então
cada melhoria precisa caber num orçamento de tempo. Primeiro medir, depois
embelezar.

Complementa [MAPAS.md](MAPAS.md) (cenários), [CARROS.md](CARROS.md) (malhas)
e [CONTROLE.md](CONTROLE.md) (visual do celular).

---

## 1. Como o gráfico está hoje

| Parte | Hoje |
|---|---|
| Renderizador | 3D por software: polígonos preenchidos em leque, recorte no plano próximo, névoa por distância |
| Ordem de desenho | chão primeiro, depois muros, postes e o carro ordenados de longe para perto (algoritmo do pintor) |
| Carro | ~350 triângulos, sombreamento facetado, 3 luzes relativas à câmera, faróis emissivos |
| Céu | degradê, sol, montanhas e cidade em silhueta com paralaxe |
| Efeitos | fumaça (círculos), marcas de pneu (linhas), sombra do carro (polígono escuro) |
| Saída | desenha num buffer de 64 KB e envia a tela inteira por SPI a cada quadro |
| Desempenho | ~0,13 ms por quadro no PC; **no M5Stick ainda não foi medido** |

**Problemas visíveis:**
- **faixas no degradê do céu**, porque a cor tem só 16 bits;
- serrilhado nas bordas;
- fumaça sem transparência;
- tudo com a mesma luz, de dia ou de noite;
- marcas de pneu que não somem aos poucos;
- objetos que se cruzam podem ser desenhados na ordem errada.

---

## 2. Base: medir e ganhar tempo (antes de tudo)

### 2.1 Orçamento por quadro (meta: 30 fps = 33 ms)

| Etapa | Estimativa hoje | Meta |
|---|---|---|
| Limpar e desenhar o céu | ? | 1,5 ms |
| Chão (asfalto, zebras, grama) | ? | 6 ms |
| Objetos e carros | ? | 8 ms |
| Efeitos (fumaça, marcas, chuva) | ? | 3 ms |
| HUD | ? | 1 ms |
| **Envio da tela** | ~13 ms (SPI, bloqueante) | **0 ms no caminho**, em paralelo por DMA |
| Física + rede | ? | 3 ms |

**Ferramenta:** o overlay de FPS (segurar o botão B) passa a mostrar o tempo de
cada etapa, e o celular mostra um gráfico dos últimos 120 quadros.

### 2.2 Ganhos de desempenho

| Técnica | Ganho esperado |
|---|---|
| **Buffer duplo + DMA:** desenhar o próximo quadro enquanto o anterior é enviado (2 × 64 KB) | o envio sai do tempo de desenho; até ~2× mais FPS |
| **Enviar em faixas:** se faltar memória, dividir a tela em 2 ou 4 faixas e enviar uma enquanto desenha a outra | o mesmo, com menos RAM |
| **Números inteiros (ponto fixo)** no preenchimento de polígonos | menos contas com ponto flutuante por pixel |
| **Preencher por linha horizontal** com memset de 16 bits | o laço mais quente do jogo fica mais rápido |
| **Rejeitar cedo** o que está fora da tela ou atrás da câmera | menos polígonos processados |
| **Nível de detalhe (LOD)** em carros e objetos | ver CARROS.md e MAPAS.md |
| **Qualidade automática:** se o FPS cair, reduzir a névoa, o LOD e os efeitos; se sobrar tempo, aumentar | FPS estável em qualquer mapa |
| **Verificar PSRAM** no M5StickS3 | se existir, abre espaço para buffers extras e texturas |

---

## 3. Melhorias de imagem

### 3.1 Cor e luz

| Melhoria | Como | Custo |
|---|---|---|
| **Pontilhado (dithering) de Bayer** | uma matriz 4×4 soma um pequeno deslocamento por pixel antes de reduzir a cor para 16 bits: o céu fica liso e sem faixas, com um toque retrô | baixo (tabela de 16 valores) |
| **Paleta por hora e mapa** | cada mapa e hora do dia tem sua "gradação de cor" (tabelas de 32/64 tons por canal): tarde dourada, noite azulada, neblina leitosa | baixo |
| **Faróis à noite** | polígono claro em leque à frente do carro, somado ao asfalto | médio |
| **Poças de luz dos postes** | elipses claras no chão, com pontilhado | baixo |
| **Brilho (bloom falso)** | um pequeno "halo" em volta de faróis, lanternas, letreiros e sol | baixo |
| **Luz de freio** | as lanternas brilham mais ao frear | quase zero |
| **Asfalto molhado** | reflexo dos objetos e luzes de cabeça para baixo, escurecido e "tremido" (já existe na tela de loading) | médio |
| **Sombreamento suave no carro** (Gouraud) | cor interpolada entre os vértices, só no LOD0 e opcional | médio/alto |

### 3.2 Transparência sem custo alto

A tela não tem canal alfa, então a transparência é **simulada**:
- **pontilhado de transparência:** desenhar só alguns pixels num padrão (25%,
  50%, 75%), útil para fumaça, vidro, sombra e névoa de chuva;
- **mistura 50%** com uma conta rápida em 16 bits, para brilhos e luzes.

### 3.3 Partículas e efeitos

| Efeito | Melhoria |
|---|---|
| **Fumaça dos pneus** | nuvens que crescem e somem com pontilhado; cor pelo piso: branca no asfalto, marrom na terra, branca e brilhante na neve, spray na chuva |
| **Marcas de pneu** | escurecer só um pouco por passada; as mais antigas somem aos poucos (buffer circular com idade) |
| **Faíscas** | ao raspar no muro: riscos amarelos curtos |
| **Estouro do escapamento** | chama azul/laranja ao reduzir marcha ou tirar o pé |
| **Chuva, neve, folhas, vaga‑lumes** | partículas simples por mapa (ver MAPAS.md) |
| **Linhas de velocidade** | riscos nas bordas da tela acima de 120 km/h |
| **Tremor de tela** | na batida e ao passar na zebra |
| **Pneu pegando fogo de fumaça** | no combo ×5, a fumaça ganha a cor do vinil do carro, como fumaça colorida de evento de drift (feito na Parte 15) |

### 3.4 Carro mais vivo

- **Rodas girando:** os raios do aro giram conforme a velocidade.
- **Suspensão:** o carro rola nas curvas, mergulha na freada e "senta" na
  aceleração.
- **Rodas esterçando com cambagem** e a **roda traseira patinando** (efeito de
  borrão nos raios).
- **Faróis escamoteáveis subindo** à noite (CARROS K6).
- **Sombra projetada** pela direção do sol (polígono achatado) no lugar da
  sombra fixa.
- **Sujeira e arranhões leves** nas batidas, como manchas mais escuras na
  pintura (opcional).

### 3.5 Cenário

| Melhoria | Como |
|---|---|
| **Sprites escalados** (técnica de fliperama de corrida) | árvores, palmeiras, placas e público como imagens pequenas que crescem com a distância, com 1 imagem para várias distâncias. Muito mais barato que polígonos, combina com o oldschool |
| **Céu mais rico** | nuvens em 2 camadas com paralaxe, estrelas e lua à noite, pôr do sol com pontilhado, raios de sol |
| **Silhueta de fundo por mapa** | serra, prédios, vulcão nevado e guindastes desenhados como "faixas" de paralaxe |
| **Asfalto com textura procedural** | variação de cor por trecho e manchas de óleo e remendos (polígonos pequenos), sem textura de imagem |
| **Faixas e zebras mais nítidas** | zebras com bordas e listras alternadas com espessura correta na perspectiva |
| **Texturas pequenas (opcional)** | 16×16 ou 32×32 em 16 bits para janelas de prédio e containers, com mapeamento afim, só perto da câmera |

### 3.6 Ordem de desenho correta

O algoritmo do pintor erra quando objetos se cruzam (dois carros colados,
viaduto, túnel). Opções, da mais barata para a mais cara:

1. **Dividir objetos grandes** (muros, pista) em pedaços menores antes de
   ordenar.
2. **Ordem de desenho específica por objeto:** o carro desenha as faces de
   trás e depois as da frente, sempre.
3. **Buffer de profundidade de 16 bits** (240×135 = 64 KB) **só para carros e
   objetos**; o chão continua sem ele. Testar se cabe na RAM; se não, usar 8
   bits por pixel.

**Como ficou (G10, Parte 12):** um buffer de profundidade de 16 bits
(`g_zbuf`, 64 KB, na PSRAM se houver). Cada polígono calcula o plano de 1/z na
tela a partir do maior triângulo, e o preenchimento testa a profundidade em
ponto fixo. Ele só liga em mapas com viaduto (`TrackDef::deck`, o Elevado) e
quando o cruzamento está à vista a menos de 380 unidades; no resto, o pintor
continua sozinho. Sem o buffer, a parte de baixo do viaduto e os pilares não
são desenhados, para nunca cobrir a pista. No simulador, o Elevado tem 0
quadros com erro (72 só com o pintor), com custo de 1,29× o Pôr do Sol.

---

## 4. Câmera

| Melhoria | Como |
|---|---|
| **Campo de visão dinâmico** | abre um pouco em alta velocidade (sensação de velocidade) |
| **Câmera que balança no drift** | atrasa e gira para fora da curva, mostrando o ângulo do carro |
| **Câmeras para escolher** | perseguição perto, perseguição longe, para‑choque, **vista de cima estilo retrô** e capô |
| **Olhar para trás** | botão no celular, útil no tandem e na batalha de touge |
| **Câmeras de replay** | posições fixas na beira da pista que mudam de corte, estilo transmissão de TV |
| **Modo foto** | pausa, gira a câmera livremente e salva no celular (ver CONTROLE.md) |

---

## 5. HUD e telas no M5Stick

- **Números grandes animados** na contagem regressiva, com "pulo" e cor.
- **Pop‑ups do combo:** "+1.250 ×3" sobem e somem, e o multiplicador cresce com
  um "soco".
- **Velocímetro em arco** pequeno no canto e **mini‑mapa** opcional (no
  celular por padrão).
- **Tela de resultado:** estatísticas, estrelas e recorde com animação.
- **Transições** entre telas: cortina diagonal, piscada e "wipe" em
  quadriculado, no clima oldschool.
- **Fontes melhores:** números com contorno para ler em cima de qualquer fundo.
- **Opção de linhas de varredura** (filtro CRT barato, ver CONTROLE.md).

---

## 6. Ferramentas e testes

- **Imagens de referência no simulador:** cada mapa e câmera gera uma captura
  fixa. O CI compara com a anterior e mostra a diferença, para que mudanças sem
  querer apareçam.
- **Benchmark por mapa:** o simulador mede o tempo do pior trecho de cada mapa.
  No aparelho, o overlay mostra o tempo por etapa.
- **Folha de contato:** as capturas de todos os mapas, horas e efeitos numa
  imagem só, na pasta `docs/`, para o README.
- **Teste visual no celular:** o modo foto também serve para comparar o simulador
  com o aparelho real.

---

## 7. Etapas

| # | Etapa | Pronto quando |
|---|---|---|
| G1 | **Medir no aparelho:** tempo por etapa no overlay + gráfico no celular | saber onde vai o tempo |
| G2 | **Buffer duplo + DMA** (ou faixas) + preencher por linha em ponto fixo | FPS sobe sem mudar a imagem |
| G3 | **Pontilhado de Bayer** + paleta por hora/mapa + qualidade automática | céu sem faixas e FPS estável |
| G4 | Fumaça com transparência e cor por piso, marcas que somem, faíscas, linhas de velocidade | o drift "parece" drift. Fumaça 2.0 (Parte 15): sai das **duas rodas traseiras**, mais grossa com mais ângulo e acelerador; cada nuvem tem borda rala, miolo denso e topo iluminado, sobe e se espalha com a idade e fica mais tempo no ar; o pontilhado de cada uma é deslocado, então nuvens sobrepostas engrossam de verdade; mais escura à noite; no **combo ×5** ganha a cor do vinil do carro (80 nuvens no máximo) |
| G5 | Rodas girando, suspensão, sombra pelo sol, luz de freio | carro vivo |
| G6 | Noite: faróis, poças de luz, brilho, asfalto molhado com reflexo | Cidade Neon e touge noturno bonitos |
| G7 | Sprites escalados + céu com nuvens, estrelas e silhuetas por mapa | cenários cheios sem cair o FPS |
| G8 | Câmeras (FOV dinâmico, balanço no drift, para‑choque, vista de cima, olhar para trás) | — |
| G9 | HUD animado e transições | Parte 14: cortina diagonal nas trocas de cena, contagem com "soco" e cor, combo subindo, multiplicador piscando, avisos deslizando |
| G10 | Ordem de desenho correta (divisão, buffer de profundidade parcial) | viadutos e carros colados sem erro — feito na Parte 12 |
| G11 | Replay com câmeras de TV + modo foto | Parte 14: o melhor drift da corrida (até 10 s, todos os carros) com 4 câmeras e cortes a cada 3 s; modo foto girando em volta do carro e PNG salvo no celular |
| G12 | Extras: Gouraud no carro, texturas pequenas, sujeira | se sobrar desempenho |

**Ordem sugerida:** G1 → G2 → G3 → G4. Medir, ganhar tempo, e então gastar o
tempo ganho no que mais aparece: céu, fumaça e marcas de pneu.

---

## Fontes

- [Lou's Pseudo 3D Page (Louis Gorenfeld)](https://www.extentofthejam.com/pseudo/): estradas pseudo‑3D e sprites escalados de fliperama
- [How to build a racing game (Code Incomplete)](https://codeincomplete.com/articles/javascript-racer-v1-straight)
- [Sprite Scaling (Giant Bomb)](https://giantbomb.com/wiki/Concepts/Sprite_Scaling)
- [Asset placement in a pseudo‑3D world (Game Developer)](https://www.gamedeveloper.com/design/asset-placement-in-a-pseudo-3d-world-tricks-of-the-trade)
- [PyxelRoadDemo (GitHub)](https://github.com/ChazyChazZz/PyxelRoadDemo)
- [DMA & throughput optimization para telas TFT (Applied EE)](https://applied-ee.github.io/embedded/docs/screens-displays/tft-color-displays/dma-and-performance/)
- [ESP32‑S3 com LovyanGFX: buffer duplo (fórum LVGL)](https://forum.lvgl.io/t/esp32s3-with-lovyangfx-double-buffer-with-direct-render-mode/17929)
- [ESP32 320×480 low FPS animating (fórum LVGL)](https://forum.lvgl.io/t/esp32-320x480-low-fps-animating/11799)
- [DMA Framebuffer (fórum LVGL)](https://forum.lvgl.io/t/dma-framebuffer/13608)
- [ESP32‑S3 DMA com PSRAM (esp32.com)](https://esp32.com/viewtopic.php?p=151537)
- [Ordered dithering (Wikipedia)](https://en.wikipedia.org/wiki/Ordered_dithering)
- [Dithering para RGB565 no Chromium](https://chromium.googlesource.com/chromium/src.git/+/fafff21/ui/android/texture_compressor/dither.rs)
- [Do design à tela de 16 bits (MicroEJ)](https://docs.microej.com/en/latest/Trainings/trainingColorDisplayConsiderations.html)
