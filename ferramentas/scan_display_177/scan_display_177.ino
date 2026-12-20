/*
  Descobre a funcao dos pinos do display 1,77" C-177A257-E (Multilaser Fun).
  ESP32 comum (WROOM). Testa SPI de 4 fios (com D/C) e de 3 fios (9 bits).

  LIGACOES
    FPC 2 e 11   -> 3V3 atraves de UM resistor de 22 ohms (100 nF + 1 uF para GND, perto do display)
    FPC 1, 3, 12 -> GND
    FPC 5 (anodo) -> 5V com 120 ohms;  FPC 4 (catodo) -> GND   (necessario para a etapa visual)
    Sinais, CADA UM com 1 k em serie:
      FPC 6 -> GPIO16   FPC 7 -> GPIO17   FPC 8 -> GPIO18   FPC 9 -> GPIO19   FPC 10 -> GPIO21

  Monitor serial: 115200.
  Etapa 1 (~30 s): tenta ler o ID do controlador.
  Etapa 2 (so se a 1 falhar, ~6 min): desenha um quadrado vermelho para cada
  combinacao. Olhe a tela e anote o numero que estava no serial quando ele apareceu.
*/
#include <Arduino.h>

const int N = 5;
const int FPC[N]   = { 6,  7,  8,  9, 10};
const int GPIO_[N] = {16, 17, 18, 19, 21};

const int NBITS = 32;
int T_US = 4;

struct Mapa { int cs, sck, sda, dc; };  // dc = -1: SPI de 3 fios

void solta(int i, bool pullup) { pinMode(GPIO_[i], pullup ? INPUT_PULLUP : INPUT_PULLDOWN); }
void saida(int i, int nivel) {
  digitalWrite(GPIO_[i], nivel);
  pinMode(GPIO_[i], OUTPUT);
  digitalWrite(GPIO_[i], nivel);
}
bool usado(const Mapa &m, int i) { return i == m.cs || i == m.sck || i == m.sda || (m.dc >= 0 && i == m.dc); }

void bit_(const Mapa &m, int v, bool ultimo) {
  digitalWrite(GPIO_[m.sda], v);
  delayMicroseconds(T_US);
  digitalWrite(GPIO_[m.sck], HIGH);
  delayMicroseconds(T_US);
  if (!ultimo) digitalWrite(GPIO_[m.sck], LOW);
}

// soltaNoFim: deixa o SCK alto no ultimo bit para o chamador liberar o SDA
void enviaByte(const Mapa &m, uint8_t b, bool dado, bool soltaNoFim) {
  if (m.dc >= 0) digitalWrite(GPIO_[m.dc], dado ? HIGH : LOW);
  else bit_(m, dado ? 1 : 0, false);  // 3 fios: 9o bit (D/C) vai na frente
  for (int k = 7; k >= 0; k--) bit_(m, (b >> k) & 1, k == 0 && soltaNoFim);
}

void preparaBarramento(const Mapa &m) {
  saida(m.cs, HIGH);
  saida(m.sck, LOW);
  saida(m.sda, LOW);
  if (m.dc >= 0) saida(m.dc, HIGH);
}

void escreve(const Mapa &m, uint8_t cmd, const uint8_t *d, int n) {
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, cmd, false, false);
  for (int i = 0; i < n; i++) enviaByte(m, d[i], true, false);
  digitalWrite(GPIO_[m.cs], HIGH);
}

void le(const Mapa &m, uint8_t cmd, bool pullup, int presoBaixo, uint32_t r[N]) {
  for (int i = 0; i < N; i++) r[i] = 0;
  preparaBarramento(m);
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, cmd, false, true);
  solta(m.sda, pullup);
  digitalWrite(GPIO_[m.sck], LOW);
  if (m.dc >= 0) digitalWrite(GPIO_[m.dc], HIGH);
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

bool valido(uint32_t v) {
  uint32_t x = v & 0x7FFFFFFFUL;
  return v != 0 && v != 0xFFFFFFFFUL && x != 0 && x != 0x7FFFFFFFUL;
}

// Resposta real: igual com pull-up e pull-down no SDA e com bits variados.
bool resposta(const Mapa &m, uint8_t cmd, int presoBaixo, int &pino, uint32_t &valor) {
  uint32_t a[N], b[N], c[N];
  le(m, cmd, true, presoBaixo, a);
  le(m, cmd, false, presoBaixo, b);
  le(m, cmd, true, presoBaixo, c);
  for (int i = 0; i < N; i++) {
    if ((usado(m, i) && i != m.sda) || i == presoBaixo) continue;
    if (a[i] == b[i] && a[i] == c[i] && valido(a[i])) { pino = i; valor = a[i]; return true; }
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

void imprimeMapa(const Mapa &m) {
  Serial.printf("CS=FPC %d  SCK=FPC %d  SDA=FPC %d  ", FPC[m.cs], FPC[m.sck], FPC[m.sda]);
  if (m.dc >= 0) Serial.printf("D/C=FPC %d  (4 fios)", FPC[m.dc]);
  else Serial.print("sem D/C (3 fios)");
  Serial.print("  outros:");
  for (int i = 0; i < N; i++) if (!usado(m, i)) Serial.printf(" FPC %d", FPC[i]);
  Serial.println();
}

void relatorio(const Mapa &m, uint8_t cmd, int pino, uint32_t ref) {
  Serial.println("\n*** CONTROLADOR RESPONDEU ***");
  imprimeMapa(m);
  if (pino != m.sda) Serial.printf("  Leitura pelo FPC %d (SDO)\n", FPC[pino]);
  const uint8_t cmds[] = {0x04, 0x09, 0xDA, 0xDB, 0xDC, 0xD3};
  for (uint8_t c : cmds) {
    uint32_t r[N];
    le(m, c, true, -1, r);
    uint32_t s = r[pino] << 1;
    Serial.printf("  cmd 0x%02X: direto %02X %02X %02X %02X | descartando 1 bit %02X %02X %02X\n", c,
                  (unsigned)(r[pino] >> 24) & 0xFF, (unsigned)(r[pino] >> 16) & 0xFF,
                  (unsigned)(r[pino] >> 8) & 0xFF, (unsigned)r[pino] & 0xFF,
                  (unsigned)(s >> 24) & 0xFF, (unsigned)(s >> 16) & 0xFF, (unsigned)(s >> 8) & 0xFF);
  }
  for (int i = 0; i < N; i++) {
    if (usado(m, i) || i == pino) continue;
    saida(i, LOW);
    delay(10);
    int p; uint32_t v;
    bool ok = resposta(m, cmd, i, p, v) && v == ref;
    solta(i, true);
    delay(125);
    Serial.printf("  FPC %d: %s\n", FPC[i], ok ? "sem efeito na leitura (talvez TE ou nao usado)" : "RST");
  }
}

// Gera as combinacoes: 4 fios (120) e depois 3 fios (60)
int total() { return 120 + 60; }
bool combinacao(int idx, Mapa &m) {
  int n = 0;
  for (int w = 4; w >= 3; w--)
    for (int cs = 0; cs < N; cs++)
      for (int sck = 0; sck < N; sck++)
        for (int sda = 0; sda < N; sda++)
          for (int dc = (w == 4 ? 0 : -1); dc < (w == 4 ? N : 0); dc++) {
            if (cs == sck || cs == sda || sck == sda) continue;
            if (w == 4 && (dc == cs || dc == sck || dc == sda)) continue;
            if (n++ == idx) { m = {cs, sck, sda, dc}; return true; }
          }
  return false;
}

void quadradoVermelho(const Mapa &m) {
  const uint8_t cor16[] = {0x05}, cor18[] = {0x06};
  const uint8_t ca[] = {0, 20, 0, 99}, ra[] = {0, 30, 0, 109};
  pulsaReset(m);
  escreve(m, 0x01, nullptr, 0); delay(130);  // reset por software
  escreve(m, 0x11, nullptr, 0); delay(130);  // sleep out
  escreve(m, 0x3A, cor16, 1);
  escreve(m, 0x29, nullptr, 0);              // display on
  escreve(m, 0x2A, ca, 4);
  escreve(m, 0x2B, ra, 4);
  digitalWrite(GPIO_[m.cs], LOW);
  enviaByte(m, 0x2C, false, false);
  for (int p = 0; p < 80 * 80; p++) { enviaByte(m, 0xF8, true, false); enviaByte(m, 0x00, true, false); }
  digitalWrite(GPIO_[m.cs], HIGH);
  (void)cor18;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  for (int i = 0; i < N; i++) solta(i, true);

  Serial.println("ETAPA 1: leitura do ID (4 fios e 3 fios)");
  int achados = 0;
  Mapa m;
  for (int idx = 0; combinacao(idx, m); idx++) {
    if (idx % 36 == 35) Serial.printf("%d%%\n", (idx + 1) * 100 / total());
    pulsaReset(m);
    const uint8_t cmds[] = {0x04, 0x09, 0xDA};
    for (uint8_t c : cmds) {
      int pino; uint32_t v;
      if (resposta(m, c, -1, pino, v)) { achados++; relatorio(m, c, pino, v); break; }
    }
  }
  Serial.printf("\nEtapa 1: %d combinacao(oes) com resposta\n", achados);

  if (achados == 0) {
    Serial.println("\nETAPA 2: teste visual. Ligue o backlight e olhe a tela.");
    Serial.println("Anote o numero quando aparecer um quadrado vermelho (ou qualquer mudanca na tela).");
    delay(5000);
    T_US = 1;
    for (int idx = 0; combinacao(idx, m); idx++) {
      Serial.printf("#%03d  ", idx);
      imprimeMapa(m);
      quadradoVermelho(m);
      delay(1500);
    }
  }
  for (int i = 0; i < N; i++) solta(i, true);
  Serial.println("\nFim.");
}

void loop() { delay(1000); }
