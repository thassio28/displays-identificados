/*
  Descobre o pinout de um display paralelo 8080 de 8 bits.
  Funciona com controladores de dois tipos:
    - MIPI DCS (ST7789, ILI9341...): comandos de 1 byte, ID pelo comando 0x04
    - Registrador de indice (ILI9225, ILI9325, LGDP4524...): indice de 16 bits,
      ID lido no registrador 0x00
  ESP32 comum (WROOM).

  LIGACOES (confira com as medicoes antes de alimentar)
    Alimentacao (VCI e IOVCC) -> 3V3 por 22 ohms, com 100 nF + 1 uF ao GND
    GND                       -> GND
    Backlight e touch         -> nao ligar
    Os sinais, CADA UM com 1 k em serie, conforme NOME[] e PINO[] abaixo.
    Para outro display, escreva um novo bloco de configuracao com os nomes
    dos pinos de sinal e os GPIOs usados.

  Monitor serial: 115200. Mande toda a saida.

  Etapas
    A) Com CS e RD em nivel baixo o controlador aciona o barramento:
       acha o par CS/RD e os 8 pinos de dados.
    B) Tipo registrador: escreve o indice 0x0000 (igual em qualquer ordem de bits),
       le o ID e acha WR e RS. Depois acha a ordem dos bits comparando com IDs
       conhecidos e confirma escrevendo e relendo registradores.
    C) Se nao for desse tipo, tenta o tipo MIPI DCS (como nas varreduras anteriores).
    D) Identifica o RST e, nos controladores MIPI, o TE.
*/
#include <Arduino.h>
#include <algorithm>

// ---------- Configuracao: escolha o display ----------
#ifndef DISPLAY_CFG
#define DISPLAY_CFG 3   // 1 = TM030HDH02, 2 = FPC-T20B2202, 3 = 024HDHG23 (pinos 11-18), 4 = 024HDHG23 (pinos 21-28)
#endif

#if DISPLAY_CFG == 1
// TM030HDH02: 15 sinais (fileiras E e D do conector B2B)
const int N = 15;
const char *NOME[N] = {"E1", "E2", "E3", "E4", "E5", "E6", "E10", "E11",
                       "D1", "D2", "D3", "D4", "D5", "D6", "D8"};
const int PINO[N]   = { 4,   13,   14,   16,   17,   18,   19,    21,
                        22,   23,   25,   26,   27,   32,   33};
#elif DISPLAY_CFG == 3 || DISPLAY_CFG == 4
// 024HDHG23: 8 candidatos a controle (6, 7, 8, 9, 30, 32, 33, 34) e 8 pinos de
// dados de uma das pontas do barramento de 18 bits. Comandos e ID passam so por
// DB0-DB7, entao basta ligar a ponta certa. Os outros 10 dados: GND por 10 k.
const int N = 16;
#if DISPLAY_CFG == 3
const char *NOME[N] = {"6", "7", "8", "9", "30", "32", "33", "34",
                       "11", "12", "13", "14", "15", "16", "17", "18"};
#else
const char *NOME[N] = {"6", "7", "8", "9", "30", "32", "33", "34",
                       "21", "22", "23", "24", "25", "26", "27", "28"};
#endif
const int PINO[N]   = { 4,  13,  14,  16,  17,   18,   19,   21,
                        22,   23,   25,   26,   27,   32,   33,    5};
#else
// FPC-T20B2202: 13 sinais (pinos 8 a 20)
const int N = 13;
const char *NOME[N] = {"8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20"};
const int PINO[N]   = { 4,  13,   14,   16,   17,   18,   19,   21,   22,   23,   25,   26,   27};
#endif

int CS = -1, RD = -1, WR = -1, RS = -1;
int DSET[8];   // pinos de dados na ordem em que foram achados
int D[8];      // D[k] = pino do bit k

void solta(int i, bool up) { pinMode(PINO[i], up ? INPUT_PULLUP : INPUT_PULLDOWN); }
void saida(int i, int v) { digitalWrite(PINO[i], v); pinMode(PINO[i], OUTPUT); digitalWrite(PINO[i], v); }
void soltaTudo() { for (int i = 0; i < N; i++) solta(i, true); }
bool ehDado(int i) { for (int k = 0; k < 8; k++) if (DSET[k] == i) return true; return false; }
bool ehControle(int i) { return i == CS || i == RD || i == WR || i == RS; }

// ================= Etapa A =================
// O pino p e acionado pelo display? (le igual com pull-up e pull-down).
// O RD fica baixo durante as duas leituras: cada pulso de RD pode avancar o byte lido.
bool acionado(int p, int rd, bool rdBaixo) {
  solta(p, true);
  if (rdBaixo) digitalWrite(PINO[rd], LOW);
  delayMicroseconds(5);
  int a = digitalRead(PINO[p]);
  solta(p, false);
  delayMicroseconds(5);
  int b = digitalRead(PINO[p]);
  digitalWrite(PINO[rd], HIGH);
  solta(p, true);
  return a == b;
}

int candCS[40], candRD[40], candD[40][8], nCand = 0;

void etapaA() {
  Serial.println("Etapa A: procurando CS, RD e dados...");
  for (int cs = 0; cs < N; cs++)
    for (int rd = cs + 1; rd < N; rd++) {
      soltaTudo();
      saida(cs, HIGH); saida(rd, HIGH);
      delay(10);
      digitalWrite(PINO[cs], LOW);
      int lista[N], n = 0;
      for (int p = 0; p < N; p++) {
        if (p == cs || p == rd) continue;
        bool comRD = acionado(p, rd, true);
        bool semRD = acionado(p, rd, false);
        delay(10);
        if (comRD && !semRD) lista[n++] = p;
      }
      digitalWrite(PINO[cs], HIGH);
      if (n == 8 && nCand < 40) {
        candCS[nCand] = cs; candRD[nCand] = rd;
        for (int k = 0; k < 8; k++) candD[nCand][k] = lista[k];
        nCand++;
        Serial.printf("  par %s/%s aciona 8 pinos:", NOME[cs], NOME[rd]);
        for (int k = 0; k < 8; k++) Serial.printf(" %s", NOME[lista[k]]);
        Serial.println();
      } else if (n >= 4) {
        Serial.printf("  par %s/%s aciona %d pinos (esperado 8)\n", NOME[cs], NOME[rd], n);
      }
    }
  soltaTudo();
}

// ================= Barramento =================
void dadosSaida(uint8_t v) { for (int k = 0; k < 8; k++) saida(D[k], (v >> k) & 1); }
void dadosEntrada(bool up) { for (int k = 0; k < 8; k++) solta(D[k], up); }
uint8_t lerDados() {
  uint8_t v = 0;
  for (int k = 0; k < 8; k++) if (digitalRead(PINO[D[k]])) v |= 1 << k;
  return v;
}
void pulsoWR() {
  delayMicroseconds(1);
  digitalWrite(PINO[WR], LOW); delayMicroseconds(1);
  digitalWrite(PINO[WR], HIGH); delayMicroseconds(1);
}
void byteW(uint8_t v) { dadosSaida(v); pulsoWR(); }
uint8_t byteR() {
  digitalWrite(PINO[RD], LOW); delayMicroseconds(3);
  uint8_t v = lerDados();
  digitalWrite(PINO[RD], HIGH); delayMicroseconds(1);
  return v;
}
void preparaControle() { saida(CS, HIGH); saida(RD, HIGH); saida(WR, HIGH); saida(RS, HIGH); }

void pulsaResetSobras() {
  for (int i = 0; i < N; i++) if (!ehDado(i) && !ehControle(i)) saida(i, LOW);
  delayMicroseconds(50);
  for (int i = 0; i < N; i++) if (!ehDado(i) && !ehControle(i)) solta(i, true);
  delay(130);
}

// --- tipo registrador (indice de 16 bits) ---
void leReg(uint16_t idx, uint8_t *buf, int n, bool up) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  byteW(idx >> 8); byteW(idx);
  dadosEntrada(up);
  digitalWrite(PINO[RS], HIGH);
  for (int i = 0; i < n; i++) buf[i] = byteR();
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}
void escreveReg(uint16_t idx, uint16_t val) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  byteW(idx >> 8); byteW(idx);
  digitalWrite(PINO[RS], HIGH);
  byteW(val >> 8); byteW(val);
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}

// --- tipo MIPI DCS (comando de 1 byte) ---
void leCmd(uint8_t cmd, uint8_t *buf, int n, bool up) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  byteW(cmd);
  dadosEntrada(up);
  digitalWrite(PINO[RS], HIGH);
  for (int i = 0; i < n; i++) buf[i] = byteR();
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}
void escreveCmd(uint8_t cmd, const uint8_t *p, int n) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  byteW(cmd);
  digitalWrite(PINO[RS], HIGH);
  for (int i = 0; i < n; i++) byteW(p[i]);
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}

uint8_t decodifica(uint8_t bruto) {   // bruto na ordem de DSET -> ordem de D
  uint8_t v = 0;
  for (int k = 0; k < 8; k++)
    for (int m = 0; m < 8; m++)
      if (DSET[m] == D[k] && ((bruto >> m) & 1)) v |= 1 << k;
  return v;
}
void usaCandidato(int c, int ori) {
  CS = ori ? candRD[c] : candCS[c];
  RD = ori ? candCS[c] : candRD[c];
  for (int k = 0; k < 8; k++) { DSET[k] = candD[c][k]; D[k] = DSET[k]; }
}
bool util(const uint8_t *b, int n) {
  bool zero = true, ff = true;
  for (int i = 0; i < n; i++) { if (b[i]) zero = false; if (b[i] != 0xFF) ff = false; }
  return !zero && !ff;
}

// ================= Etapa B: tipo registrador =================
const uint16_t IDS[] = {0x9225, 0x4524, 0x9325, 0x9328, 0x9320, 0x9331, 0x9335, 0x7783, 0x9226, 0x8340, 0x4535, 0x1505};
const int NIDS = sizeof(IDS) / sizeof(IDS[0]);
uint16_t idReg = 0;

// Testes de ida e volta: o valor passa pela mesma permutacao na escrita e na
// leitura, entao so confere se os indices (codigos) estiverem na ordem certa.
const uint16_t RT_IDX[] = {0x0020, 0x0021, 0x0036, 0x0037, 0x0038, 0x0039, 0x0003};
const uint16_t RT_VAL[] = {0x0055, 0x0033, 0x005A, 0x0021, 0x0066, 0x0012, 0x1030};
int idaVoltaReg() {
  int s = 0;
  for (int i = 0; i < 7; i++) {
    uint16_t v = RT_VAL[i];
    uint8_t e[2] = {(uint8_t)(v >> 8), (uint8_t)v};
    // codifica o valor e o indice na ordem D
    digitalWrite(PINO[CS], LOW);
    digitalWrite(PINO[RS], LOW);
    byteW(RT_IDX[i] >> 8); byteW(RT_IDX[i]);
    digitalWrite(PINO[RS], HIGH);
    byteW(e[0]); byteW(e[1]);
    digitalWrite(PINO[CS], HIGH);
    uint8_t r[3];
    leReg(RT_IDX[i], r, 3, true);
    if ((r[0] == e[0] && r[1] == e[1]) || (r[1] == e[0] && r[2] == e[1])) s++;
  }
  return s;
}

bool etapaB_reg() {
  Serial.println("Etapa B: tipo registrador (ID no registrador 0x00)...");
  for (int c = 0; c < nCand; c++)
    for (int ori = 0; ori < 2; ori++) {
      usaCandidato(c, ori);
      int sobra[N], ns = 0;
      for (int i = 0; i < N; i++) if (!ehDado(i) && i != CS && i != RD) sobra[ns++] = i;
      for (int a = 0; a < ns; a++)
        for (int b = 0; b < ns; b++) {
          if (a == b) continue;
          WR = sobra[a]; RS = sobra[b];
          soltaTudo();
          preparaControle();
          pulsaResetSobras();
          uint8_t x[4], y[4], z[4];
          leReg(0x0000, x, 4, true);
          leReg(0x0000, y, 4, false);
          leReg(0xFFFF, z, 4, true);     // outro indice: a leitura tem de mudar
          if (memcmp(x, y, 4) || !util(x, 4) || !memcmp(x, z, 4)) continue;
          Serial.printf("  CS=%s RD=%s WR=%s RS=%s: registrador 0x00 bruto %02X %02X %02X %02X\n",
                        NOME[CS], NOME[RD], NOME[WR], NOME[RS], x[0], x[1], x[2], x[3]);

          // Ordem dos bits: compara com IDs conhecidos (com e sem byte dummy)
          static int cand[256][8];
          static uint16_t candId[256];
          int nc = 0;
          int p[8];
          for (int k = 0; k < 8; k++) p[k] = DSET[k];
          std::sort(p, p + 8);
          do {
            for (int k = 0; k < 8; k++) D[k] = p[k];
            uint8_t d0 = decodifica(x[0]), d1 = decodifica(x[1]), d2 = decodifica(x[2]);
            uint16_t v0 = (d0 << 8) | d1, v1 = (d1 << 8) | d2;
            for (int i = 0; i < NIDS && nc < 256; i++)
              if (v0 == IDS[i] || v1 == IDS[i]) { memcpy(cand[nc], D, sizeof D); candId[nc] = IDS[i]; nc++; }
          } while (std::next_permutation(p, p + 8));
          if (nc == 0) {
            Serial.println("  ...nenhum ID conhecido bate com esse valor.");
            for (int k = 0; k < 8; k++) D[k] = DSET[k];
            continue;
          }
          int melhor = 0, nota = -1, empates = 0;
          for (int i = 0; i < nc; i++) {
            memcpy(D, cand[i], sizeof D);
            pulsaResetSobras();
            int s = idaVoltaReg();
            if (s > nota) { nota = s; melhor = i; empates = 1; } else if (s == nota) empates++;
          }
          memcpy(D, cand[melhor], sizeof D);
          idReg = candId[melhor];
          Serial.printf("  ID 0x%04X; %d ordem(ns) compativel(is), desempate %d/7", idReg, nc, nota);
          if (empates > 1) Serial.printf(", ainda ha %d empatadas: o teste de imagem decide", empates);
          Serial.println();
          return true;
        }
    }
  return false;
}

// ================= Etapa C: tipo MIPI DCS =================
uint8_t idBruto[3];
int bit2 = -1;

int idaVoltaCmd(uint8_t w, uint8_t r, uint8_t v) {
  escreveCmd(w, &v, 1);
  uint8_t b[2];
  leCmd(r, b, 2, true);
  return b[1] == v ? 1 : 0;
}

bool etapaC_dcs(uint8_t id[3]) {
  Serial.println("Etapa C: tipo MIPI DCS (ID pelo comando 0x04)...");
  bool achou = false;
  for (int c = 0; c < nCand && !achou; c++)
    for (int ori = 0; ori < 2 && !achou; ori++) {
      usaCandidato(c, ori);
      int sobra[N], ns = 0;
      for (int i = 0; i < N; i++) if (!ehDado(i) && i != CS && i != RD) sobra[ns++] = i;
      for (int a = 0; a < ns && !achou; a++)
        for (int b = 0; b < ns && !achou; b++) {
          if (a == b) continue;
          WR = sobra[a]; RS = sobra[b];
          soltaTudo(); preparaControle(); pulsaResetSobras();
          uint8_t base[4];
          leCmd(0x00, base, 4, true);
          for (int j = 0; j < 8 && !achou; j++) {
            uint8_t x[4], y[4];
            leCmd(1 << j, x, 4, true);
            leCmd(1 << j, y, 4, false);
            delay(10);
            if (!memcmp(x, y, 4) && util(x + 1, 3) && memcmp(x + 1, base + 1, 3)) {
              bit2 = DSET[j]; memcpy(idBruto, x + 1, 3); achou = true;
              Serial.printf("  CS=%s RD=%s WR=%s RS=%s, bit 2 = %s, ID bruto %02X %02X %02X\n",
                            NOME[CS], NOME[RD], NOME[WR], NOME[RS], NOME[bit2], idBruto[0], idBruto[1], idBruto[2]);
            }
          }
        }
    }
  if (!achou) return false;

  int resto[7], n = 0;
  for (int k = 0; k < 8; k++) if (DSET[k] != bit2) resto[n++] = DSET[k];
  std::sort(resto, resto + 7);
  const int pos[7] = {0, 1, 3, 4, 5, 6, 7};
  const uint8_t cmd[3] = {0xDA, 0xDB, 0xDC};
  static int cand[64][8];
  int nc = 0;
  do {
    D[2] = bit2;
    for (int i = 0; i < 7; i++) D[pos[i]] = resto[i];
    uint8_t t[3];
    for (int i = 0; i < 3; i++) t[i] = decodifica(idBruto[i]);
    bool ok = util(t, 3);
    for (int i = 0; i < 3 && ok; i++) { uint8_t r[2]; leCmd(cmd[i], r, 2, true); ok = r[1] == t[i]; }
    if (ok && nc < 64) { memcpy(cand[nc], D, sizeof D); nc++; }
  } while (std::next_permutation(resto, resto + 7));
  if (nc == 0) return false;
  int melhor = 0, nota = -1, empates = 0;
  for (int c = 0; c < nc; c++) {
    memcpy(D, cand[c], sizeof D);
    pulsaResetSobras();
    int s = idaVoltaCmd(0x36, 0x0B, 0xA8) + idaVoltaCmd(0x3A, 0x0C, 0x55) + idaVoltaCmd(0x51, 0x52, 0x5A);
    if (s > nota) { nota = s; melhor = c; empates = 1; } else if (s == nota) empates++;
  }
  memcpy(D, cand[melhor], sizeof D);
  for (int i = 0; i < 3; i++) id[i] = decodifica(idBruto[i]);
  Serial.printf("  %d ordem(ns) compativel(is), desempate %d/3", nc, nota);
  if (empates > 1) Serial.printf(", ainda ha %d empatadas: o teste de imagem decide", empates);
  Serial.println();
  return true;
}

// ================= Etapa D: RST e TE =================
void etapaD(bool tipoReg, const uint8_t id[3]) {
  int rst = -1;
  for (int i = 0; i < N; i++) {
    if (ehDado(i) || ehControle(i)) continue;
    saida(i, LOW);
    delay(10);
    bool responde;
    uint8_t r[4];
    if (tipoReg) {   // leitura ja sai na ordem certa de bits
      leReg(0x0000, r, 4, true);
      responde = ((r[0] << 8) | r[1]) == idReg || ((r[1] << 8) | r[2]) == idReg;
    } else {
      leCmd(0x04, r, 4, true);
      responde = !memcmp(r + 1, id, 3);
    }
    solta(i, true);
    delay(130);
    if (!responde) { rst = i; Serial.printf("  RST = %s\n", NOME[i]); }
  }
  if (tipoReg) {
    for (int i = 0; i < N; i++)
      if (!ehDado(i) && !ehControle(i) && i != rst) Serial.printf("  %s: sem funcao identificada\n", NOME[i]);
    return;
  }
  // TE: pulsa na taxa de quadros depois de 0x11, 0x29 e 0x35
  pulsaResetSobras();
  escreveCmd(0x11, nullptr, 0); delay(130);
  escreveCmd(0x29, nullptr, 0); delay(20);
  const uint8_t zero = 0;
  escreveCmd(0x35, &zero, 1);
  delay(50);
  for (int i = 0; i < N; i++) {
    if (ehDado(i) || ehControle(i) || i == rst) continue;
    int ant = digitalRead(PINO[i]), sub = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 500) {
      int x = digitalRead(PINO[i]);
      if (x && !ant) sub++;
      ant = x;
      delayMicroseconds(10);
    }
    if (sub >= 10 && sub <= 100) Serial.printf("  TE  = %s (~%d Hz)\n", NOME[i], sub * 2);
    else Serial.printf("  %s: sem funcao identificada\n", NOME[i]);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  soltaTudo();

  etapaA();
  if (nCand == 0) { Serial.println("\nNenhum par aciona 8 pinos. Me mande a saida."); return; }

  bool tipoReg = etapaB_reg();
  uint8_t id[3] = {0, 0, 0};
  if (!tipoReg && !etapaC_dcs(id)) {
    Serial.println("\nNenhum dos dois tipos respondeu. Me mande a saida.");
    soltaTudo();
    return;
  }

  Serial.println("\n*** PINOUT ENCONTRADO ***");
  if (tipoReg) Serial.printf("  Tipo registrador, ID 0x%04X\n", idReg);
  else Serial.printf("  Tipo MIPI DCS, ID %02X %02X %02X\n", id[0], id[1], id[2]);
  Serial.printf("  CS = %s\n  RD = %s\n  WR = %s\n  RS (D/C) = %s\n", NOME[CS], NOME[RD], NOME[WR], NOME[RS]);
  for (int k = 0; k < 8; k++) Serial.printf("  DB%d = %s\n", k, NOME[D[k]]);
  etapaD(tipoReg, id);
  soltaTudo();
  Serial.println("\nFim.");
}

void loop() { delay(1000); }
