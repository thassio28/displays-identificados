/*
  Diagnostico - TM030HDH02 (8080, 8 bits). Mesma fiacao da varredura.
  Le o estado do controlador, escreve alguns pixels e le de volta.
  Monitor serial: 115200. Mande toda a saida.
*/
#include <Arduino.h>

#define TROCA_B6_B7 0
#define LENTO 1        // 1 = pulsos de WR/RD com ~1 us (descarta problema de tempo)

const int P_CS = 23, P_RD = 4, P_WR = 22, P_RS = 13, P_RST = 33, P_E11 = 21, P_TE = 19;
#if TROCA_B6_B7
const int DB[8] = {32, 18, 27, 17, 26, 16, 14, 25};
#else
const int DB[8] = {32, 18, 27, 17, 26, 16, 25, 14};
#endif

void espera() { if (LENTO) delayMicroseconds(1); }
void saidas() { for (int k = 0; k < 8; k++) pinMode(DB[k], OUTPUT); }
void entradas() { for (int k = 0; k < 8; k++) pinMode(DB[k], INPUT_PULLUP); }
void barramento(uint8_t v) {
  for (int k = 0; k < 8; k++) digitalWrite(DB[k], (v >> k) & 1);
  espera(); digitalWrite(P_WR, LOW); espera(); digitalWrite(P_WR, HIGH); espera();
}
void cmd(uint8_t c) { digitalWrite(P_RS, LOW); barramento(c); digitalWrite(P_RS, HIGH); }
void dado(uint8_t d) { barramento(d); }
uint8_t lerByte() {
  digitalWrite(P_RD, LOW); delayMicroseconds(2);
  uint8_t v = 0;
  for (int k = 0; k < 8; k++) if (digitalRead(DB[k])) v |= 1 << k;
  digitalWrite(P_RD, HIGH); delayMicroseconds(1);
  return v;
}
void le(const char *nome, uint8_t c, int n) {
  cmd(c);
  entradas();
  Serial.printf("  %-26s (0x%02X):", nome, c);
  for (int i = 0; i < n; i++) Serial.printf(" %02X", lerByte());
  Serial.println();
  saidas();
}
void janela(int x0, int y0, int x1, int y1) {
  cmd(0x2A); dado(x0 >> 8); dado(x0); dado(x1 >> 8); dado(x1);
  cmd(0x2B); dado(y0 >> 8); dado(y0); dado(y1 >> 8); dado(y1);
}
void estado(const char *titulo) {
  Serial.println(titulo);
  le("ID", 0x04, 4);
  le("Power mode (RDDPM)", 0x0A, 2);
  le("MADCTL (RDDMADCTL)", 0x0B, 2);
  le("Formato de pixel (RDDCOLMOD)", 0x0C, 2);
  le("Modo de imagem (RDDIM)", 0x0D, 2);
  le("Diagnostico (RDDSDR)", 0x0F, 2);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(P_TE, INPUT);
  pinMode(P_E11, INPUT_PULLUP);
  const int ctrl[] = {P_CS, P_RD, P_WR, P_RS, P_RST};
  for (int p : ctrl) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); }
  saidas();

  digitalWrite(P_RST, LOW); delay(10);
  digitalWrite(P_RST, HIGH); delay(130);
  digitalWrite(P_CS, LOW);

  estado("\n== Depois do reset");
  cmd(0x11); delay(130);
  cmd(0x3A); dado(0x55);
  cmd(0x36); dado(0x00);
  cmd(0x13);
  cmd(0x29); delay(20);
  estado("\n== Depois da inicializacao (esperado: power mode 9C, formato 55 ou 05)");

  // Escreve 4 pixels conhecidos em (0,0)-(3,0) e le de volta
  janela(0, 0, 3, 0);
  cmd(0x2C);
  const uint16_t px[4] = {0xF800, 0x07E0, 0x001F, 0xFFFF};
  for (uint16_t p : px) { dado(p >> 8); dado(p); }
  janela(0, 0, 3, 0);
  Serial.println("\n== Leitura da memoria (escrito: F800 07E0 001F FFFF)");
  le("RAMRD 16 bytes", 0x2E, 16);

  // Preenche a tela de vermelho, devagar
  Serial.println("\nPreenchendo a tela de vermelho...");
  janela(0, 0, 239, 319);
  cmd(0x2C);
  for (long i = 0; i < 240L * 320; i++) { dado(0xF8); dado(0x00); }
  Serial.println("Pronto. A tela ficou vermelha?");
}

void loop() { delay(1000); }
