// Teste de imagem - YH-024BSE476N0 (ST7789V 240x320)
// Requer a biblioteca TFT_eSPI com o User_Setup.h fornecido.
#include <TFT_eSPI.h>

TFT_eSPI tft;

void telaCheia(uint16_t cor, uint16_t corTexto, const char *nome) {
  tft.fillScreen(cor);
  tft.setTextColor(corTexto, cor);
  tft.drawString(nome, tft.width() / 2, tft.height() / 2, 4);
  delay(1500);
}

void setup() {
  tft.init();
  // tft.invertDisplay(true);  // necessario no display Multilaser Fun (ST7735S)
  tft.setRotation(0);
  tft.setTextDatum(MC_DATUM);
}

void loop() {
  telaCheia(TFT_RED, TFT_WHITE, "VERMELHO");
  telaCheia(TFT_GREEN, TFT_BLACK, "VERDE");
  telaCheia(TFT_BLUE, TFT_WHITE, "AZUL");
  telaCheia(TFT_WHITE, TFT_BLACK, "BRANCO");
  telaCheia(TFT_BLACK, TFT_WHITE, "PRETO");

  // A borda precisa aparecer inteira nos quatro lados
  tft.drawRect(0, 0, tft.width(), tft.height(), TFT_YELLOW);
  tft.drawString("240 x 320", tft.width() / 2, 60, 4);
  delay(4000);
}
