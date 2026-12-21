/*
  Diagnostico da ILI9225_Paralelo. Mesma ligacao do exemplo demo.
  Abra o monitor serial (115200) e aperte o botao EN do ESP32.

  Testa, em sequencia:
    1) registradores, pausa de 1 us   -> tela VERMELHA
    2) registradores, pausa de 10 us  -> tela AMARELA
    3) digitalWrite (compativel)      -> tela VERDE
    4) registradores, pausa de 1 us   -> tela AZUL   (de novo, depois do 3)
  Em cada um, escreve e rele 6 registradores. Mande toda a saida e as cores vistas.
*/
#include <ILI9225_Paralelo.h>

const int8_t DADOS[8] = {17, 18, 19, 21, 22, 23, 25, 26};
ILI9225_Paralelo tft(4, 13, 14, 16, 27, DADOS);   // CS, RS, WR, RD, RST, dados

void confere(uint16_t reg, uint16_t valor) {
  tft.escreveReg(reg, valor);
  uint16_t lido = tft.leReg(reg);
  Serial.printf("    R%02X: escrito 0x%04X, lido 0x%04X %s\n", reg, valor, lido, lido == valor ? "ok" : "ERRO");
}

void testa(const char *nome, bool compat, uint8_t atraso, uint16_t cor) {
  Serial.printf("\n== %s\n", nome);
  tft.setModoCompat(compat);
  tft.setAtraso(atraso);
  bool ok = tft.begin(true);
  Serial.printf("  begin: %s | R03 0x%04X (esperado 0x1030) | R07 0x%04X (esperado 0x1017)\n",
                ok ? "ok" : "ID inesperado", tft.leReg(0x03), tft.leReg(0x07));
  confere(0x20, 0x0055);
  confere(0x21, 0x00AA);
  confere(0x36, 0x00AF);
  confere(0x37, 0x0012);
  confere(0x03, 0x1030);
  confere(0x03, 0x1030);   // repetido de proposito
  uint32_t t0 = millis();
  tft.fillScreen(cor);
  Serial.printf("  Tela pintada em %lu ms. Olhe a tela por 4 s.\n", (unsigned long)(millis() - t0));
  delay(4000);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.printf("\nILI9225_Paralelo versao %s\n", ILI9225_PARALELO_VERSAO);
  testa("1) registradores, pausa 1 us (VERMELHA)", false, 1, ILI9225_VERMELHO);
  testa("2) registradores, pausa 10 us (AMARELA)", false, 10, ILI9225_AMARELO);
  testa("3) digitalWrite (VERDE)", true, 1, ILI9225_VERDE);
  testa("4) registradores, pausa 1 us, de novo (AZUL)", false, 1, ILI9225_AZUL);
  Serial.println("\nFim.");
}

void loop() {}
