# Displays identificados

Pinouts de displays TFT reaproveitados de aparelhos, levantados sem datasheet por medição e varredura com ESP32.

| Display | Origem | Tamanho | Controlador | Interface | Vias |
|---|---|---|---|---|---|
| [YH-024BSE476N0](YH-024BSE476N0/) | – | 2,4", 240×320 | ST7789V | SPI 4 fios | 25 |
| [C-177A257-E](multilaser-fun_C-177A257-E/) | Celular Multilaser Fun | 1,77", 128×160 | ST7735S | SPI 4 fios | 12 |
| [TM030HDH02](TM030HDH02/) | Nokia Asha 503 | 3,0", 240×320 | Não identificado (ID 7F 83 BE) | Paralela 8080, 8 bits | 24 (B2B) |
| [FPC-T20B2202](FPC-T20B2202/) | Celular Eyo E71s | 2,0", 176×220 | ILI9225 | Paralela 8080, 8 bits | 25 |

Cada pasta tem o pinout, as características, a descrição dos pinos, fotos e o `User_Setup.h` para a biblioteca [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), ou uma biblioteca própria quando a TFT_eSPI não tem driver para o controlador.

## Método

1. **Continuidade (display desligado):** GND (vários pinos em curto) e backlight (acende com fonte limitada a 5 mA).
2. **Modo diodo, ponta vermelha no GND:** sinais mostram quedas parecidas (~0,7 V); a alimentação mostra queda menor (~0,5 V); pinos sem conexão ficam abertos.
3. **Varredura com ESP32:** os sinais são ligados com 1 kΩ em série e a alimentação com 22 Ω. O código testa todas as combinações de CS, SCK, SDA e D/C e lê o ID do controlador (`0x04`). Quando há resposta, identifica também RST, SDO e TE.
4. **Displays paralelos:** com CS e RD em nível baixo o controlador aciona o barramento, o que revela os 8 pinos de dados. Depois a varredura identifica o tipo de controlador:
   - **MIPI DCS** (ST7789, ILI9341...): o comando de ID `0x04` (um único bit ligado) e os comandos `0xDA`–`0xDC` revelam WR, RS e a ordem dos bits.
   - **Registrador de índice** (ILI9225, ILI9325, LGDP4524...): o índice `0x0000` é igual em qualquer ordem de bits; o ID lido nele, comparado com IDs conhecidos, revela a ordem dos bits.
5. **Teste de imagem** com a TFT_eSPI ou com um teste próprio.

## Ferramentas

| Arquivo | Uso |
|---|---|
| [`ferramentas/scan_display_spi`](ferramentas/scan_display_spi/) | Varredura SPI com 7 sinais (identifica também SDO e TE) |
| [`ferramentas/scan_display_177`](ferramentas/scan_display_177/) | Varredura SPI com 5 sinais, 4 e 3 fios, com teste visual caso o controlador não permita leitura |
| [`ferramentas/scan_display_8080`](ferramentas/scan_display_8080/) | Varredura paralela 8080 de 8 bits, para controladores MIPI e de registrador: acha CS, RD, WR, RS, a ordem dos dados, RST e TE. Escolha o display em `DISPLAY_CFG` ou crie uma configuração nova |
| [`ferramentas/diag_8080`](ferramentas/diag_8080/) | Diagnóstico paralelo: lê o estado do controlador e testa a escrita e a leitura da memória de imagem |
| [`ferramentas/teste_display`](ferramentas/teste_display/) | Cores sólidas e borda, para conferir cores, inversão e deslocamento |

Os pinos de FPC e GPIO ficam nos vetores `FPC[]` e `GPIO_[]` no topo de cada varredura.

## Bibliotecas

| Biblioteca | Uso |
|---|---|
| [`bibliotecas/ILI9225_Paralelo`](bibliotecas/ILI9225_Paralelo/) | Driver para a Adafruit_GFX: ILI9225 em paralelo 8080 de 8 bits no ESP32 (display FPC-T20B2202) |

## TFT_eSPI no modo paralelo com o pacote ESP32 3.x

Com a versão 3.x do pacote do ESP32, a compilação falha com `'gpio_input_get' was not declared`. Acrescente no topo de `TFT_eSPI/Processors/TFT_eSPI_ESP32.c`:

```c
#include "soc/soc.h"
#include "soc/gpio_reg.h"
static inline uint32_t gpio_input_get(void) { return REG_READ(GPIO_IN_REG); }
```

Ou use a versão 2.0.17 do pacote do ESP32.

## Cuidados

- Lógica em 3,3 V no máximo. Nunca 5 V.
- Backlight sempre com resistor ou corrente limitada.
- Depois de identificar, troque os resistores de 1 kΩ por 22 a 33 Ω para subir a frequência do SPI.
