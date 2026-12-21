/*
  Teste de imagem - FPC-T20B2202 (ILI9225, 176x220), paralelo 8080 de 8 bits.
  Mesma fiacao da varredura (com 1 k nos sinais), sem biblioteca.
  Precisa do backlight ligado (anodos 22, 23, 24 e catodo 25).

  Pinout encontrado:
    CS=8  RS=9  WR=10  RD=11  DB0..DB7=12..19  RST=20

  O que deve aparecer (a cada 5 s):
    - Moldura branca de 1 pixel nas quatro bordas
    - Em cima: barras vermelha, verde e azul
    - Embaixo: barras branca, cinza e preta (contorno branco)
  Se vermelho e azul sairem trocados, mude ENTRY_MODE para 0x0030.
*/
#include <Arduino.h>

#define ENTRY_MODE 0x1030   // bit BGR=1; 0x0030 para BGR=0

const int LARGURA = 176, ALTURA = 220;

const int P_CS = 4, P_RS = 13, P_WR = 14, P_RD = 16, P_RST = 27;
const int DB[8] = {17, 18, 19, 21, 22, 23, 25, 26};

void barramento(uint8_t v) {
  for (int k = 0; k < 8; k++) digitalWrite(DB[k], (v >> k) & 1);
  delayMicroseconds(1);
  digitalWrite(P_WR, LOW); delayMicroseconds(1);
  digitalWrite(P_WR, HIGH); delayMicroseconds(1);
}
void indice(uint16_t r) { digitalWrite(P_RS, LOW); barramento(r >> 8); barramento(r); digitalWrite(P_RS, HIGH); }
void dado16(uint16_t d) { barramento(d >> 8); barramento(d); }
void reg(uint16_t r, uint16_t v) { indice(r); dado16(v); }

uint16_t leReg(uint16_t r) {
  indice(r);
  for (int k = 0; k < 8; k++) pinMode(DB[k], INPUT_PULLUP);
  uint16_t v = 0;
  for (int i = 0; i < 2; i++) {
    digitalWrite(P_RD, LOW); delayMicroseconds(3);
    uint8_t b = 0;
    for (int k = 0; k < 8; k++) if (digitalRead(DB[k])) b |= 1 << k;
    digitalWrite(P_RD, HIGH); delayMicroseconds(1);
    v = (v << 8) | b;
  }
  for (int k = 0; k < 8; k++) pinMode(DB[k], OUTPUT);
  return v;
}

void inicializa() {
  digitalWrite(P_RST, LOW); delay(20);
  digitalWrite(P_RST, HIGH); delay(150);

  // Sequencia de energizacao padrao do ILI9225
  reg(0x10, 0x0000); reg(0x11, 0x0000); reg(0x12, 0x0000);
  reg(0x13, 0x0000); reg(0x14, 0x0000);
  delay(40);
  reg(0x11, 0x0018); reg(0x12, 0x6121); reg(0x13, 0x006F);
  reg(0x14, 0x495F); reg(0x10, 0x0800);
  delay(10);
  reg(0x11, 0x103B);
  delay(50);

  reg(0x01, 0x011C);       // saida do driver: 220 linhas
  reg(0x02, 0x0100);       // inversao de linha
  reg(0x03, ENTRY_MODE);   // modo de entrada
  reg(0x07, 0x0000);       // display desligado
  reg(0x08, 0x0808);       // porches
  reg(0x0B, 0x1100);       // ciclo de quadro
  reg(0x0C, 0x0000);       // interface RGB desligada
  reg(0x0F, 0x0D01);       // oscilador
  reg(0x15, 0x0020);
  reg(0x20, 0x0000); reg(0x21, 0x0000);

  reg(0x30, 0x0000); reg(0x31, 0x00DB); reg(0x32, 0x0000); reg(0x33, 0x0000);
  reg(0x34, 0x00DB); reg(0x35, 0x0000);
  reg(0x36, 0x00AF); reg(0x37, 0x0000); reg(0x38, 0x00DB); reg(0x39, 0x0000);

  // Gama
  reg(0x50, 0x0000); reg(0x51, 0x0808); reg(0x52, 0x080A); reg(0x53, 0x000A);
  reg(0x54, 0x0A08); reg(0x55, 0x0808); reg(0x56, 0x0000); reg(0x57, 0x0A00);
  reg(0x58, 0x0710); reg(0x59, 0x0710);

  reg(0x07, 0x0012);
  delay(50);
  reg(0x07, 0x1017);       // display ligado
}

void janela(int x0, int y0, int x1, int y1) {
  reg(0x36, x1); reg(0x37, x0);   // horizontal: fim, inicio
  reg(0x38, y1); reg(0x39, y0);   // vertical: fim, inicio
  reg(0x20, x0); reg(0x21, y0);   // endereco inicial
  indice(0x22);                   // escrita na memoria de imagem
}
void retangulo(int x, int y, int w, int h, uint16_t cor) {
  janela(x, y, x + w - 1, y + h - 1);
  for (long i = 0; i < (long)w * h; i++) dado16(cor);
}

void desenha() {
  retangulo(0, 0, LARGURA, ALTURA, 0x0000);
  retangulo(8, 8, 50, 96, 0xF800);
  retangulo(63, 8, 50, 96, 0x07E0);
  retangulo(118, 8, 50, 96, 0x001F);
  retangulo(8, 116, 50, 96, 0xFFFF);
  retangulo(63, 116, 50, 96, 0x8410);
  retangulo(118, 116, 50, 96, 0xFFFF);
  retangulo(119, 117, 48, 94, 0x0000);
  retangulo(0, 0, LARGURA, 1, 0xFFFF);
  retangulo(0, ALTURA - 1, LARGURA, 1, 0xFFFF);
  retangulo(0, 0, 1, ALTURA, 0xFFFF);
  retangulo(LARGURA - 1, 0, 1, ALTURA, 0xFFFF);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  const int ctrl[] = {P_CS, P_RS, P_WR, P_RD, P_RST};
  for (int p : ctrl) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); }
  for (int k = 0; k < 8; k++) pinMode(DB[k], OUTPUT);
  digitalWrite(P_CS, LOW);

  inicializa();
  Serial.printf("ID: 0x%04X (esperado 9225)\n", leReg(0x00));
  Serial.printf("Modo de entrada R03: 0x%04X (escrito 0x%04X)\n", leReg(0x03), ENTRY_MODE);
  Serial.printf("Controle do display R07: 0x%04X (escrito 0x1017)\n", leReg(0x07));
}

void loop() {
  uint16_t id = leReg(0x00);
  uint16_t r07 = leReg(0x07);
  if (id != 0x9225 || r07 != 0x1017) {
    Serial.printf("Leitura estranha (ID 0x%04X, R07 0x%04X): reinicializando\n", id, r07);
    inicializa();
  }
  desenha();
  Serial.println("Desenhado.");
  delay(5000);
}
