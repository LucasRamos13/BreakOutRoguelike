# BreakOut Roguelike

Um Breakout com progressão de roguelike, escrito em C com [raylib](https://www.raylib.com). Fiz o jogo em um fim de
semana para a disciplina **Introdução à Programação**.

## O que tem

- Mapa de fases com quatro níveis, carregados de arquivos texto em `resources/Stages/`, e um chefe.
- Sistema de vidas, efeitos sonoros e três trilhas de música.
- Salvar e continuar uma partida, ranking com os 5 melhores e tela de configurações (resolução, controle por
  mouse, música, sons e tela cheia).
- Transições animadas entre telas.

## Tecnologias

C (C99) e raylib 4.2.

## Como compilar

Com a raylib 4.2 instalada:

```bash
make PLATFORM=PLATFORM_DESKTOP RAYLIB_PATH=/caminho/para/raylib
./game
```

No Windows, o `Makefile` segue o template da raylib (w64devkit / MinGW).

## Minha contribuição

Projeto individual: código, design das fases, arte e efeitos sonoros, todos feitos por mim.

## Estado

Concluído como trabalho acadêmico. Pontos que eu melhoraria: dividir o `main.c` (~73 KB) em módulos e reduzir o
estado global.
