/*
  Teste de imagem com verificacao - TM030HDH02 (8080, 8 bits). Mesma fiacao da varredura.
  A cada 5 s: confere o estado do controlador, redesenha e le de volta.
  Monitor serial: 115200.

  Na tela: moldura branca; em cima barras vermelhas ESCURA, MEDIA, CLARA;
  embaixo VERDE, AZUL, BRANCA. Se a da esquerda parecer mais clara que a do
  meio, mude TROCA_B6_B7 para 1.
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
uint8_t le1(uint8_t c) {   // le um byte de parametro (descarta o dummy)
  cmd(c); entradas(); lerByte(); uint8_t v = lerByte(); saidas(); return v;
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

void retangulo(int x, int y, int w, int h, uint16_t cor) {
  janela(x, y, x + w - 1, y + h - 1);
  cmd(0x2C);
  for (long i = 0; i < (long)w * h; i++) { dado(cor >> 8); dado(cor); }
}

// Le um pixel (3 bytes, 6 bits por cor) e compara com a cor RGB565
bool confere(int x, int y, uint16_t cor) {
  janela(x, y, x, y);
  cmd(0x2E); entradas(); lerByte();
  uint8_t r = lerByte(), g = lerByte(), b = lerByte();
  saidas();
  uint8_t er = (cor >> 8) & 0xF8, eg = (cor >> 3) & 0xFC, eb = (cor << 3) & 0xF8;
  bool ok = (r & 0xF8) == er && (g & 0xFC) == eg && (b & 0xF8) == eb;
  Serial.printf("  pixel (%3d,%3d): esperado %02X %02X %02X, lido %02X %02X %02X %s\n",
                x, y, er, eg, eb, r, g, b, ok ? "ok" : "ERRO");
  return ok;
}

bool inicializa() {
  for (int t = 1; t <= 3; t++) {
    digitalWrite(P_CS, HIGH);
    digitalWrite(P_RST, LOW); delay(20);
    digitalWrite(P_RST, HIGH); delay(150);
    digitalWrite(P_CS, LOW);
    cmd(0x01); delay(150);          // reset por software
    cmd(0x11); delay(150);
    cmd(0x3A); dado(0x55);
    cmd(0x36); dado(0x00);
    cmd(0x13);
    cmd(0x29); delay(20);
    uint8_t pm = le1(0x0A), cm = le1(0x0C);
    Serial.printf("Inicializacao %d: power mode %02X, formato %02X %s\n", t, pm, cm,
                  (pm == 0x9C && (cm & 0x07) == 0x05) ? "ok" : "FALHOU");
    if (pm == 0x9C && (cm & 0x07) == 0x05) return true;
  }
  return false;
}

const uint16_t COR[6] = {0x4000, 0x8000, 0xF800, 0x07E0, 0x001F, 0xFFFF};
const int BX[3] = {10, 85, 160};

void desenha() {
  retangulo(0, 0, 240, 320, 0x0000);
  for (int i = 0; i < 6; i++) retangulo(BX[i % 3], i < 3 ? 10 : 170, 70, 140, COR[i]);
  retangulo(0, 0, 240, 1, 0xFFFF);
  retangulo(0, 319, 240, 1, 0xFFFF);
  retangulo(0, 0, 1, 320, 0xFFFF);
  retangulo(239, 0, 1, 320, 0xFFFF);
}

int rodada = 0, erros = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(P_TE, INPUT);
  pinMode(P_E11, INPUT_PULLUP);
  const int ctrl[] = {P_CS, P_RD, P_WR, P_RS, P_RST};
  for (int p : ctrl) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); }
  saidas();
  if (!inicializa()) Serial.println("O controlador nao aceitou a inicializacao.");
}

void loop() {
  rodada++;
  uint8_t pm = le1(0x0A);
  if (pm != 0x9C) { Serial.printf("\nPower mode %02X: reinicializando\n", pm); inicializa(); }
  desenha();
  Serial.printf("\nRodada %d\n", rodada);
  bool ok = true;
  for (int i = 0; i < 6; i++) ok &= confere(BX[i % 3] + 35, (i < 3 ? 10 : 170) + 70, COR[i]);
  ok &= confere(0, 0, 0xFFFF);
  ok &= confere(239, 319, 0xFFFF);
  if (!ok) erros++;
  Serial.printf("Rodadas com erro: %d de %d\n", erros, rodada);
  delay(5000);
}
