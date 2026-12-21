/*
  Diagnostico da ILI9225_Paralelo: testa os dois modos de acionar os pinos.
  Mesma ligacao do exemplo demo. Abra o monitor serial (115200) ANTES de gravar,
  ou aperte o botao EN/RESET do ESP32 com o monitor aberto.

  Modo 1 (registradores, rapido): deve pintar a tela de VERMELHO.
  Modo 2 (digitalWrite, compativel): deve pintar a tela de VERDE.
  Anote qual cor aparece e mande a saida do serial.
*/
#include <ILI9225_Paralelo.h>

const int8_t DADOS[8] = {17, 18, 19, 21, 22, 23, 25, 26};
ILI9225_Paralelo tft(4, 13, 14, 16, 27, DADOS);   // CS, RS, WR, RD, RST, dados

void testa(const char *nome, bool compat, uint16_t cor) {
  Serial.printf("\n== %s\n", nome);
  tft.setModoCompat(compat);
  bool ok = tft.begin(true);
  Serial.printf("  begin: %s\n", ok ? "ok" : "ID inesperado");
  Serial.printf("  ID (R00):              0x%04X (esperado 0x9225)\n", tft.leID());
  Serial.printf("  Modo de entrada (R03): 0x%04X (esperado 0x1030)\n", tft.leReg(0x03));
  Serial.printf("  Display (R07):         0x%04X (esperado 0x1017)\n", tft.leReg(0x07));
  uint32_t t0 = millis();
  tft.fillScreen(cor);
  Serial.printf("  Tela pintada em %lu ms. Olhe a tela por 5 s.\n", (unsigned long)(millis() - t0));
  delay(5000);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  testa("Modo 1: registradores (deve ficar VERMELHA)", false, ILI9225_VERMELHO);
  testa("Modo 2: digitalWrite (deve ficar VERDE)", true, ILI9225_VERDE);
  Serial.println("\nFim.");
}

void loop() {}
