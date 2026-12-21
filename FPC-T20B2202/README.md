# FPC-T20B2202

| Frente | Verso | Teste de imagem |
|---|---|---|
| ![Frente](fotos/frente.jpg) | ![Verso](fotos/verso.jpg) | ![Teste](fotos/teste.jpg) |

## Características

| Item | Valor |
|---|---|
| Origem | Celular Eyo E71s |
| Código no flat | FPC-T20B2202 / T20B22 (marcação 0948) |
| Tamanho | 2,0" |
| Resolução | 176 × 220 (confirmada pelo teste) |
| Controlador | **ILI9225** (registrador `0x00` = `0x9225`) |
| Interface | Paralela 8080 de 8 bits, com RD; sem TE |
| Protocolo | Índice de registrador de 16 bits, enviado em 2 bytes (alto, depois baixo); dados também em 2 bytes |
| Conector | 25 vias para solda |
| Alimentação | 3,3 V no pino 7 |
| Backlight | 3 anodos (22, 23, 24) e catodo comum (25); testado em 5 V com 150 Ω em cada anodo |
| Touch | Contatos para touch resistivo (2 a 5); o touch não veio com o display |
| Ordem de cores | Correta com R03 = `0x1030` (bit BGR = 1) |

## Pinout

Pino 1 é o contato da ponta, do lado da marca preta (ver foto do verso).

| Pino | Sinal | Descrição |
|---|---|---|
| 1 | GND | Terra |
| 2 | XL | Touch resistivo |
| 3 | YU | Touch resistivo |
| 4 | XR | Touch resistivo |
| 5 | YD | Touch resistivo |
| 6 | GND | Terra |
| 7 | VCC | Alimentação, 3,3 V (VCI e IOVCC juntos no flat) |
| 8 | CS | Chip select, ativo em nível baixo |
| 9 | RS | Índice/dado: 0 = índice, 1 = dado |
| 10 | WR | Escrita, ativo em nível baixo |
| 11 | RD | Leitura, ativo em nível baixo |
| 12–19 | DB0–DB7 | Dados, em ordem |
| 20 | RST | Reset, ativo em nível baixo |
| 21 | GND | Terra |
| 22 | LEDA1 | Anodo do backlight |
| 23 | LEDA2 | Anodo do backlight |
| 24 | LEDA3 | Anodo do backlight |
| 25 | LEDK | Catodo comum do backlight |

## Ligação usada nos testes (ESP32 WROOM, com 1 kΩ em cada sinal)

| Pino | ESP32 | | Pino | ESP32 |
|---|---|---|---|---|
| 8 (CS) | GPIO4 | | 15 (DB3) | GPIO21 |
| 9 (RS) | GPIO13 | | 16 (DB4) | GPIO22 |
| 10 (WR) | GPIO14 | | 17 (DB5) | GPIO23 |
| 11 (RD) | GPIO16 | | 18 (DB6) | GPIO25 |
| 12 (DB0) | GPIO17 | | 19 (DB7) | GPIO26 |
| 13 (DB1) | GPIO18 | | 20 (RST) | GPIO27 |
| 14 (DB2) | GPIO19 | | 7 | 3V3 por 22 Ω |
| 1, 6, 21 | GND | | 22, 23, 24 / 25 | 5 V por 150 Ω cada / GND |

## Biblioteca

A TFT_eSPI **não tem driver para o ILI9225**, então este display não tem `User_Setup.h`. Em vez disso, use a biblioteca [`ILI9225_Paralelo`](../bibliotecas/ILI9225_Paralelo/), feita para ele: um driver para a Adafruit_GFX, com texto, fontes, formas, imagens e as quatro rotações, já com a ligação desta página no exemplo.

O [`teste_ili9225`](teste_ili9225/) faz o mesmo sem biblioteca, e mostra a inicialização completa:

- Energização: R10–R14 zerados, depois R11 = `0x0018`, R12 = `0x6121`, R13 = `0x006F`, R14 = `0x495F`, R10 = `0x0800`, e R11 = `0x103B`.
- Configuração: R01 = `0x011C` (220 linhas), R02 = `0x0100`, R03 = `0x1030`, R08 = `0x0808`, R0B = `0x1100`, R0F = `0x0D01`, R15 = `0x0020`.
- Gama: R50–R59.
- Liga o display: R07 = `0x0012`, depois `0x1017`.
- Desenho: janela em R36–R39, endereço em R20/R21 e escrita da memória pelo índice `0x22`.

Com a curva de gama usada, um cinza médio aparece quase tão claro quanto o branco. Ajustar R50–R59 melhora isso.

Com os resistores de 1 kΩ, os pulsos de WR precisam de ~1 µs.
