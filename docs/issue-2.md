# Issue #2 — Controle de chefes

O pacote opcional `mmpr.arena` permite controlar chefes em oito encontros da revisão USA. A campanha com um chefe como protagonista continua em aberto.

## Controles e rotinas

Os recursos `boss_p1` e `boss_p2` compartilham o identificador de plugin `mmpr.arena.controller` para impedir a seleção simultânea. Em P1, `arena_frame_begin` lê o botão R antes da emulação. Durante o controle do chefe, preserva Start e os bits dos outros controles. Soltar R devolve a entrada normal ao Ranger e permite que a sequência do chefe continue. Em P2, o callback do mod usa o segundo controle depois do quadro. Ambos verificam o modo de jogo e as entidades ativas.

Os valores abaixo são hexadecimais para tipo e rotina, decimais para os estados de ação. A numeração segue as fases da campanha. O minichefe voador é um encontro adicional da fase 1.

| Fase | Tipo | Rotina | Encontro | Y | B | X | A |
|---|---|---|---|---|---|---|---|
| 1 | $8002 | $02:80B1 | Mirror Maniac | 34 | 26 | — | — |
| 2 | $8030 | $02:8EC0 | Cannon Top | 14 | 16 | 18 | 20 |
| 3 | $8040 | $02:989A | Skelerena | 22 | 18 | 24 | 20 |
| 4 | $8010 | $02:A50A | Magnet Brain | 34 | 36 | — | — |
| 5 | $8050 | $02:B46B | Silver Horns | 24 | 20 | — | — |
| 6 | $8020 | $02:C438 | Main Frame / Meta Brain | 14 | 16 | 18 | 20 |
| 7 | $8060 | $02:D19A | Ivan Ooze | 18 | 20 | — | — |
| 1 | $0090 | $01:F1C1 | Minichefe voador | 14 | 20 | — | — |

### Skelerena

A câmera continua em movimento na neve. O direcional desloca Skelerena em relação à câmera. O mod intervém nos estados 12 e 14 e deixa o jogo executar as sequências de ataque até o fim. Soltar R em P1 devolve a próxima decisão à IA.

#### Como validar o nome e o rio

1. Inicie a fase 3 pela entrada da descida de snowboard. Para testes no depurador, selecione o trecho 8 antes da inicialização da fase. A rotina em `$00:C111` consulta a tabela em `$00:C23C` e grava a fase em `$0394`.
2. Deixe o jogo passar pelos trechos 8, 9 e 10 em sequência. Capture o estado ao entrar na luta. Confira se `$0394` vale 3 e se a entidade `$8040` está ativa.
3. Recarregue esse mesmo estado com os mods desligados, com P1 e com P2. Confira o nome **SKELERENA** junto à barra de vida e o movimento das ondas durante a luta.

O atalho que alterava apenas `$0390` e `$0392` depois de inicializar a fase 1 preservava o nome **MIRROR MANIAC**. Começar diretamente no trecho 10 também deixava o rio com blocos de gráficos incorretos, mesmo com a fase 3 selecionada. Descarte os estados gerados por esse atalho ao comparar a apresentação.

### Minichefe voador

A rotina de entrada em `$01:F1F8` registra em `$0470` a posição da entidade de tipo `$0090`. O código em `src/arena.c` verifica a posição, o tipo, a saúde, o plano e o modo de jogo antes de intervir. O índice da entidade pode variar. Não há alteração permanente na ROM ou estado privado do mod.

| Estado em $0F02,X | Ação |
|---|---|
| 10 | O jogador controla o voo. O temporizador em $0F92,X fica abaixo do limite para ataque automático. |
| 14 | Y inicia uma investida com disparos. A rotina original controla a trajetória e os projéteis. |
| 16 | O jogo traz o chefe de volta e o mod devolve o controle ao jogador quando ele volta à área visível. |
| 20 | B aciona a troca de plano original. |

### Validação

- Execute `python3 tests/check_cheats.py` para testar o pacote com o gerenciador real de mods e memória simulada. O teste cobre seleção, movimento, ataque, retorno, troca de plano, pausa, cooperativo, derrota e desativação.
- Teste local em Snes9x 1.61 via Libretro com a revisão USA e a função C `arena_step` chamada após cada quadro. Os cheats aceleraram o percurso até o encontro. A luta foi retomada sem patches, a partir da entrada do chefe, com comandos simulados. O golpe de P2 reduziu a saúde de P1 de 5 para 4. Em outra tentativa, ataques aéreos de P1 reduziram a saúde do chefe de 20 a 0. A entidade desapareceu e P1 avançou pela fase.
- Para P1, a rotina de entrada foi executada antes de cada quadro no Snes9x. Em testes isolados, o voador e Mirror Maniac atingiram o Ranger e soltar R restaurou o movimento do jogador. As demais arenas foram acessadas diretamente nos testes, sem percorrer a campanha inteira. Foram observados o início e o fim das duas ações em cada uma e dos quatro ataques nos dois encontros fixos. Essa seleção direta de arenas ficou fora do mod.
- Na arena da neve, os quatro comandos de Skelerena foram testados separadamente com P1 e P2. Cada sequência voltou ao estado 12. O deslocamento para a esquerda foi de 80 pixels em 40 quadros. Para os outros sete encontros, o comando Y foi repetido nos dois modos.
- Falta testar o executável Windows com controles físicos. Para repetir, siga o README, confira o retorno após a investida e compare com outra sessão com o mod desligado.

## Notas da investigação inicial

### O que o código confirma

- Em `snesrecomp/runner/src/common_rtl.c`, `RtlRunFrame` separa 12 bits por jogador e preenche `input1_currentState` e `input2_currentState` antes de `run_frame`. O callback dos mods roda depois, em quadros não especulativos. Se a IA escolher uma ação e executá-la no mesmo quadro, será preciso intervir antes dessa decisão.
- Em `src/game_rtl.c`, `GameRunOneFrame` delega a execução ao driver de vídeo e CPU. O mapa em `recomp/symbols.toml` só nomeia RESET e NMI. Ainda não há identificação de rotinas de IA, colisão, criação de inimigos ou ataques.
- O catálogo fornecido sugere os seguintes pontos de partida. Os nomes dos cheats são hipóteses sobre o comportamento dos endereços. Os endereços de CPU abaixo usam o mapeamento LoROM de `rom_identity.txt`.

| Código | Endereço | O que verificar |
|---|---|---|
| 4 | WRAM $7E19F2 | Se muda na seleção de P1 e se é lido na criação do personagem. O único valor fornecido é zero. |
| 0, 2, 37, 38 | WRAM $7E0628, $7E062A, $7E062C, $7E062E | Comparar dano e gasto de poder de P1 e P2. |
| 31 | CPU $03D2A4 e $03D2DD | Comparar golpes que acertam e que passam longe. |
| 25 | CPU $03D332 | Comparar dano em inimigo comum e chefe. |

## Experimento reproduzível

Use a ROM USA verificada e uma compilação com o depurador reverso do framework. Desative os cheats. Salve imediatamente antes de um golpe na primeira luta de chefe. No depurador de `snesrecomp/runner/src/debug_server.c`, use os comandos abaixo para investigar os medidores dos jogadores.

```text
trace_wram_reset
trace_wram 0628 062f
```

Avance um número fixo de quadros sem atacar e grave a resposta JSON de `get_wram_trace` em `parado.json`. Restaure o mesmo estado e contador de quadros, repita os comandos e avance o mesmo número de quadros com um ataque. Salve a segunda resposta em `golpe.json`. Compare com o comando abaixo.

```sh
python3 tools/compare_combat.py parado.json golpe.json
```

A saída mostra a primeira diferença por endereço, PC e largura, com o quadro e os valores anterior e novo em cada captura. O rastreamento registra escritas. Um PC divergente pode representar apenas uma atualização do HUD. Confirme a origem com pontos de parada nos locais de combate da tabela, sem aplicar os patches. Examine os endereços efetivos dos acessos ao alvo e repita a coleta nesses intervalos. Compare também com um golpe que erra. Se a captura estiver truncada, reduza o intervalo ou a quantidade de quadros.

## Critério para avançar

Primeiro, em modo solo, usar o segundo controle para mover o chefe e disparar um ataque já disponível na arena. Confirmar que a IA desse chefe cede o controle, que o golpe termina, que P1 recebe dano e que a luta ainda pode acabar. Repetir com o mod desligado. Jogar a campanha inteira como chefe exige testar separadamente o carregamento de gráficos, as colisões com outros inimigos, a câmera e as transições de fase.

## Análise estática da revisão USA

- Em `$03:81D0`, uma rotina incrementa o valor em `$19F2,X` e volta a zero ao chegar a 12. Em `$03:8E94` há conversões entre dois grupos separados por 6. Isso não demonstra que o campo aceite IDs de chefes. Não usar valores arbitrários como índice.
- Em `$01:8000`, o jogo percorre X de `$08` até `$44` em passos de quatro. A rotina em `$01:8026` trata entradas ativas de `$0F00,X`. O bit alto seleciona o caminho pelo banco 02. As tabelas em `$01:8199` e `$02:8014` fornecem os ponteiros usados na chamada via `$1F00`. A função de cada tipo ainda precisa ser confirmada em execução.
- Em `$03:D328`, o jogo subtrai `$1772,Y` de `$1B32,X`, grava o resultado e, se zerado ou negativo, pode mudar `$0F02,X` para 4. O código 25 torna incondicional o desvio em `$03:D332`. Isso sugere um campo de saúde do alvo.

Para identificar a entidade, inicie a captura antes de o chefe aparecer. Após `trace_wram_reset`, use `trace_wram 0f08 0f47` e `trace_wram 1b3a 1b79`. Salve a resposta de `get_wram_trace` e execute `python3 tools/inspect_entities.py arena.json`. Procure a posição X que surge junto com o chefe e perde saúde quando ele recebe um golpe. O PC indica o bloco registrado pelo depurador. A ferramenta só identifica tipos escritos durante a captura e interpreta ponteiros como candidatos. Confirme o destino em execução antes de alterar o controle. Mantenha a ROM em `rom/mmpr-usa.sfc` e as capturas locais fora do controle de versão.
