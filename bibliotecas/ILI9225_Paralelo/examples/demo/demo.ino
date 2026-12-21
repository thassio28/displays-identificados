/*
  Demonstracao da ILI9225_Paralelo - display FPC-T20B2202 no ESP32.
  Precisa da biblioteca "Adafruit GFX Library" (Gerenciador de Bibliotecas).

  Ligacao (a mesma dos testes):
    CS=8 -> GPIO4    RS=9 -> GPIO13   WR=10 -> GPIO14   RD=11 -> GPIO16
    DB0..DB7 = pinos 12..19 -> GPIO17, 18, 19, 21, 22, 23, 25, 26
    RST=20 -> GPIO27
  Todos os pinos precisam estar entre GPIO0 e GPIO31.
*/
#include <ILI9225_Paralelo.h>
#include <Fonts/FreeSansBold12pt7b.h>   // vem com a Adafruit_GFX

// true com os resistores de 1 k nos sinais; false com ligacao direta (bem mais rapido)
#define LENTO true

const int8_t DADOS[8] = {17, 18, 19, 21, 22, 23, 25, 26};
ILI9225_Paralelo tft(4, 13, 14, 16, 27, DADOS);   // CS, RS, WR, RD, RST, dados

// Se a tela ficar branca, troque para true (aciona os pinos com digitalWrite)
#define MODO_COMPAT false

void setup() {
  Serial.begin(115200);
  delay(1000);
  tft.setModoCompat(MODO_COMPAT);
  if (!tft.begin(LENTO)) Serial.printf("ID inesperado: 0x%04X\n", tft.leID());
}

void loop() {
  for (int r = 0; r < 4; r++) {
    tft.setRotation(r);
    uint32_t t0 = millis();
    tft.fillScreen(ILI9225_PRETO);
    uint32_t tTela = millis() - t0;

    // Texto com a fonte padrao
    tft.setFont();
    tft.setTextColor(ILI9225_BRANCO);
    tft.setTextSize(1);
    tft.setCursor(4, 4);
    tft.printf("Rotacao %d  %dx%d", r, tft.width(), tft.height());

    // Fonte maior
    tft.setFont(&FreeSansBold12pt7b);
    tft.setTextColor(ILI9225_AMARELO);
    tft.setCursor(4, 40);
    tft.print("ILI9225");

    // Formas
    tft.fillRect(4, 52, 40, 30, ILI9225_VERMELHO);
    tft.fillCircle(70, 67, 15, ILI9225_VERDE);
    tft.fillTriangle(95, 82, 115, 52, 135, 82, ILI9225_AZUL);
    tft.drawRoundRect(2, 48, tft.width() - 4, 38, 6, ILI9225_CIANO);

    // Degrade
    for (int x = 0; x < tft.width(); x++)
      tft.drawFastVLine(x, 92, 20, tft.color565(x * 255 / tft.width(), 0, 255 - x * 255 / tft.width()));

    tft.setFont();
    tft.setTextColor(ILI9225_CINZA);
    tft.setCursor(4, tft.height() - 12);
    tft.printf("Tela cheia: %lu ms", (unsigned long)tTela);
    Serial.printf("Rotacao %d: tela cheia em %lu ms\n", r, (unsigned long)tTela);
    delay(3000);
  }
}
