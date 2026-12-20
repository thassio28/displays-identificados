# Displays identificados

Pinouts de displays TFT reaproveitados de aparelhos, levantados sem datasheet por medição e varredura com ESP32.

| Display | Origem | Tamanho | Controlador | Interface | Vias |
|---|---|---|---|---|---|
| [YH-024BSE476N0](YH-024BSE476N0/) | – | 2,4", 240×320 | ST7789V | SPI 4 fios | 25 |
| [C-177A257-E](multilaser-fun_C-177A257-E/) | Celular Multilaser Fun | 1,77", 128×160 | ST7735S | SPI 4 fios | 12 |

Cada pasta tem o pinout, as características, a descrição dos pinos, fotos e o `User_Setup.h` para a biblioteca [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI).

## Método

1. **Continuidade (display desligado):** GND (vários pinos em curto) e backlight (acende com fonte limitada a 5 mA).
2. **Modo diodo, ponta vermelha no GND:** sinais mostram quedas parecidas (~0,7 V); a alimentação mostra queda menor (~0,5 V); pinos sem conexão ficam abertos.
3. **Varredura com ESP32:** os sinais são ligados com 1 kΩ em série e a alimentação com 22 Ω. O código testa todas as combinações de CS, SCK, SDA e D/C e lê o ID do controlador (`0x04`). Quando há resposta, identifica também RST, SDO e TE.
4. **Teste de imagem** com a TFT_eSPI.

## Ferramentas

| Arquivo | Uso |
|---|---|
| [`ferramentas/scan_display_spi`](ferramentas/scan_display_spi/) | Varredura SPI com 7 sinais (identifica também SDO e TE) |
| [`ferramentas/scan_display_177`](ferramentas/scan_display_177/) | Varredura SPI com 5 sinais, 4 e 3 fios, com teste visual caso o controlador não permita leitura |
| [`ferramentas/teste_display`](ferramentas/teste_display/) | Cores sólidas e borda, para conferir cores, inversão e deslocamento |

Os pinos de FPC e GPIO ficam nos vetores `FPC[]` e `GPIO_[]` no topo de cada varredura.

## Cuidados

- Lógica em 3,3 V no máximo. Nunca 5 V.
- Backlight sempre com resistor ou corrente limitada.
- Depois de identificar, troque os resistores de 1 kΩ por 22 a 33 Ω para subir a frequência do SPI.
