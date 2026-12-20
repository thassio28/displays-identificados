# YH-024BSE476N0

| Frente | Verso |
|---|---|
| ![Frente](fotos/frente.jpg) | ![Verso](fotos/verso.jpg) |

## Características

| Item | Valor |
|---|---|
| Fabricante do display | Yihua TFT |
| Código no flat | YH-024BSE476N0 |
| Tamanho | 2,4" |
| Resolução | 240 × 320 |
| Controlador | ST7789V (ID `0x04` = `85 85 52`) |
| Interface | SPI de 4 fios, com SDO separado e TE |
| Conector | FPC de 25 vias, duas fileiras intercaladas. Passo estimado em 0,3 mm pela foto, não medido |
| Alimentação | 3,3 V |
| Backlight | LEDs em paralelo; testado em 5 V com 120 Ω (~16 mA) |
| TE medido | ~58 Hz |
| Ajustes na TFT_eSPI | `TFT_BGR`, sem inversão |

## Pinout

| FPC | Sinal | Descrição |
|---|---|---|
| 1 | LEDA | Anodo do backlight |
| 2 | LEDK | Catodo do backlight |
| 3 | VCC | Alimentação, 3,3 V* |
| 4 | VCC | Alimentação, 3,3 V* |
| 5 | NC | Sem conexão aparente |
| 6 | GND | Terra |
| 7 | NC | Sem conexão aparente |
| 8 | SDA | Dados SPI, entrada (MOSI) |
| 9 | SCK | Clock SPI |
| 10 | SDO | Dados SPI, saída (MISO), usado para leitura |
| 11 | RST | Reset, ativo em nível baixo |
| 12 | CS | Chip select, ativo em nível baixo |
| 13 | TE | Tearing effect: pulso a cada quadro |
| 14 | GND | Terra |
| 15 | GND | Terra |
| 16 | D/C | Dado/comando: 0 = comando, 1 = dado |
| 17–25 | NC | Sem conexão aparente (sem trilha visível) |

\* Não foi verificado se 3 e 4 são o mesmo nó ou VCI/IOVCC separados. Com 3,3 V nos dois, funciona.

## Ligação usada (ESP32 WROOM)

| FPC | ESP32 |
|---|---|
| 1 / 2 | 5 V com 120 Ω / GND |
| 3, 4 | 3V3 |
| 6, 14, 15 | GND |
| 8 | GPIO16 |
| 9 | GPIO17 |
| 10 | GPIO18 |
| 11 | GPIO19 |
| 12 | GPIO21 |
| 13 | GPIO22 (opcional) |
| 16 | GPIO23 |

O [`User_Setup.h`](User_Setup.h) usa essa ligação. Copie-o para a pasta da TFT_eSPI.
