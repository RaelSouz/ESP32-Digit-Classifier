#pragma once

#define SCREEN_WIDTH    240
#define SCREEN_HEIGHT   320

#define DRAW_BUF_SIZE   (SCREEN_WIDTH * SCREEN_HEIGHT / 10)
#define CANVAS_WIDTH    120
#define CANVAS_HEIGHT   120
#define MNIST_LEN       (MNIST_SIZE * MNIST_SIZE)

#define XPT2046_IRQ     36
#define XPT2046_MOSI    32
#define XPT2046_MISO    39
#define XPT2046_CLK     25
#define XPT2046_CS      33

#define CLEAN_ICON      clean_icon

#define ARENA_SIZE      38 * 1024 // Arena de memória para o modelo (Ajuste o tamanho do modelo (Exemplo para 38 KB))
#define MNIST_SIZE      28
#define LABEL_SIZE      10