/*
  Descobre a funcao dos pinos de um display TFT SPI (4 fios) desconhecido.
  Alvo: YH-024BSE476N0, com ESP32 comum (WROOM).

  LIGACOES
    FPC 3 e 4      -> 3V3 atraves de UM resistor de 22 ohms (100 nF + 1 uF para GND, do lado do display)
    FPC 6, 14, 15  -> GND
    FPC 5, 7, 17-25 -> nao ligar
    Sinais, CADA UM com 1 k em serie:
      FPC 8 -> GPIO16    FPC 9 -> GPIO17    FPC 10 -> GPIO18   FPC 11 -> GPIO19
      FPC 12 -> GPIO21   FPC 13 -> GPIO22   FPC 16 -> GPIO23
    Backlight (FPC 1 e 2): nao e necessario neste teste.

  Monitor serial: 115200. A varredura completa leva cerca de 2 minutos.
*/
#include <Arduino.h>

const int N = 7;
const int FPC[N]  = { 8,  9, 10, 11, 12, 13, 16};
const int GPIO_[N] = {16, 17, 18, 19, 21, 22, 23};

const int NBITS = 32;
const int T_US = 4;  // meio periodo do clock: lento, por causa dos resistores de 1 k

struct Mapa { int cs, sck, sda, dc; };

void solta(int i, bool pullup) { pinMode(GPIO_[i], pullup ? INPUT_PULLUP : INPUT_PULLDOWN); }

void saida(int i, int nivel) {
  digitalWrite(GPIO_[i], nivel);
  pinMode(GPIO_[i], OUTPUT);
  digitalWrite(GPIO_[i], nivel);
}

bool usado(const Mapa &m, int i) { return i == m.cs || i == m.sck || i == m.sda || i == m.dc; }

void enviaByte(const Mapa &m, uint8_t b, bool dado, bool soltaNoFim) {
  digitalWrite(GPIO_[m.dc], dado ? HIGH : LOW);
  for (int k = 7; k >= 0; k--) {
    digitalWrite(GPIO_[m.sda], (b >> k) & 1);
    delayMicroseconds(T_US);
    digitalWrite(GPIO_[m.sck], HIGH);
    delayMicroseconds(T_US);
    if (k == 0 && soltaNoFim) return;  // quem chamou libera o SDA antes da descida
    digitalWrite(GPIO_[m.sck], LOW);
  }
}

void preparaBarramento(const Mapa &m) {
  saida(m.cs, HIGH);
  saida(m.sck, LOW);
  saida(m.sda, LOW);
  saida(m.dc, HIGH);
}

void comando(const Mapa &m, uint8_t cmd) {
  preparaBarramento(m);
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, cmd, false, false);
  digitalWrite(GPIO_[m.cs], HIGH);
}

// Envia cmd e amostra NBITS em todos os pinos que podem ser saida de dados.
// presoBaixo: pino mantido em LOW durante a leitura (-1 = nenhum).
void le(const Mapa &m, uint8_t cmd, bool pullup, int presoBaixo, uint32_t r[N]) {
  for (int i = 0; i < N; i++) r[i] = 0;
  preparaBarramento(m);
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, cmd, false, true);
  solta(m.sda, pullup);
  digitalWrite(GPIO_[m.sck], LOW);
  digitalWrite(GPIO_[m.dc], HIGH);
  for (int k = 0; k < NBITS; k++) {
    delayMicroseconds(T_US);
    for (int i = 0; i < N; i++)
      if ((i == m.sda || !usado(m, i)) && i != presoBaixo)
        r[i] = (r[i] << 1) | (uint32_t)digitalRead(GPIO_[i]);
    digitalWrite(GPIO_[m.sck], HIGH);
    delayMicroseconds(T_US);
    digitalWrite(GPIO_[m.sck], LOW);
  }
  digitalWrite(GPIO_[m.cs], HIGH);
}

// Resposta real: igual com pull-up e pull-down no SDA, e com bits variados.
// Nos outros pinos o pull-up fica sempre ligado, para manter o RST em nivel alto.
bool resposta(const Mapa &m, uint8_t cmd, int presoBaixo, int &pino, uint32_t &valor) {
  uint32_t a[N], b[N], c[N];
  le(m, cmd, true, presoBaixo, a);
  le(m, cmd, false, presoBaixo, b);
  le(m, cmd, true, presoBaixo, c);
  for (int i = 0; i < N; i++) {
    if (usado(m, i) && i != m.sda) continue;
    if (i == presoBaixo) continue;
    if (a[i] == b[i] && a[i] == c[i] && a[i] != 0 && a[i] != 0xFFFFFFFFUL &&
        (a[i] & 0x7FFFFFFFUL) != 0 && (a[i] & 0x7FFFFFFFUL) != 0x7FFFFFFFUL) {
      pino = i; valor = a[i];
      return true;
    }
  }
  return false;
}

void pulsaReset(const Mapa &m) {
  preparaBarramento(m);
  for (int i = 0; i < N; i++) if (!usado(m, i)) saida(i, LOW);
  delayMicroseconds(50);
  for (int i = 0; i < N; i++) if (!usado(m, i)) solta(i, true);
  delay(125);
}

void mostraLeitura(const Mapa &m, uint8_t cmd, int pino) {
  uint32_t r[N];
  le(m, cmd, true, -1, r);
  uint32_t semDummy = r[pino] << 1;
  Serial.printf("  cmd 0x%02X: direto %02X %02X %02X %02X | descartando 1 bit %02X %02X %02X\n", cmd,
                (unsigned)(r[pino] >> 24) & 0xFF, (unsigned)(r[pino] >> 16) & 0xFF,
                (unsigned)(r[pino] >> 8) & 0xFF, (unsigned)r[pino] & 0xFF,
                (unsigned)(semDummy >> 24) & 0xFF, (unsigned)(semDummy >> 16) & 0xFF,
                (unsigned)(semDummy >> 8) & 0xFF);
}

void relatorio(const Mapa &m, uint8_t cmd, int pinoDados, uint32_t ref) {
  Serial.println("\n*** CONTROLADOR RESPONDEU ***");
  Serial.printf("  CS  = FPC %d\n  SCK = FPC %d\n  SDA = FPC %d\n  D/C = FPC %d\n",
                FPC[m.cs], FPC[m.sck], FPC[m.sda], FPC[m.dc]);
  if (pinoDados == m.sda) Serial.println("  Leitura pelo proprio SDA");
  else Serial.printf("  SDO = FPC %d\n", FPC[pinoDados]);

  const uint8_t cmds[] = {0x04, 0x09, 0xD3, 0xDA, 0xDB, 0xDC};
  for (uint8_t c : cmds) mostraLeitura(m, c, pinoDados);

  // RST: com ele preso em LOW, o controlador para de responder.
  int rst = -1;
  for (int i = 0; i < N; i++) {
    if (usado(m, i) || i == pinoDados) continue;
    saida(i, LOW);
    delay(10);
    int p; uint32_t v;
    bool ok = resposta(m, cmd, i, p, v) && v == ref;
    solta(i, true);
    delay(125);
    if (!ok) { rst = i; Serial.printf("  RST = FPC %d\n", FPC[i]); }
  }
  if (rst < 0) Serial.println("  RST nao identificado");

  // TE: pulsa na taxa de quadros depois de 0x11, 0x29 e 0x35.
  pulsaReset(m);
  comando(m, 0x11); delay(125);
  comando(m, 0x29); delay(20);
  preparaBarramento(m);
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, 0x35, false, false);
  enviaByte(m, 0x00, true, false);
  digitalWrite(GPIO_[m.cs], HIGH);
  delay(50);
  for (int i = 0; i < N; i++) {
    if (usado(m, i) || i == pinoDados || i == rst) continue;
    int ant = digitalRead(GPIO_[i]), subidas = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 500) {
      int x = digitalRead(GPIO_[i]);
      if (x && !ant) subidas++;
      ant = x;
      delayMicroseconds(10);
    }
    if (subidas >= 10 && subidas <= 100) Serial.printf("  TE  = FPC %d (~%d Hz)\n", FPC[i], subidas * 2);
    else Serial.printf("  FPC %d: sem funcao identificada (%d pulsos em 0,5 s)\n", FPC[i], subidas);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  for (int i = 0; i < N; i++) solta(i, true);
  Serial.println("Varrendo 840 combinacoes...");

  int achados = 0, n = 0;
  for (int cs = 0; cs < N; cs++)
    for (int sck = 0; sck < N; sck++)
      for (int sda = 0; sda < N; sda++)
        for (int dc = 0; dc < N; dc++) {
          if (cs == sck || cs == sda || cs == dc || sck == sda || sck == dc || sda == dc) continue;
          if (++n % 84 == 0) Serial.printf("%d%%\n", n * 100 / 840);
          Mapa m = {cs, sck, sda, dc};
          pulsaReset(m);
          const uint8_t cmds[] = {0x04, 0x09};
          for (uint8_t c : cmds) {
            int pino; uint32_t valor;
            if (resposta(m, c, -1, pino, valor)) {
              achados++;
              relatorio(m, c, pino, valor);
              break;
            }
          }
        }
  for (int i = 0; i < N; i++) solta(i, true);
  Serial.printf("\nFim. Combinacoes com resposta: %d\n", achados);
}

void loop() { delay(1000); }
