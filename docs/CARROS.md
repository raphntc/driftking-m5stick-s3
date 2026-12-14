# DRIFT KING — Plano de modelagem dos carros

**Objetivo:** ter de 11 a 12 carros diferentes (o do jogador e um por rival da
[carreira](CARREIRA.md)), todos no **mesmo padrão** do carro atual: low‑poly,
facetado, montado por **seções transversais** (loft) e desenhado pelo nosso
renderizador por software.

Os carros são **originais**: cada um é inspirado num **arquétipo** de carro de
drift (o tipo de carroceria, as proporções, o estilo da época), sem marca,
logotipo, nome ou cópia de um modelo real. Assim o jogo fica livre de
problemas de licença, e a silhueta ainda lembra o tipo de carro que a galera do
drift conhece.

---

## 1. Pesquisa: os carros de drift mais usados

| Arquétipo real (referência) | Por que é de drift | Traço de silhueta |
|---|---|---|
| Cupê compacto japonês anos 90 (família S13/S14/S15) | a plataforma mais usada do drift: leve, tração traseira, pronta para drift | capô longo, traseira curta, notchback, linhas retas |
| Fastback com faróis escamoteáveis (180SX/240SX) | mesma base do anterior | perfil fastback, frente baixa com faróis que levantam |
| Hatch/cupê leve anos 80 (AE86) | leve e equilibrado, exige técnica | caixa reta, vidros grandes, faróis escamoteáveis |
| Cupê rotativo curvilíneo anos 90 (RX‑7 FD) | ícone, motor rotativo, ótima dirigibilidade | baixo, curvas suaves, teto em "bolha dupla", faróis escamoteáveis |
| Cupê/sedã europeu de 3 volumes (BMW E36/E46) | barato para começar, boa resposta | três volumes, faróis duplos, linhas retas |
| Sedã de luxo japonês de 4 portas (JZX100) | pesado, mas forte com preparação | longo, 4 portas, teto alto |
| GT curvilíneo anos 90 com aerofólio em arco (Supra Mk IV) | presente na Formula Drift | arredondado, aerofólio alto em arco |
| GT japonês dos anos 90, quadradão (Skyline) | clássico de rua | cupê reto e pesado, lanternas redondas |
| Muscle car fastback (Mustang RTR) | carro do campeão da Formula Drift 2025 | capô muito longo, fastback, lanternas em barras verticais |
| Cupê compacto moderno (GR86/BRZ) | presente na Formula Drift | baixo, compacto, vincos marcados |
| Esportivo moderno de motor dianteiro e largo (Corvette, Nissan Z) | presentes na Formula Drift | muito largo e baixo, capô longo |

### Traços de carro de drift que funcionam em 240×135

O que faz um carro **parecer de drift** mesmo pequeno na tela:

1. **Stance:** carroceria baixa, rodas rentes ao para‑lama, **cambagem**
   negativa na dianteira (roda inclinada).
2. **Alargadores (overfenders):** caixas de roda salientes e quadradas.
3. **Aerofólio:** GT alto, *ducktail* (rabo de pato) ou em arco.
4. **Kit aerodinâmico:** lábio/splitter dianteiro, saias laterais, difusor.
5. **Faróis característicos:** escamoteáveis (que levantam), redondos duplos ou
   em barra.
6. **Pintura:** duas cores fortes, faixas, número na porta (como bloco de cor).
7. **Detalhes de cor:** gancho de reboque colorido, rodas de cor contrastante.

### Regras de modelagem low‑poly (da pesquisa)

- Gastar polígonos só no que define a **silhueta** e está sempre visível;
  apagar detalhes pequenos. Na distância de jogo, ninguém vê detalhe.
- Silhueta expressiva e formas simples se destacam do cenário sem pesar.
- Exagerar as proporções (estilizado) em vez de copiar a realidade.

---

## 2. O padrão (como o carro atual é feito)

O carro de hoje (`render3d.cpp`) é:

- **8 seções transversais** ao longo do carro (nariz → traseira). Cada seção é
  um octógono com: altura da base, largura, altura do ombro, altura e largura do
  teto.
- **Faixas** entre seções com material por faixa: carroceria, vinil, vidro e
  fundo escuro.
- **Tampas** no nariz e na traseira, quadrados de faróis e lanternas
  (emissivos).
- **4 rodas** de 10 lados com aro de 5 raios; as dianteiras esterçam.
- **Aerofólio** de caixa com suportes.
- ~**350 triângulos**, sombreamento facetado, luzes relativas à câmera.

O plano mantém esse padrão e o transforma num **gerador paramétrico**: cada
carro vira uma **ficha de dados**, e o mesmo código monta todos.

---

## 3. Ficha de um carro (`CarModel`)

```cpp
struct Section { float x, w, ys, yr, wr, yb; };  // igual ao de hoje

enum Roof   : uint8_t { ROOF_COUPE, ROOF_FASTBACK, ROOF_HATCH, ROOF_SEDAN };
enum Lights : uint8_t { L_FIXED, L_POPUP, L_ROUND2, L_BAR };
enum Tail   : uint8_t { T_STRIP, T_ROUND2, T_VBARS };
enum Wing   : uint8_t { W_NONE, W_DUCKTAIL, W_GT, W_HOOP };

struct CarModel {
  const char* name;
  Section sec[10]; uint8_t nsec;   // até 10 seções
  float wheelbase, track;          // entre-eixos, bitola
  float wheelR, wheelW;            // raio e largura do pneu
  float camberF;                   // cambagem dianteira (rad)
  float rideH;                     // altura do chão
  float fenderFlare;               // alargador (0 = nenhum)
  Roof roof; Lights lights; Tail tail; Wing wing;
  bool splitter, skirts, diffuser;
  uint8_t rimStyle;                // 5 raios, malha, disco
  CarSpec spec;                    // física: potência, peso, aderência...
};
```

### Novas peças do gerador

| Peça | Como fazer no padrão | Custo (triângulos) |
|---|---|---|
| **Alargadores** | 2 quadriláteros salientes acima de cada roda (topo e lateral), em `M_BODY` | +16 |
| **Faróis escamoteáveis** | caixinha que gira de deitada para em pé ao acender (animação) | +12 |
| **Faróis redondos duplos** | 2 octógonos pequenos emissivos por lado | +16 |
| **Lanternas em barras** | 3 quadriláteros verticais por lado | +12 |
| **Aerofólio ducktail** | as 2 últimas seções com `yr` levantado na borda | 0 |
| **Aerofólio em arco** | 3 segmentos curvos e 2 pernas | +20 |
| **Splitter/saias/difusor** | 1 quadrilátero escuro cada, um pouco para fora | +6 cada |
| **Cambagem** | girar o anel da roda dianteira em torno do eixo longitudinal | 0 |
| **Aro de malha** | 10 raios alternados | 0 (troca de material) |
| **4 portas** | 1 linha escura vertical (2 triângulos finos) na lateral | +4 |

O orçamento de triângulos fica igual: **≤ 420 por carro** (LOD0).

### Nível de detalhe (LOD)

Com até 6 carros na pista é preciso poupar:

| LOD | Quando | Conteúdo | Triângulos |
|---|---|---|---|
| 0 | jogador e carros a < 60 unidades | tudo | 300–420 |
| 1 | 60–160 | 5 seções, rodas de 6 lados sem aro, sem aerofólio fino | ~110 |
| 2 | > 160 | caixa com teto, 4 rodas quadradas, faróis/lanternas | ~30 |

A malha de cada modelo e LOD é gerada **uma vez** e guardada (cerca de 13 KB
no LOD0). Os carros da corrida atual ficam na RAM, e os outros são gerados de
novo quando necessário.

---

## 4. Os carros do jogo

Todos originais, cada um com seu arquétipo e no mesmo padrão:

| Carro | Arquétipo | Silhueta (o que muda nas seções) | Peças marcantes | Classe | Dono |
|---|---|---|---|---|---|
| **Pardal R** | hatch leve anos 80 | curto (3,9), caixa reta, teto alto e longo até a traseira (hatch) | faróis escamoteáveis, aro de malha, sem aerofólio | D | jogador |
| **Lince S** | cupê compacto anos 90 notchback | capô longo, teto curto no meio, porta‑malas curto | faróis fixos finos, ducktail, saias | D | #10 Duda |
| **Kitsune G** | cupê compacto moderno | baixo, vincos, teto curto e caído | splitter, difusor, rodas contrastantes | D | #9 Mika |
| **Daimyo X** | sedã de luxo 4 portas | longo (4,8), teto alto, 3 volumes | 4 portas, faróis fixos largos, aerofólio GT discreto | C | #8 Barbosa |
| **Lince SX** | fastback anos 90 | mesmo chassi do Lince S, teto caindo até a traseira | faróis escamoteáveis, alargadores pequenos | C | #7 Iara |
| **Toro E3** | cupê europeu 3 volumes | reto, teto mais alto, traseira alta | faróis redondos duplos, lanternas em faixa | B | #6 Theo |
| **Kumo R** | GT japonês anos 90 quadradão | largo, reto, pesado | lanternas redondas duplas, alargadores, aerofólio GT | B | #5 Nina |
| **Raijin 7** | cupê curvilíneo rotativo | muito baixo, seções arredondadas (mais lados), teto em bolha dupla | escamoteáveis, aerofólio em arco baixo | A | #4 Kenji |
| **Orca 4** | GT curvilíneo anos 90 | arredondado, traseira alta e larga | aerofólio em arco alto | A | #3 Tom |
| **Bisão GT** | muscle fastback | capô muito longo (60% do carro), fastback | lanternas em barras verticais, splitter grande | S | #2 Rex |
| **Fera V8** | esportivo moderno largo | o mais largo e baixo, capô longo, cabine recuada | alargadores largos, aerofólio GT alto, difusor | S | #1 O Rei |

### Proporções de partida (unidades da malha, carro de hoje ≈ 4,15 de comprimento)

| Carro | Compr. | Largura | Altura do teto | Início/fim do teto (x) | Entre‑eixos |
|---|---|---|---|---|---|
| Pardal R | 3,9 | 1,66 | 1,16 | +0,3 / −1,7 (hatch) | 2,3 |
| Lince S | 4,3 | 1,72 | 1,06 | +0,1 / −0,8 | 2,5 |
| Kitsune G | 4,2 | 1,76 | 1,02 | 0,0 / −0,9 | 2,5 |
| Daimyo X | 4,8 | 1,76 | 1,12 | +0,3 / −1,1 | 2,8 |
| Lince SX | 4,4 | 1,72 | 1,04 | +0,1 / −1,8 (fastback) | 2,5 |
| Toro E3 | 4,4 | 1,70 | 1,10 | +0,2 / −0,9 | 2,7 |
| Kumo R | 4,5 | 1,76 | 1,08 | 0,0 / −1,0 | 2,6 |
| Raijin 7 | 4,3 | 1,76 | 0,98 | −0,1 / −1,2 | 2,4 |
| Orca 4 | 4,5 | 1,82 | 1,04 | 0,0 / −1,2 | 2,6 |
| Bisão GT | 4,8 | 1,90 | 1,06 | −0,4 / −2,0 (fastback) | 2,8 |
| Fera V8 | 4,6 | 2,00 | 0,96 | −0,5 / −1,6 | 2,7 |

Esses números são de partida. O ajuste final é no **showroom do simulador**
(etapa K1).

---

## 5. Pinturas (no mesmo padrão)

A pintura hoje é "carroceria + vinil". Ela passa a ter **padrões** que dizem
quais faixas e seções recebem a cor do vinil:

| Padrão | Onde vai o vinil |
|---|---|
| Faixa lateral (hoje) | faixas de baixo nas seções do meio |
| Bicolor | metade de baixo do carro inteiro |
| Capô e teto | faixas de cima nas seções do capô e do teto |
| Racing stripes | faixa central de cima (seção dividida em 2 materiais) |
| Frente diferente | as 2 primeiras seções inteiras (para‑choque e capô de outra cor) |
| Número | bloco de cor na porta (2 quadriláteros) |

Cada rival tem uma **pintura assinatura** (cores e padrão). O carro ganho
chega com ela, e o jogador pode trocar pelo celular.

---

## 6. Ferramentas e testes

- **Showroom no simulador** (`sim/showroom.cpp`): desenha todos os carros em 4
  vistas (lado, 3/4 dianteira, traseira e de cima) no tamanho do jogo e
  ampliado 4×, numa folha só (`sim/out_cars/`).
  - Testes automáticos: cada carro tem no máximo 420 triângulos, todos com
    normal para fora, e o carro inteiro cabe nas dimensões da física.
- **Teste de leitura:** a 30 unidades de distância (o carro da frente numa
  corrida, ~40 px de largura), os 11 carros precisam ser distinguíveis só pela
  silhueta. Conferir na folha de traseiras.
- **Medição de desempenho:** tempo de desenho com 6 carros em LOD0, LOD1 e LOD2
  no simulador. No aparelho, medir com o FPS (botão B).
- **Banner e capturas** regeneradas com os carros novos
  (`tools/banner/make_banner.py`).

---

## 7. Etapas

| # | Etapa | Pronto quando |
|---|---|---|
| K1 | `CarModel` + gerador paramétrico, refazendo o carro atual como ficha + showroom no simulador | o carro atual sai idêntico pelo gerador |
| K2 | Peças novas: alargadores, faróis (escamoteáveis, redondos, barras), aerofólios (ducktail, arco), kit, cambagem | showroom mostra todas as peças |
| K3 | 11 carros da tabela + pinturas por padrão | folha do showroom aprovada |
| K4 | LOD 1 e 2 + cache de malha | 6 carros na pista sem cair o FPS |
| K5 | `CarSpec` por carro (potência, peso, aderência, esterço) e o ID de classe | cada carro dirige diferente no simulador |
| K6 | Animações: faróis escamoteáveis levantando, roda dianteira com cambagem, suspensão (rolagem e mergulho na freada) | — |

### Situação (Parte 8)

K1 a K6 estão feitos (o K6, listado também na Parte 14 do plano, ficou pronto aqui). O que ficou diferente do plano:

- O **ducktail** é dado de seção (a última seção com o teto levantado na
  borda), sem tipo próprio; o Lince S usa.
- **LOD**: nível 0 só para o carro do jogador (e o showroom), níveis 1 e 2 para
  os outros carros (a partir de 90 unidades). O cache guarda 2 malhas de nível
  0, 5 de nível 1 e 5 de nível 2, com vértices em ponto fixo (cerca de 38 KB).
- **Racing stripes**: uma faixa estreita sobre o teto e o capô, gerada só nos
  carros que saem de fábrica com elas (Bisão GT); nos outros, o padrão pinta a
  faixa de cima inteira.
- **Pinturas assinatura** e classes: Protótipo DK (C, laranja e ciano), Pardal R
  (D, branco com a metade de baixo preta), Lince S (D, vermelho com faixa
  branca), Kitsune G (D, grafite com capô e teto amarelos), Daimyo X (C, preto
  com faixa dourada), Lince SX (C, verde‑água e branco), Toro E3 (B, branco com
  bloco azul na porta), Kumo R (B, azul com faixa branca), Raijin 7 (A, amarelo
  com a frente preta), Orca 4 (A, branco com faixa vermelha), Bisão GT (S,
  vermelho com racing stripes brancas) e Fera V8 (S, roxo com faixa dourada).
- `CarSpec`: potência, velocidade máxima, aderência, esterço, drift (sobre‑esterço
  e patinada) e massa (para as batidas), todos relativos ao Protótipo (1,0).

K1 a K3 podem ser feitos antes da IA: o jogador já pode escolher o carro no
Drift Solo.

---

## Fontes

- [These are the greatest Japanese drift cars (HotCars)](https://www.hotcars.com/these-are-the-greatest-japanese-drift-cars/)
- [The 101 drift weapons of choice (Speedhunters)](https://www.speedhunters.com/?p=482)
- [Top 10 drift cars of all time, pt. 1 (Speedhunters)](https://www.speedhunters.com/?p=621)
- [Top 10 drift cars of all time, pt. 2 (Speedhunters)](https://www.speedhunters.com/?p=626)
- [14 best drift cars ever made (SlashGear)](https://www.slashgear.com/923878/14-best-drift-cars-ever-made/)
- [10 best JDM drift cars (JDM Buy Sell)](https://www.jdmbuysell.com/blog/10-best-jdm-drift-cars/)
- [Top 10 best drift cars that won't break the bank (TopSpeed)](https://www.topspeed.com/cars/top-10-best-drift-cars-that-won-t-break-the-bank-ar188040.html)
- [Temporada 2025 da Formula Drift (espelho da Wikipedia)](https://wiki.krisyotam.com/content/wikipedia_en_all_nopic_2026-03/2025_Formula_Drift_season)
- [Toyota na Formula Drift Long Beach 2025 (Hypebeast)](https://hypebeast.com/2025/4/toyota-gr86-yuzu-edition-release-info)
- [Lista de pilotos da Formula Drift 2025 (Drifted)](https://www.drifted.com/formula-drift-2025-driver-list-brings-many-unexpected-surprises/)
- [Lista de pilotos da Formula Drift 2026 (Drifted)](https://www.drifted.com/formula-drift-2026-driver-list-brings-exciting-returns-and-disappointments/)
- [Modeling vehicles for AAA games (80 Level)](https://80.lv/articles/modeling-vehicles-for-aaa-games/)
- [Tutorial de Camaro low‑poly no Blender (Envato Tuts+)](https://design.tutsplus.com/tutorials/crea-un-camaro-low-poly-en-blender-parte-1--cms-21730)
- [Low‑poly stylized super car (CGTrader)](https://www.cgtrader.com/3d-models/car/sport-car/low-poly-stylized-super-car-vehicle-game-ready-fbx-obj)
- [Low‑poly retro sports car 02 (CGTrader)](https://cgtrader.com/3d-models/car/antique-car/low-poly-retro-sports-car-02)
