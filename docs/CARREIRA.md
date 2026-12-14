# DRIFT KING — Plano do Modo Carreira

**Ideia central:** você chega à cidade com um carrinho fraco e vai subindo uma
lista de 10 rivais, a **Lista dos Reis**. Cada vez que **vence um rival, ganha
o carro dele**, com a pintura e as peças que ele usava. Quem derrota o nº 1
vira o **Drift King**.

A referência é a estrutura de "lista de rivais + ganhar o carro do rival" dos
jogos de corrida de rua, como o *Need for Speed: Most Wanted* (2005), em que
quem vence um rival da lista pode pegar o carro dele. Aqui a ideia é adaptada
e com regras próprias. Os rivais, os nomes e os carros são **originais**, e a
recompensa é **garantida**: vencer o rival sempre dá o carro dele, sem sorteio.

Pré‑requisitos de outros planos:
[ROADMAP.md](ROADMAP.md) (mapas, menus, salvamento),
[MECANICAS.md](MECANICAS.md) (IA, tandem, pressão, juiz) e
[CARROS.md](CARROS.md) (os carros dos rivais).

---

## 1. Ciclo do jogo

```
 eventos da liga ──► ganha REP + créditos ──► cumpre os requisitos do rival
        ▲                                               │
        │                                               ▼
 melhora o carro ◄── ganha o CARRO do rival ◄── vence a BATALHA DO RIVAL
 na garagem          + 1 ficha de prêmio          (2 ou 3 rodadas)
```

1. **Eventos** (corridas, drift attack, zonas de drift, desafios) dão
   **REP** (reputação) e **créditos**.
2. Cada rival exige um mínimo de REP e alguns **feitos** para aceitar o
   desafio. Os feitos são objetivos com a cara dele, por exemplo "50.000 pontos
   de drift na Serra".
3. A **Batalha do Rival** tem 2 ou 3 rodadas em formatos diferentes. Vence quem
   ganhar a maioria.
4. **Vitória:** o carro do rival vai para a sua garagem, e você ganha créditos e
   escolhe **1 de 3 fichas de prêmio** (peça, pintura exclusiva ou bônus de REP).
5. O próximo rival da lista é liberado. Ele é mais forte e tem um carro de
   classe mais alta.

O ritmo vem daí: o carro que você ganha é quase sempre o melhor carro para
enfrentar o próximo rival. Ganhar um rival é ao mesmo tempo **troféu** e
**upgrade**.

---

## 2. A Lista dos Reis

Classes de desempenho: **D → C → B → A → S**. Cada carro tem um índice de
desempenho (ID, de 100 a 999) calculado pelo `CarSpec`, e os eventos podem
limitar a classe.

| # | Rival | Personalidade | Casa (mapa) | Batalha (rodadas) | Carro (ver CARROS.md) | Classe |
|---|---|---|---|---|---|---|
| 10 | **Duda "Careca"** | novato falastrão, freia tarde e erra muito | Pôr do Sol | Corrida · Drift Attack | Lince S | D |
| 9 | **Mika Sato** | estilosa, ângulo alto, pouca velocidade | Pôr do Sol | Drift Attack · Tandem | Kitsune G | D |
| 8 | **Barbosa "Daimyo"** | pesado e constante, nunca bate | Porto | Corrida · Time Attack | Daimyo X | C |
| 7 | **Iara Vento** | mestre de tandem, cola no para‑choque | Serra | Tandem · Tandem · Corrida | Lince SX | C |
| 6 | **Theo "Professor" Lange** | técnico, linha perfeita, odeia erro | Cidade Neon | Juiz (competição) · Tandem | Toro E3 | B |
| 5 | **Nina Raio** | agressiva na reta, usa nitro no limite | Deserto | Corrida com nitro · Pressão | Kumo R | B |
| 4 | **Kenji Mori** | lenda do touge, desce à noite sem errar | Monte Kiri (touge) | Batalha de touge (descida) · Tandem · Pressão | Raijin 7 | A |
| 3 | **Tom "Orca"** | velocidade pura, defende posição | Porto | Corrida · Corrida · Drift Attack | Orca 4 | A |
| 2 | **Rex Bisão** | força bruta, fumaça infinita | Gelo | Drift Attack · Pressão · Corrida | Bisão GT | S |
| 1 | **O Rei** | completo; muda de estilo a cada rodada | Cidade Neon | Corrida · Tandem · Pressão (melhor de 3) | Fera V8 | S |

Você começa com o **Pardal R** (classe D), um hatch leve de tração traseira.

### Requisitos para desafiar

| Rival | REP mínima | Feitos (exemplos) |
|---|---|---|
| 10 | 500 | vencer 2 eventos da Liga Novato |
| 9 | 1.200 | 1 combo de 5.000 pontos; 3 estrelas em uma zona de drift |
| 8 | 2.500 | vencer uma corrida no Porto; 1 volta sem tocar na grama |
| 7 | 4.000 | 10 s de proximidade em tandem contra o fantasma; 3 transições num combo |
| 6 | 6.500 | nota de juiz ≥ 70; acertar 5 clipping points seguidos |
| 5 | 9.000 | vencer usando nitro 3 vezes; 1 drift de 300 m no Deserto |
| 4 | 13.000 | 20.000 pontos numa descida do Monte Kiri à noite |
| 3 | 18.000 | vencer 3 corridas de classe A |
| 2 | 24.000 | combo ×8 no Gelo; vencer uma pressão sem perder 50% da barra |
| 1 | 32.000 | todos os rivais vencidos; 30 estrelas no total |

### Apresentação dos rivais

- **No M5Stick:** a cena da tela de loading vira a **tela de desafio**: o carro
  do rival girando em 3D, nome, nº da lista, classe e a frase de provocação.
- **No celular:** ficha do rival (personalidade, recordes, rodadas da
  batalha), os requisitos com check ✓ e o botão **DESAFIAR**.
- **Depois de vencer:** uma animação curta do carro "trocando de dono" (a
  pintura do rival vira a sua) e o rival risca o nome dele na lista.

---

## 3. A Batalha do Rival

- **2 ou 3 rodadas** em formatos diferentes, na casa do rival. Vence quem
  ganhar a maioria.
- **Formatos** (detalhes em MECANICAS.md): Corrida, Corrida com nitro, Drift
  Attack, Time Attack, Tandem, Juiz (nota de Linha/Ângulo/Estilo) e Pressão
  (barra que cai para quem fica atrás).
- O rival usa o **próprio carro** com a IA ajustada à personalidade (ângulo
  preferido, agressividade, chance de erro).
- **Perdeu?** Pode tentar de novo na hora, sem custo. Depois de 3 derrotas
  seguidas, o rival erra um pouco mais (equilíbrio por comportamento, não por
  velocidade) e o celular mostra uma dica do ponto fraco dele.
- **Não dá para trocar de carro no meio da batalha.** Escolher o carro certo
  para os formatos do rival faz parte da estratégia.

---

## 4. Eventos da liga (onde se ganha REP)

Cada rival tem uma **liga** com 4 a 6 eventos nos mapas já liberados:

| Tipo | REP | Créditos | Estrelas |
|---|---|---|---|
| Corrida (3 a 5 IA) | 1º: 300 · 2º: 150 · 3º: 80 | sim | posição |
| Drift Attack | por pontos | sim | metas de pontos |
| Zona de drift | por pontos | pouco | 1/2/3 estrelas |
| Desafio de gymkhana | fixo | pouco | 1/2/3 estrelas |
| Tandem contra fantasma | por proximidade | sim | proximidade média |

- **Repetir eventos** rende 50% da REP, para não travar o progresso de ninguém.
- **Eventos com limite de classe** obrigam a usar carros diferentes da
  garagem, inclusive os que você ganhou.
- **Estrelas** somadas destravam pinturas e o requisito final (30 estrelas).

---

## 5. Garagem e economia

- **Garagem:** todos os carros ganhos, cada um com peças e pintura próprias.
  A tela de loading 3D vira o showroom: girar o carro e trocar a cor pelo
  celular.
- **Créditos** compram:
  - **Peças** (motor, turbo, pneus, suspensão, ângulo de esterço, diferencial),
    em 3 níveis por peça. Cada peça sobe o ID do carro, sem passar da classe
    seguinte.
  - **Pinturas e vinis** (cores, faixas, padrão bicolor).
- **Carros de rival vêm preparados:** já com as peças e a pintura do rival.
  Vender um carro devolve 50% do valor das peças, mas o carro de um rival não
  pode ser vendido.
- **Ficha de prêmio** (1 de 3, escolha depois de vencer o rival):
  - peça de nível 3 para o carro ganho;
  - pintura exclusiva do rival em outro carro;
  - +20% de REP nos próximos 3 eventos.

---

## 6. Depois do Rei

- **Coroa defendida:** os rivais vencidos voltam em **revanches** com IA mais
  forte e um carro de classe acima. Vencer a revanche libera a **versão "Lenda"**
  do carro deles (pintura dourada e preparação máxima).
- **Desafios do Rei:** recordes por mapa contra o fantasma do Rei.
- **Nova Coroa+:** recomeçar a lista mantendo a garagem, com rivais mais
  difíceis.

---

## 7. História (curta)

Contada em 1 ou 2 cartões de texto no celular antes de cada rival; o M5Stick
mostra a tela de desafio.

- **Abertura:** você chega à cidade com o Pardal R, um hatch que ninguém leva a
  sério. A cidade tem uma Lista dos Reis, e quem está no topo nunca perdeu um
  duelo na Cidade Neon.
- **Meio:** cada rival tem uma frase de provocação antes e uma frase de respeito
  depois ("Cuida bem dele. Ele gosta de 40 graus.").
- **Fim:** vencer o Rei. A Lista passa a ter o **seu** nome no nº 1 e o
  Pardal R ganha uma pintura dourada.

---

## 8. Dados e salvamento

Tudo cabe em menos de 256 bytes no `Preferences` do ESP32:

```cpp
struct CareerSave {
  uint8_t  version;
  uint16_t rivalsBeaten;     // bit i = rival i vencido
  uint32_t rep;
  uint32_t credits;
  uint16_t carsOwned;        // bit i = carro i na garagem
  uint8_t  parts[12][6];     // nível 0..3 de cada peça, por carro
  uint8_t  paint[12][3];     // cor da carroceria, cor do vinil, padrão
  uint8_t  stars[64];        // estrelas por evento (2 bits cada, compactar)
  uint16_t feats;            // feitos cumpridos
  uint8_t  currentCar;
};
```

Os rivais, eventos e requisitos ficam numa tabela `const` no firmware, e a
progressão é só o bitmask acima. É fácil de testar no simulador e de rebalancear.

**Como ficou (Parte 10, v0.11):** `DriftKing/career.h` e `career.cpp`. O
`CareerSave` real tem 324 bytes (chave `cr1` no `Preferences`): carro atual,
rivais vencidos, carros na garagem, REP, créditos, eventos vencidos e as
estrelas de cada um, derrotas por rival (com 3 derrotas o rival erra mais e
aparece uma dica), peças (6 por carro, nível 0 a 3) e a pintura de cada carro,
a ficha de prêmio pendente, o bônus de +20% de REP e os capítulos da história
já lidos. Só o **#10 Duda** é jogável: a liga dele tem 4 eventos (Racha do Pôr
do Sol, Drift Attack na Orla, Trem da Grade Neon e Copa Classe D no Porto), e
a batalha é de 3 rodadas (corrida no Pôr do Sol, drift na Orla e desempate na
Zigue‑Zague). Para desafiá‑lo: 1.000 de REP e 3 eventos da liga vencidos.
Vencendo, o **Lince S** vai para a garagem com a pintura amarela e preta do
Duda e peças nível 1, mais créditos, REP e uma ficha de prêmio (+1.500
créditos, +20% de REP nos 3 eventos seguintes, ou motor nível 3 no carro
ganho). Os outros 9 rivais aparecem na lista com nome, carro e requisitos, e
a batalha deles chega nas Partes 11 a 13.

O **índice de desempenho** (ID) de cada carro sai do `CarSpec` com as peças:
D abaixo de 300, C até 399, B até 499, A até 589 e S a partir de 590. Peças
custam 800, 1.800 e 3.500 créditos por nível, e uma peça que levaria o carro
para além da classe seguinte é recusada. Pintura custa 300.

No simulador, o piloto automático parte de uma carreira nova com o Pardal R,
vence a liga (Racha, Drift Attack com 2 estrelas, Trem), perde a primeira
rodada para o Duda, vence as outras duas, ganha o Lince S e corre com ele, em
cerca de 15 minutos de corrida. O save é gravado e relido igual.

---

**Parte 11 (v0.12), C6:** mais três rivais jogáveis, cada um com uma liga de 4
eventos (os eventos 4 a 15) e dois **feitos**:

| Rival | Batalha | Liga | REP / vitórias | Feitos |
|---|---|---|---|---|
| #9 Mika Sato (Kitsune G) | Drift Orla · Tandem Festival · desempate Drift Grade Neon | Drift Attack no Festival, Tandem na Orla, Trem da Garagem, Copa Classe D no Festival | 1.200 / 2 | combo de 5.000; 3 estrelas numa zona |
| #8 Barbosa (Daimyo X) | Corrida Porto · Contrarrelógio Pôr do Sol (2:04) · desempate Corrida Zigue‑Zague | Racha no Porto, Contrarrelógio no Pôr do Sol, Drift Attack na Grade Neon, Copa Classe C na Zigue‑Zague | 2.500 / 2 | vencer no Porto; volta sem grama |
| #7 Iara Vento (Lince SX) | Tandem Orla · Tandem Monte Kiri · Corrida Zigue‑Zague | Tandem no Festival, Touge no Monte Kiri, Drift Attack no Monte Kiri, Racha da Zigue‑Zague | 4.000 / 2 | 10 s colado num tandem; 3 transições num combo |

Formatos novos: `CF_TANDEM`, `CF_TOUGE` (duelos de 2 baterias contra 1 rival)
e `CF_TIME` (sozinho contra o relógio: estrelas por tempo, ou o tempo do rival
na batalha). Duelo vencido = 3 estrelas (2 se precisou de MAIS UMA). Os
feitos são lidos das estatísticas da corrida (`Game::RunStats`: maior combo,
melhor zona, mais transições num combo, voltas sem grama, segundos colado no
líder) e ficam em `CareerSave::feats`, que ocupa 2 bytes de enchimento: o save
continua com 324 bytes e um save da Parte 10 abre igual. No celular, a ficha do
rival lista os feitos com ✓/✗, e um feito novo aparece como aviso.

No simulador, o piloto automático parte de uma carreira nova e vence Duda (19
min), Mika (13 min), Barbosa (11 min) e Iara (10 min), sempre usando o melhor
carro da garagem que o evento permite. Isso dá cerca de 55 minutos e 30
estrelas.

**Parte 13 (v1.0), C7:** os rivais #6 a #1 e **O Rei**, cada um com uma liga
de 4 eventos (os eventos 16 a 39) nos mapas do Interior e nos touges novos:

| Rival | Batalha | Liga | REP / vitórias | Feitos |
|---|---|---|---|---|
| #6 Theo Lange (Toro E3) | Tandem Aeroporto · Drift Grade Neon · desempate Tandem Orla | Tandem no Aeroporto, Drift Attack no Aeroporto, Trem do Lago Congelado, Copa Classe C no Canavial | 6.500 / 2 | nota de juiz 70; 5 clipping points seguidos |
| #5 Nina Raio (Kumo R) | Corrida Deserto · Pressão Canavial · desempate Corrida Turnpike | Racha no Deserto, Pressão no Canavial, Drift Attack na Garagem, Copa Classe B no Pátio | 9.000 / 2 | vencer usando nitro 3 vezes; 1 drift de 300 m |
| #4 Kenji Mori (Raijin 7) | Touge Monte Kiri · Tandem Iroha Duplo · Pressão Turnpike | Touge no Iroha, Descida noturna do Kiri, Tandem nas Sete Curvas, Pressão na Turnpike | 13.000 / 2 | 16.000 pontos numa descida do Monte Kiri |
| #3 Tom Orca (Orca 4) | Corrida Porto · Corrida Pátio · Drift Aeroporto | Copa Classe A no Porto, na Turnpike e no Pátio, Drift Attack no Passo Velho | 18.000 / 2 | vencer 3 corridas com um carro classe A |
| #2 Rex Bisão (Bisão GT) | Drift Lago Congelado · Pressão Deserto · Corrida Canavial | Drift Attack no Lago, Pressão no Deserto, Trem do Iroha, Racha no Canavial | 24.000 / 2 | combo ×4,5 no Lago; vencer uma pressão sem perder 50% da barra |
| #1 O Rei (Fera V8) | Corrida Turnpike · Tandem Iroha Duplo · Pressão Zigue‑Zague (melhor de 3) | Racha na Turnpike, Tandem no Iroha, Pressão na Zigue‑Zague, Drift Attack nas Sete Curvas | 32.000 / 2 | todos os rivais vencidos; 30 estrelas |

Mudanças em relação ao plano: o multiplicador do combo vai até ×5, por isso o
"combo ×8 no Gelo" virou **×4,5 no Lago Congelado**; os 20.000 pontos no Monte
Kiri viraram **16.000** (o piloto automático faz de 15 a 23 mil); e o drift de
300 m vale em qualquer mapa (a Garagem Espiral é onde ele sai). As ligas a
partir do Theo pagam mais REP e créditos (×1,25 no Theo até ×2,5 no Rei), para
que a REP pedida no topo venha em poucos eventos. As vitórias com carro classe
A ficam contadas no save (`aWins`, num byte de enchimento: o save continua com
400 bytes). Depois do Rei, o celular mostra o cartão **O NOVO REI** (bit 11 da
história) e o M5Stick toca o tema **"Coroa"**.

No simulador, o bot parte de uma carreira nova com o Pardal R e vence os dez
rivais na primeira tentativa: Duda 19 min, Mika 13, Barbosa 8, Iara 9, Theo
11, Nina 10, Kenji 15, Orca 37, Rex 25 e **O Rei 37**, em 188 minutos de
corrida, com 90 estrelas, os 14 feitos e 11 carros na garagem. Um rival que
levar mais de 45 minutos derruba o teste.

## 9. Etapas de implementação

| # | Etapa | Depende de | Pronto quando |
|---|---|---|---|
| C1 | Tabelas (rivais, eventos, requisitos) + `CareerSave` + salvar/carregar | ROADMAP 1.6 | simulador cria, salva e recarrega uma carreira |
| C2 | Menu da carreira no celular + tela de desafio 3D no M5Stick | ROADMAP 1.5 | ver a lista, os requisitos e o rival girando |
| C3 | Eventos da liga com REP, créditos e estrelas | modos (ROADMAP Fase 3) | liga do rival 10 completa |
| C4 | **Batalha do rival + ganhar o carro dele** | IA (MECANICAS M8) + carros (CARROS K2) | vencer o rival 10 e dirigir o Lince S |
| C5 | Garagem, peças e pinturas | CARROS K3 | comprar peças e ver o ID subir |
| C6 | Rivais 9 a 7 (tandem) | MECANICAS M9 | 4 rivais jogáveis |
| C7 | Rivais 6 a 1 (juiz, nitro, pressão) + Rei | MECANICAS M9/M10 + mapas | carreira completa — feito na Parte 13 |
| C8 | Pós‑jogo: revanches, versões Lenda, Nova Coroa+ | C7 | **Feito (Parte 15).** Depois do Rei, revanche contra qualquer rival no melhor dele (mais ritmo, menos erros, alvo de tempo 4% menor); vencer dá a versão **Lenda** do carro dele (dourado, todas as peças no nível 3, +4.000 créditos). **Nova Coroa+** (até +9): a Lista dos Reis de novo, com garagem, peças, estrelas, feitos e maestria; ligas e vitórias zeradas, rivais +2% de ritmo e menos erros por nível, prêmios ×(1 + 0,25 por nível). O save continua com 400 bytes (os 3 bytes livres viraram as revanches e o nível) |

**Teste no simulador:** um "jogador bot" percorre a carreira inteira com
habilidade média, e o tempo até cada rival é medido. A meta é de 15 a 30 minutos
por rival, sem nenhum muro de progressão (REP sempre alcançável repetindo
eventos).

---

## Fontes

- [Need for Speed: Most Wanted – modos de jogo (StrategyWiki)](https://www.strategywiki.org/wiki/Need_for_Speed:_Most_Wanted/Game_modes)
- [Need for Speed: Most Wanted – marcadores (NFS Wiki)](https://nfs.fandom.com/wiki/Need_for_Speed:_Most_Wanted_(2005)/Markers)
- [Need for Speed: Most Wanted (Giant Bomb)](https://giantbomb.com/wiki/Games/Need_for_Speed_Most_Wanted)
- [Need for Speed: Most Wanted – desbloqueáveis (CheatCC)](https://cheatcc.com/articles/need-for-speed-most-wanted-cheats-codes-cheat-codes-walkthrough-guide-faq-unlockables-for-playstation-2-ps2-psx2/)
- [Need for Speed: Most Wanted – personagens (TV Tropes)](https://tvtropes.org/pmwiki/pmwiki.php/Characters/NeedForSpeedMostWanted)
