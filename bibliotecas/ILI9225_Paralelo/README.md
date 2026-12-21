# ILI9225_Paralelo

Driver para displays **ILI9225 (176×220)** com barramento **paralelo 8080 de 8 bits** no **ESP32**, baseado na [Adafruit_GFX](https://github.com/adafruit/Adafruit-GFX-Library). Feito para o display [FPC-T20B2202](../../FPC-T20B2202/).

A TFT_eSPI não tem driver para o ILI9225, e a TFT_22_ILI9225 só funciona em SPI. Este driver implementa a parte de baixo nível; texto, fontes, formas e imagens vêm da Adafruit_GFX.

## Instalação

1. Instale a **Adafruit GFX Library** pelo Gerenciador de Bibliotecas.
2. Copie a pasta `ILI9225_Paralelo` para `Documentos/Arduino/libraries`, ou compacte-a em `.zip` e use *Sketch → Incluir biblioteca → Adicionar biblioteca .ZIP*.
3. Abra *Arquivo → Exemplos → ILI9225_Paralelo → demo*. Se a tela ficar branca, rode o exemplo *diagnostico*.

## Uso

```cpp
#include <ILI9225_Paralelo.h>

const int8_t DADOS[8] = {17, 18, 19, 21, 22, 23, 25, 26};   // DB0..DB7
ILI9225_Paralelo tft(4, 13, 14, 16, 27, DADOS);              // CS, RS, WR, RD, RST

void setup() {
  tft.begin(true);            // true com resistores de 1 k nos sinais
  tft.setRotation(1);         // paisagem
  tft.fillScreen(ILI9225_PRETO);
  tft.setTextColor(ILI9225_BRANCO);
  tft.print("Ola");
}
```

## Funções

| Função | Descrição |
|---|---|
| `begin(lento)` | Inicializa, confere os registradores e repete se precisar. Retorna `false` se não conseguir. `lento = true` usa pulsos de ~1 µs, necessários com resistores de 1 kΩ |
| `setLento(bool)` | Troca a velocidade depois de iniciado |
| `setAtraso(us)` | Pausa em microssegundos em cada borda do barramento (0 = sem pausa) |
| `setModoCompat(bool)` | `true` aciona os pinos com `digitalWrite` (mais lento, funciona em qualquer configuração). Chame antes de `begin` |
| `setRotation(0..3)` | 0 e 2 retrato (176×220), 1 e 3 paisagem (220×176) |
| `invertDisplay(bool)` | Inverte as cores |
| `ligaDisplay(bool)` | Liga ou desliga a imagem |
| `desenhaImagem(x, y, w, h, pixels)` | Desenha uma imagem RGB565 de uma vez (muito mais rápida que `drawRGBBitmap`) |
| `leID()`, `leReg(r)`, `escreveReg(r, v)` | Acesso direto aos registradores (por exemplo, para ajustar a gama em R50–R59) |

Além disso, todas as funções da Adafruit_GFX: `drawLine`, `fillCircle`, `drawRoundRect`, `print`, `setFont`, `color565` etc.

## Requisitos

- **ESP32** (escreve direto nos registradores de GPIO).
- **Todos os pinos entre GPIO0 e GPIO31.**
- O pino RD é opcional: passe `-1` para não usar. Sem ele, `begin` não confere o ID.

## Primeira inicialização

Logo depois de ligar, o ILI9225 pode ficar desalinhado em um byte: no modo de 8 bits ele recebe cada valor de 16 bits em duas metades, e um pulso solto faz ele juntar as metades erradas. O sintoma é a tela branca, com R03 e R07 lidos errado. O `begin` resolve isso com a sincronização do próprio controlador (quatro escritas seguidas de `0x00`) e repete a inicialização, até 3 vezes, se os registradores não conferirem.

## Observação sobre o RS

O RS precisa estar estável antes da descida do WR. A biblioteca espera depois de cada mudança do RS.

## Teste

O driver foi comparado, pixel a pixel, com a renderização de referência da própria Adafruit_GFX (`GFXcanvas16`), num modelo do ILI9225 com janela e sentido de varredura, nas quatro rotações: texto, formas, recorte nas bordas e imagens saíram idênticos. Testado no hardware (FPC-T20B2202, ESP32 com pacote 3.1.1): as quatro rotações funcionam, e a tela cheia leva 227 ms no modo lento, com resistores de 1 kΩ nos sinais. No modo `digitalWrite` (`setModoCompat(true)`), leva 778 ms.
