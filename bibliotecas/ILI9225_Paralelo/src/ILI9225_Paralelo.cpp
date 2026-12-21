#include "ILI9225_Paralelo.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"

// Registro de saida do ESP32 (escreve varios pinos de uma vez)
#define SET_MASK(m) REG_WRITE(GPIO_OUT_W1TS_REG, (m))
#define CLR_MASK(m) REG_WRITE(GPIO_OUT_W1TC_REG, (m))

ILI9225_Paralelo::ILI9225_Paralelo(int8_t cs, int8_t rs, int8_t wr, int8_t rd, int8_t rst, const int8_t d[8])
    : Adafruit_GFX(ILI9225_LARGURA, ILI9225_ALTURA), _cs(cs), _rs(rs), _wr(wr), _rd(rd), _rst(rst) {
  for (int k = 0; k < 8; k++) _d[k] = d[k];
}

bool ILI9225_Paralelo::begin(bool lento) {
  if (!lento) _atraso = 0;
  else if (_atraso == 0) _atraso = 1;
  _maskD = 0;
  for (int k = 0; k < 8; k++) _maskD |= 1UL << _d[k];
  _maskWR = 1UL << _wr;
  _maskRS = 1UL << _rs;
  _maskCS = 1UL << _cs;
  for (int v = 0; v < 256; v++) {
    uint32_t m = 0;
    for (int k = 0; k < 8; k++) if (v & (1 << k)) m |= 1UL << _d[k];
    _tabela[v] = m;
  }

  const int8_t ctrl[] = {_cs, _rs, _wr, _rd, _rst};
  for (int8_t p : ctrl) if (p >= 0) { digitalWrite(p, HIGH); pinMode(p, OUTPUT); }
  for (int k = 0; k < 8; k++) pinMode(_d[k], OUTPUT);

  delay(100);  // o display precisa estabilizar depois de ligar
  digitalWrite(_cs, LOW);   // CS fica baixo: o barramento e so deste display

  // A primeira inicializacao depois de ligar pode falhar (o controlador fica
  // desalinhado em um byte). Confere os registradores e repete se precisar.
  for (int tentativa = 0; tentativa < 3; tentativa++) {
    inicializa();
    setRotation(0);
    if (_rd < 0) return true;
    if (leReg(0x07) == 0x1017 && leID() == 0x9225) return true;
  }
  return false;
}

// Zera o contador de metades do barramento de 8 bits: quatro escritas
// seguidas de 0x00 como indice (funcao de sincronizacao do ILI9225).
void ILI9225_Paralelo::sincroniza() {
  pinoRS(LOW);
  for (int i = 0; i < 4; i++) escreveByte(0x00);
  pinoRS(HIGH);
}

void ILI9225_Paralelo::inicializa() {
  if (_rst >= 0) {
    digitalWrite(_rst, LOW); delay(20);
    digitalWrite(_rst, HIGH); delay(150);
  }
  sincroniza();

  // Energizacao
  escreveReg(0x10, 0x0000); escreveReg(0x11, 0x0000); escreveReg(0x12, 0x0000);
  escreveReg(0x13, 0x0000); escreveReg(0x14, 0x0000);
  delay(40);
  escreveReg(0x11, 0x0018); escreveReg(0x12, 0x6121); escreveReg(0x13, 0x006F);
  escreveReg(0x14, 0x495F); escreveReg(0x10, 0x0800);
  delay(10);
  escreveReg(0x11, 0x103B);
  delay(50);

  escreveReg(0x01, 0x011C);  // 220 linhas
  escreveReg(0x02, 0x0100);  // inversao de linha
  escreveReg(0x03, 0x1030);  // modo de entrada (BGR = 1)
  escreveReg(0x07, 0x0000);
  escreveReg(0x08, 0x0808);
  escreveReg(0x0B, 0x1100);
  escreveReg(0x0C, 0x0000);
  escreveReg(0x0F, 0x0D01);
  escreveReg(0x15, 0x0020);
  escreveReg(0x20, 0x0000); escreveReg(0x21, 0x0000);
  escreveReg(0x30, 0x0000); escreveReg(0x31, 0x00DB); escreveReg(0x32, 0x0000);
  escreveReg(0x33, 0x0000); escreveReg(0x34, 0x00DB); escreveReg(0x35, 0x0000);
  escreveReg(0x36, 0x00AF); escreveReg(0x37, 0x0000);
  escreveReg(0x38, 0x00DB); escreveReg(0x39, 0x0000);

  // Gama
  escreveReg(0x50, 0x0000); escreveReg(0x51, 0x0808); escreveReg(0x52, 0x080A);
  escreveReg(0x53, 0x000A); escreveReg(0x54, 0x0A08); escreveReg(0x55, 0x0808);
  escreveReg(0x56, 0x0000); escreveReg(0x57, 0x0A00); escreveReg(0x58, 0x0710);
  escreveReg(0x59, 0x0710);

  escreveReg(0x07, 0x0012);
  delay(50);
  escreveReg(0x07, 0x1017);
}

// ---------------- Barramento ----------------
void ILI9225_Paralelo::escreveByte(uint8_t v) {
  if (_compat) {
    for (int k = 0; k < 8; k++) digitalWrite(_d[k], (v >> k) & 1);
    if (_atraso) delayMicroseconds(_atraso);
    digitalWrite(_wr, LOW);
    if (_atraso) delayMicroseconds(_atraso);
    digitalWrite(_wr, HIGH);
    if (_atraso) delayMicroseconds(_atraso);
    return;
  }
  CLR_MASK(_maskD | _maskWR);
  SET_MASK(_tabela[v]);
  if (_atraso) delayMicroseconds(_atraso);
  SET_MASK(_maskWR);
  if (_atraso) delayMicroseconds(_atraso);
}

// O RS precisa estar estavel antes da descida do WR seguinte. Com resistores
// em serie (1 k nos testes), a borda do RS demora: sem a pausa, o primeiro
// byte depois do indice era lido como parte do indice.
void ILI9225_Paralelo::pinoRS(int v) {
  if (_compat) digitalWrite(_rs, v);
  else if (v) SET_MASK(_maskRS);
  else CLR_MASK(_maskRS);
  if (_atraso) delayMicroseconds(2 * _atraso);
  else { for (volatile int i = 0; i < 4; i++) {} }
}

void ILI9225_Paralelo::indice(uint16_t reg) {
  pinoRS(LOW);
  escreveByte(reg >> 8);
  escreveByte(reg);
  pinoRS(HIGH);
}

void ILI9225_Paralelo::dado16(uint16_t v) {
  escreveByte(v >> 8);
  escreveByte(v);
}

void ILI9225_Paralelo::escreveReg(uint16_t reg, uint16_t valor) {
  indice(reg);
  dado16(valor);
}

uint16_t ILI9225_Paralelo::leReg(uint16_t reg) {
  if (_rd < 0) return 0;
  indice(reg);
  for (int k = 0; k < 8; k++) pinMode(_d[k], INPUT_PULLUP);
  uint16_t v = 0;
  for (int i = 0; i < 2; i++) {
    digitalWrite(_rd, LOW);
    delayMicroseconds(3);
    uint8_t b = 0;
    if (_compat) {
      for (int k = 0; k < 8; k++) if (digitalRead(_d[k])) b |= 1 << k;
    } else {
      uint32_t in = REG_READ(GPIO_IN_REG);
      for (int k = 0; k < 8; k++) if (in & (1UL << _d[k])) b |= 1 << k;
    }
    digitalWrite(_rd, HIGH);
    delayMicroseconds(1);
    v = (v << 8) | b;
  }
  for (int k = 0; k < 8; k++) pinMode(_d[k], OUTPUT);
  return v;
}

uint16_t ILI9225_Paralelo::leID() { return leReg(0x00); }

void ILI9225_Paralelo::repete(uint16_t cor, uint32_t n) {
  uint8_t hi = cor >> 8, lo = cor;
  while (n--) { escreveByte(hi); escreveByte(lo); }
}

// ---------------- Configuracoes ----------------
void ILI9225_Paralelo::ligaDisplay(bool liga) {
  escreveReg(0x07, liga ? (_invertido ? 0x1013 : 0x1017) : 0x0000);
}

void ILI9225_Paralelo::invertDisplay(bool inverte) {
  _invertido = inverte;
  escreveReg(0x07, inverte ? 0x1013 : 0x1017);
}

// Rotacao: o sentido de varredura da memoria (R03) acompanha a rotacao,
// para que imagens e texto sejam escritos linha a linha em qualquer orientacao.
//   R03: bit 12 BGR, bit 5 I/D1 (vertical crescente), bit 4 I/D0 (horizontal crescente),
//        bit 3 AM (1 = avanca na vertical primeiro)
void ILI9225_Paralelo::setRotation(uint8_t r) {
  rotation = r & 3;
  static const uint16_t modo[4] = {0x1030, 0x1028, 0x1000, 0x1018};
  escreveReg(0x03, modo[rotation]);
  if (rotation & 1) { _width = ILI9225_ALTURA; _height = ILI9225_LARGURA; }
  else { _width = ILI9225_LARGURA; _height = ILI9225_ALTURA; }
}

// Converte um retangulo logico para a janela fisica e posiciona o endereco inicial
bool ILI9225_Paralelo::janela(int16_t x, int16_t y, int16_t w, int16_t h) {
  if (w <= 0 || h <= 0) return false;
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > _width) w = _width - x;
  if (y + h > _height) h = _height - y;
  if (w <= 0 || h <= 0) return false;
  int16_t x1 = x + w - 1, y1 = y + h - 1;
  const int16_t MX = ILI9225_LARGURA - 1, MY = ILI9225_ALTURA - 1;
  int16_t hMin, hMax, vMin, vMax, h0, v0;
  switch (rotation) {
    case 0: hMin = x; hMax = x1; vMin = y; vMax = y1; h0 = x; v0 = y; break;
    case 1: hMin = MX - y1; hMax = MX - y; vMin = x; vMax = x1; h0 = MX - y; v0 = x; break;
    case 2: hMin = MX - x1; hMax = MX - x; vMin = MY - y1; vMax = MY - y; h0 = MX - x; v0 = MY - y; break;
    default: hMin = y; hMax = y1; vMin = MY - x1; vMax = MY - x; h0 = y; v0 = MY - x; break;
  }
  escreveReg(0x36, hMax); escreveReg(0x37, hMin);
  escreveReg(0x38, vMax); escreveReg(0x39, vMin);
  escreveReg(0x20, h0);   escreveReg(0x21, v0);
  indice(0x22);
  return true;
}

// ---------------- Desenho ----------------
void ILI9225_Paralelo::drawPixel(int16_t x, int16_t y, uint16_t cor) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  if (janela(x, y, 1, 1)) dado16(cor);
}

void ILI9225_Paralelo::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t cor) {
  // recorta como a janela fara, para contar os pixels certos
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > _width) w = _width - x;
  if (y + h > _height) h = _height - y;
  if (janela(x, y, w, h)) repete(cor, (uint32_t)w * h);
}

void ILI9225_Paralelo::desenhaImagem(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels) {
  // Recorte simples: so desenha imagens inteiramente dentro da tela
  if (x < 0 || y < 0 || x + w > _width || y + h > _height) {
    for (int16_t j = 0; j < h; j++)
      for (int16_t i = 0; i < w; i++) drawPixel(x + i, y + j, pixels[j * w + i]);
    return;
  }
  if (!janela(x, y, w, h)) return;
  for (uint32_t i = 0; i < (uint32_t)w * h; i++) dado16(pixels[i]);
}
