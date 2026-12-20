/*
  Descobre o pinout de um display com barramento paralelo 8080 de 8 bits.
  Usado no TM030HDH02 (conector B2B de 24 pinos). ESP32 comum (WROOM).

  Numeracao: fileira esquerda E1..E12, direita D1..D12 (ver README).

  LIGACOES
    D9  (IOVCC)  -> 3V3 atraves de 22 ohms
    D10 (VCI)    -> 3V3 atraves de 22 ohms
    E7           -> deixe DESLIGADO na primeira tentativa (veja o texto)
    E8, E9, D7   -> GND
    100 nF + 1 uF do D9 e do D10 para o GND, perto do conector
    Backlight: nao e necessario
    Os 15 sinais, CADA UM com 1 k em serie, conforme a tabela PINO[] abaixo.

  Monitor serial: 115200. Duracao: cerca de 1 a 2 minutos.

  Etapas
    A) Com CS e RD em nivel baixo o controlador aciona o barramento de dados:
       acha o par CS/RD e os 8 pinos de dados.
    B) Acha WR e RS e qual pino de dados e o bit 2 (o comando 0x04 so tem esse bit).
    C) Acha a ordem dos outros 7 bits: a ordem certa faz 0xDA/0xDB/0xDC
       devolverem os mesmos bytes do ID lido pelo 0x04.
    D) Identifica RST e TE entre os pinos que sobraram.
*/
#include <Arduino.h>
#include <algorithm>

const int N = 15;
const char *NOME[N] = {"E1", "E2", "E3", "E4", "E5", "E6", "E10", "E11",
                       "D1", "D2", "D3", "D4", "D5", "D6", "D8"};
const int PINO[N]   = { 4,   13,   14,   16,   17,   18,   19,    21,
                        22,   23,   25,   26,   27,   32,   33};

int CS = -1, RD = -1, WR = -1, RS = -1;
int DSET[8];      // pinos de dados, na ordem em que foram achados
int D[8];         // D[k] = pino do bit k (depois da etapa C)

void solta(int i, bool up) { pinMode(PINO[i], up ? INPUT_PULLUP : INPUT_PULLDOWN); }
void saida(int i, int v) {
  digitalWrite(PINO[i], v);
  pinMode(PINO[i], OUTPUT);
  digitalWrite(PINO[i], v);
}
void soltaTudo() { for (int i = 0; i < N; i++) solta(i, true); }
bool ehDado(int i) { for (int k = 0; k < 8; k++) if (DSET[k] == i) return true; return false; }

// ---------- Etapa A ----------
// O pino p e acionado pelo display? (le igual com pull-up e pull-down)
bool acionado(int p, int rd, bool rdBaixo) {
  solta(p, true);
  if (rdBaixo) digitalWrite(PINO[rd], LOW);
  delayMicroseconds(5);
  int a = digitalRead(PINO[p]);
  digitalWrite(PINO[rd], HIGH);
  solta(p, false);
  if (rdBaixo) digitalWrite(PINO[rd], LOW);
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
    for (int rd = cs + 1; rd < N; rd++) {   // CS e RD sao simetricos aqui
      soltaTudo();
      saida(cs, HIGH);
      saida(rd, HIGH);
      delay(10);
      digitalWrite(PINO[cs], LOW);
      int lista[N], n = 0;
      for (int p = 0; p < N; p++) {
        if (p == cs || p == rd) continue;
        bool comRD = acionado(p, rd, true);
        bool semRD = acionado(p, rd, false);
        delay(10);  // se p for o RST, da tempo de o controlador voltar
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

// ---------- Barramento ----------
void dadosSaida(uint8_t v) { for (int k = 0; k < 8; k++) saida(D[k], (v >> k) & 1); }
void dadosEntrada(bool up) { for (int k = 0; k < 8; k++) solta(D[k], up); }
uint8_t lerDados() {
  uint8_t v = 0;
  for (int k = 0; k < 8; k++) if (digitalRead(PINO[D[k]])) v |= 1 << k;
  return v;
}
void pulsoWR() { digitalWrite(PINO[WR], LOW); delayMicroseconds(1); digitalWrite(PINO[WR], HIGH); delayMicroseconds(1); }

void preparaControle() {
  saida(CS, HIGH); saida(RD, HIGH); saida(WR, HIGH); saida(RS, HIGH);
}
void escreve(uint8_t cmd, const uint8_t *p, int n) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  dadosSaida(cmd); pulsoWR();
  digitalWrite(PINO[RS], HIGH);
  for (int i = 0; i < n; i++) { dadosSaida(p[i]); pulsoWR(); }
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}
void le(uint8_t cmd, uint8_t *buf, int n, bool up) {
  digitalWrite(PINO[CS], LOW);
  digitalWrite(PINO[RS], LOW);
  dadosSaida(cmd); pulsoWR();
  dadosEntrada(up);
  digitalWrite(PINO[RS], HIGH);
  for (int i = 0; i < n; i++) {
    digitalWrite(PINO[RD], LOW);
    delayMicroseconds(3);
    buf[i] = lerDados();
    digitalWrite(PINO[RD], HIGH);
    delayMicroseconds(1);
  }
  digitalWrite(PINO[CS], HIGH);
  dadosEntrada(true);
}

void pulsaResetSobras() {
  for (int i = 0; i < N; i++)
    if (!ehDado(i) && i != CS && i != RD && i != WR && i != RS) saida(i, LOW);
  delayMicroseconds(50);
  for (int i = 0; i < N; i++)
    if (!ehDado(i) && i != CS && i != RD && i != WR && i != RS) solta(i, true);
  delay(130);
}

// ---------- Etapa B ----------
int bit2 = -1;
uint8_t idBruto[3];

bool etapaB() {
  Serial.println("Etapa B: procurando WR, RS e o bit 2...");
  for (int c = 0; c < nCand; c++)
    for (int ori = 0; ori < 2; ori++) {
      CS = ori ? candRD[c] : candCS[c];
      RD = ori ? candCS[c] : candRD[c];
      for (int k = 0; k < 8; k++) { DSET[k] = candD[c][k]; D[k] = DSET[k]; }
      int sobra[N], ns = 0;
      for (int i = 0; i < N; i++) if (!ehDado(i) && i != CS && i != RD) sobra[ns++] = i;
      for (int a = 0; a < ns; a++)
        for (int b = 0; b < ns; b++) {
          if (a == b) continue;
          WR = sobra[a]; RS = sobra[b];
          soltaTudo();
          preparaControle();
          pulsaResetSobras();
          uint8_t base[4];
          le(0x00, base, 4, true);
          for (int j = 0; j < 8; j++) {
            uint8_t x[4], y[4];
            le(1 << j, x, 4, true);
            le(1 << j, y, 4, false);
            delay(10);
            bool igual = !memcmp(x, y, 4);
            bool util = (x[1] | x[2] | x[3]) != 0 && (x[1] & x[2] & x[3]) != 0xFF;
            bool mudou = memcmp(x + 1, base + 1, 3) != 0;
            if (igual && util && mudou) {
              bit2 = DSET[j];
              memcpy(idBruto, x + 1, 3);
              Serial.printf("  CS=%s RD=%s WR=%s RS=%s, bit 2 = %s, ID bruto %02X %02X %02X\n",
                            NOME[CS], NOME[RD], NOME[WR], NOME[RS], NOME[bit2],
                            idBruto[0], idBruto[1], idBruto[2]);
              return true;
            }
          }
        }
    }
  return false;
}

// ---------- Etapa C ----------
uint8_t decodifica(uint8_t bruto) {   // bruto esta na ordem de DSET
  uint8_t v = 0;
  for (int k = 0; k < 8; k++)
    for (int m = 0; m < 8; m++)
      if (DSET[m] == D[k] && (bruto >> m) & 1) v |= 1 << k;
  return v;
}

// Escreve um registrador e le de volta: so confere se a ordem estiver certa
// (o valor passa pela mesma permutacao na ida e na volta; os codigos de comando nao).
int idaVolta(uint8_t cmdW, uint8_t cmdR, uint8_t v) {
  escreve(cmdW, &v, 1);
  uint8_t r[2];
  le(cmdR, r, 2, true);
  return r[1] == v ? 1 : 0;
}

bool etapaC(uint8_t id[3]) {
  Serial.println("Etapa C: procurando a ordem dos bits (5040 tentativas)...");
  int resto[7], n = 0;
  for (int k = 0; k < 8; k++) if (DSET[k] != bit2) resto[n++] = DSET[k];
  std::sort(resto, resto + 7);
  const int pos[7] = {0, 1, 3, 4, 5, 6, 7};
  const uint8_t cmd[3] = {0xDA, 0xDB, 0xDC};
  static int cand[64][8];
  int nc = 0, tent = 0;
  do {
    D[2] = bit2;
    for (int i = 0; i < 7; i++) D[pos[i]] = resto[i];
    uint8_t t[3];
    for (int i = 0; i < 3; i++) t[i] = decodifica(idBruto[i]);
    bool ok = (t[0] | t[1] | t[2]) != 0;
    for (int i = 0; i < 3 && ok; i++) {
      uint8_t r[2];
      le(cmd[i], r, 2, true);
      ok = r[1] == t[i];
    }
    if (ok && nc < 64) { memcpy(cand[nc], D, sizeof D); nc++; }
    if (++tent % 1008 == 0) Serial.printf("  %d%%\n", tent * 100 / 5040);
  } while (std::next_permutation(resto, resto + 7));
  if (nc == 0) return false;

  // Desempate: MADCTL (0x36/0x0B), COLMOD (0x3A/0x0C), brilho (0x51/0x52)
  int melhor = -1, nota = -1, empates = 0;
  for (int c = 0; c < nc; c++) {
    memcpy(D, cand[c], sizeof D);
    pulsaResetSobras();
    int s = idaVolta(0x36, 0x0B, 0xA8) + idaVolta(0x3A, 0x0C, 0x55) + idaVolta(0x51, 0x52, 0x5A);
    if (s > nota) { nota = s; melhor = c; empates = 1; } else if (s == nota) empates++;
  }
  memcpy(D, cand[melhor], sizeof D);
  for (int i = 0; i < 3; i++) id[i] = decodifica(idBruto[i]);
  Serial.printf("  %d ordem(ns) compativel(is) com o ID; desempate %d/3", nc, nota);
  if (empates > 1) Serial.printf(", ainda ha %d empatadas: confira as cores no teste de imagem", empates);
  Serial.println();
  pulsaResetSobras();
  return true;
}

// ---------- Etapa D ----------
void etapaD(const uint8_t id[3]) {
  int sobra[N], ns = 0;
  for (int i = 0; i < N; i++)
    if (!ehDado(i) && i != CS && i != RD && i != WR && i != RS) sobra[ns++] = i;
  int rst = -1;
  for (int s = 0; s < ns; s++) {
    saida(sobra[s], LOW);
    delay(10);
    uint8_t r[4];
    le(0x04, r, 4, true);
    solta(sobra[s], true);
    delay(130);
    if (memcmp(r + 1, id, 3) != 0) { rst = sobra[s]; Serial.printf("  RST = %s\n", NOME[rst]); }
  }
  pulsaResetSobras();
  escreve(0x11, nullptr, 0); delay(130);
  escreve(0x29, nullptr, 0); delay(20);
  const uint8_t zero = 0;
  escreve(0x35, &zero, 1);
  delay(50);
  for (int s = 0; s < ns; s++) {
    if (sobra[s] == rst) continue;
    int ant = digitalRead(PINO[sobra[s]]), sub = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 500) {
      int x = digitalRead(PINO[sobra[s]]);
      if (x && !ant) sub++;
      ant = x;
      delayMicroseconds(10);
    }
    if (sub >= 10 && sub <= 100) Serial.printf("  TE  = %s (~%d Hz)\n", NOME[sobra[s]], sub * 2);
    else Serial.printf("  %s: sem funcao identificada\n", NOME[sobra[s]]);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  soltaTudo();

  etapaA();
  if (nCand == 0) { Serial.println("\nNenhum par aciona 8 pinos. Veja as linhas acima e me mande a saida."); return; }
  if (!etapaB()) { Serial.println("\nEtapa B sem resposta. Me mande a saida."); soltaTudo(); return; }
  uint8_t id[3];
  if (!etapaC(id)) {
    Serial.println("\nEtapa C nao achou a ordem. Me mande a saida (o ID bruto ajuda).");
    soltaTudo();
    return;
  }

  Serial.println("\n*** PINOUT ENCONTRADO ***");
  Serial.printf("  ID (0x04): %02X %02X %02X\n", id[0], id[1], id[2]);
  Serial.printf("  CS = %s\n  RD = %s\n  WR = %s\n  RS (D/C) = %s\n", NOME[CS], NOME[RD], NOME[WR], NOME[RS]);
  for (int k = 0; k < 8; k++) Serial.printf("  DB%d = %s\n", k, NOME[D[k]]);
  uint8_t r[5];
  le(0xD3, r, 5, true);
  Serial.printf("  cmd 0xD3: %02X %02X %02X %02X %02X\n", r[0], r[1], r[2], r[3], r[4]);
  etapaD(id);
  soltaTudo();
  Serial.println("\nFim.");
}

void loop() { delay(1000); }
