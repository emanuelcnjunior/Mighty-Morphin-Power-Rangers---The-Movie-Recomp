# Widescreen experimental

Em **F10 → 16:9 EXPERIMENTAL**, use as setas ou o direcional para ativar o modo na primeira rua da fase 1. O jogo mantém a largura original nos menus e nos outros trechos. Alterar a proporção ou ativar **Preencher tela** desliga o modo experimental. O pacote de texturas HD do renderizador OpenGL só se aplica aos quadros de 256 × 224.

O renderizador gera 342 × 224 pixels, com 43 colunas adicionais de cada lado. A correção de proporção do SNES resulta em aproximadamente 16:9. A câmera, os limites de combate e a ativação de inimigos continuam sob controle do jogo. Um inimigo pode aparecer apenas ao entrar na região original.

## Como conferir

1. Abra a primeira rua e compare a vitrine e a árvore com a opção ligada e desligada.
2. Caminhe até a placa da loja. Confira se as colunas laterais acompanham a rolagem sem buracos.
3. Confira a barra de energia e o placar com um e dois jogadores. Abra o F10, volte para 4:3 e retome a partida.
4. Teste a transição de trecho, a carga de estado e o retorno ao título.

O teste `presentation` compara a área central de dois quadros sintéticos e verifica a leitura de blocos do mapa nas margens. Para ampliar a cobertura, ainda é preciso mapear as demais fases e validar as transições e arenas, em especial o rio da fase 3.

## Comparação com a ROM local

Na compilação de desenvolvimento, execute o jogo duas vezes com `--no-launcher --script tests/street.script`. Use o mesmo arquivo de configuração, com `IgnoreAspectRatio = 0`, primeiro com `Widescreen = 0` e depois com `Widescreen = 1`. Desative a interpolação de quadros. Para cada execução, defina `SNESRECOMP_SCREENSHOT_DIR` com o caminho absoluto de uma pasta vazia diferente dentro de `build/`. Defina `SNESRECOMP_SCREENSHOT_FROM=1600` e `SNESRECOMP_SCREENSHOT_TO=1720`.

Execute `python tests/check_widescreen.py build/normal build/wide` com as duas pastas usadas. O teste compara os pixels centrais e verifica se as duas margens têm conteúdo. A continuidade do cenário ainda exige inspeção visual. Mantenha as capturas locais fora do Git.
