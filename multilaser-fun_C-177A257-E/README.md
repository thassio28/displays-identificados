# C-177A257-E — Multilaser Fun

| Frente | Verso |
|---|---|
| ![Frente](fotos/frente.jpg) | ![Verso](fotos/verso.jpg) |

## Características

| Item | Valor |
|---|---|
| Origem | Celular Multilaser Fun |
| Código no flat | C-177A257-E (também marcado SC13.05 A) |
| Tamanho | 1,77" |
| Resolução | 128 × 160 |
| Controlador | ST7735S (ID `0x04` = `7C 89 F0`) |
| Interface | SPI de 4 fios, sem SDO (leitura pelo próprio SDA) e sem TE |
| Conector | 12 terminais para solda |
| Alimentação | 3,3 V |
| Backlight | Testado com o anodo em 5 V e um resistor em série |
| Ajustes na TFT_eSPI | `ST7735_REDTAB`, `TFT_BGR`, **inversão de cores ligada** |

## Pinout

| FPC | Sinal | Descrição |
|---|---|---|
| 1 | GND | Terra |
| 2 | VCC | Alimentação, 3,3 V* |
| 3 | GND | Terra |
| 4 | LEDK | Catodo do backlight |
| 5 | LEDA | Anodo do backlight |
| 6 | D/C | Dado/comando: 0 = comando, 1 = dado |
| 7 | CS | Chip select, ativo em nível baixo |
| 8 | RST | Reset, ativo em nível baixo |
| 9 | SDA | Dados SPI (entrada e, na leitura, saída) |
| 10 | SCK | Clock SPI |
| 11 | VCC | Alimentação, 3,3 V* |
| 12 | GND | Terra |

\* Não foi verificado se 2 e 11 são o mesmo nó ou VCI/IOVCC separados. Com 3,3 V nos dois, funciona.

O flat também tem uma fileira de 10 pads dourados (marcados 1 a 10) e pads vazios C1, C2 e C3. Não foram usados.

## Ligação usada (ESP32 WROOM)

| FPC | ESP32 |
|---|---|
| 1, 3, 12 | GND |
| 2, 11 | 3V3 |
| 5 / 4 | 5 V com resistor / GND |
| 6 | GPIO16 |
| 7 | GPIO17 |
| 8 | GPIO18 |
| 9 | GPIO19 |
| 10 | GPIO21 |

O [`User_Setup.h`](User_Setup.h) usa essa ligação. No código, chame a inversão logo após iniciar:

```cpp
tft.init();
tft.invertDisplay(true);
```

Se aparecer uma faixa de lixo em alguma borda, troque `ST7735_REDTAB` por `ST7735_GREENTAB`.
