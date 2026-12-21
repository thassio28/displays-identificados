/*
  ILI9225_Paralelo - driver para displays ILI9225 (176x220) com barramento
  paralelo 8080 de 8 bits, no ESP32, usando a Adafruit_GFX.

  Feito para o display FPC-T20B2202 (repositorio displays-identificados).
  Todos os pinos (dados e controle) precisam estar entre GPIO0 e GPIO31.
*/
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

#define ILI9225_PARALELO_VERSAO "1.0.3"

#define ILI9225_LARGURA 176
#define ILI9225_ALTURA  220

// Cores RGB565
#define ILI9225_PRETO    0x0000
#define ILI9225_BRANCO   0xFFFF
#define ILI9225_VERMELHO 0xF800
#define ILI9225_VERDE    0x07E0
#define ILI9225_AZUL     0x001F
#define ILI9225_AMARELO  0xFFE0
#define ILI9225_CIANO    0x07FF
#define ILI9225_MAGENTA  0xF81F
#define ILI9225_CINZA    0x8410
#define ILI9225_LARANJA  0xFD20

class ILI9225_Paralelo : public Adafruit_GFX {
public:
  // d[8] = GPIOs de DB0 a DB7. rd e rst podem ser -1 (nao ligados).
  ILI9225_Paralelo(int8_t cs, int8_t rs, int8_t wr, int8_t rd, int8_t rst, const int8_t d[8]);

  // lento = true: pulsos de ~1 us, necessario com resistores de 1 k nos sinais.
  // Com ligacao direta (ou 22 a 33 ohms), use false.
  bool begin(bool lento = true);
  void setLento(bool lento) { _atraso = lento ? 1 : 0; }
  // Pausa em microssegundos em cada borda do barramento (0 = sem pausa).
  // Lento equivale a 1. Aumente se a imagem falhar com fios longos ou resistores.
  void setAtraso(uint8_t us) { _atraso = us; }

  // compat = true: aciona os pinos com digitalWrite (mais lento, mas funciona
  // em qualquer configuracao). Chame antes de begin().
  void setModoCompat(bool compat) { _compat = compat; }

  uint16_t leID();                       // 0x9225 no ILI9225 (exige o pino RD)
  void ligaDisplay(bool liga);
  void invertDisplay(bool inverte) override;
  void setRotation(uint8_t r) override;  // 0 e 2 retrato (176x220), 1 e 3 paisagem (220x176)

  // Adafruit_GFX
  void drawPixel(int16_t x, int16_t y, uint16_t cor) override;
  void writePixel(int16_t x, int16_t y, uint16_t cor) override { drawPixel(x, y, cor); }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t cor) override;
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t cor) override { fillRect(x, y, w, h, cor); }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t cor) override { fillRect(x, y, w, 1, cor); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t cor) override { fillRect(x, y, 1, h, cor); }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t cor) override { fillRect(x, y, w, 1, cor); }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t cor) override { fillRect(x, y, 1, h, cor); }
  void fillScreen(uint16_t cor) override { fillRect(0, 0, _width, _height, cor); }

  // Converte R, G, B (0 a 255) para RGB565
  static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }

  // Imagem RGB565 (w*h pixels, linha a linha), muito mais rapida que pixel a pixel
  void desenhaImagem(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels);

  // Escrita direta em registradores (para ajustes, como a curva de gama R50-R59)
  void escreveReg(uint16_t reg, uint16_t valor);
  uint16_t leReg(uint16_t reg);

private:
  int8_t _cs, _rs, _wr, _rd, _rst, _d[8];
  uint32_t _maskD, _maskWR, _maskRS, _maskCS, _tabela[256];
  uint8_t _atraso = 1;
  bool _compat = false;
  bool _invertido = false;

  void escreveByte(uint8_t v);
  void sincroniza();
  void inicializa();
  void pinoRS(int v);
  void indice(uint16_t reg);
  void dado16(uint16_t v);
  void repete(uint16_t cor, uint32_t n);
  bool janela(int16_t x, int16_t y, int16_t w, int16_t h);  // false se fora da tela
};
