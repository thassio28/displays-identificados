# TM030HDH02

| Frente | Verso | Teste de imagem |
|---|---|---|
| ![Frente](fotos/frente.jpg) | ![Verso](fotos/verso.jpg) | ![Teste](fotos/teste.jpg) |

## Características

| Item | Valor |
|---|---|
| Origem | Celular Nokia Asha 503 Dual SIM (RM-958) |
| Código do painel | TM030HDH02-00 (prefixo de painéis Tianma) |
| Código de peça Nokia | 4851518 |
| Tamanho | 3,0" |
| Resolução | 240 × 320 (confirmada pelo teste) |
| Controlador | Não identificado. ID `0x04` = `7F 83 BE`; `0xD3` vazio |
| Interface | Paralela 8080 de 8 bits, com RD e TE |
| Comandos | Padrão MIPI DCS: `0x11`, `0x3A`, `0x36`, `0x29`, `0x2A`, `0x2B`, `0x2C`, `0x2E` funcionam |
| Formato de pixel | 16 bits (`0x3A` = `0x55`); a leitura da memória volta em 3 bytes, 6 bits por cor |
| Ordem de cores | RGB com MADCTL = `0x00` |
| Conector | Placa a placa (B2B), 24 pinos em duas fileiras de 12 |
| Alimentação | 3,3 V em IOVCC e VCI (no celular a lógica provavelmente era 1,8 V) |
| Backlight | Anodo D12, catodo D11; acende em 5 V com 470 Ω |
| TE medido | ~66 Hz |

## Numeração dos pinos

![Numeração](fotos/numeracao.jpg)

Numeração própria, não a do fabricante: fileira esquerda **E1 a E12** e direita **D1 a D12**, de cima para baixo, com o ponto de referência no canto superior. A foto mostra o papel com as medições ao lado do conector marcado com o ponto.

## Pinout

| Pino | Sinal | Descrição |
|---|---|---|
| E1 | RD | Leitura, ativo em nível baixo |
| E2 | RS (D/C) | Dado/comando: 0 = comando, 1 = dado |
| E3 | DB7 | Dados |
| E4 | DB5 | Dados |
| E5 | DB3 | Dados |
| E6 | DB1 | Dados |
| E7 | ? | Só tem diodo para o GND e fica em 0 V com o display alimentado. Funciona solto |
| E8 | GND | Terra |
| E9 | GND | Terra |
| E10 | TE | Tearing effect: pulso a cada quadro |
| E11 | ? | Função não identificada. Foi mantido com pull-up |
| E12 | ? | Provavelmente ligado ao backlight (a confirmar). Funciona solto |
| D1 | WR | Escrita, ativo em nível baixo |
| D2 | CS | Chip select, ativo em nível baixo |
| D3 | DB6 | Dados |
| D4 | DB4 | Dados |
| D5 | DB2 | Dados |
| D6 | DB0 | Dados |
| D7 | GND | Terra |
| D8 | RST | Reset, ativo em nível baixo |
| D9 | IOVCC | Alimentação da lógica |
| D10 | VCI | Alimentação analógica |
| D11 | LEDK | Catodo do backlight |
| D12 | LEDA | Anodo do backlight |

Os dados se alternam entre as fileiras: DB0 = D6, DB1 = E6, DB2 = D5, … DB7 = E3.

## Inicialização que funcionou

```
reset por hardware (RST baixo 20 ms, espera 150 ms)
0x01               reset por software, espera 150 ms
0x11               sleep out, espera 150 ms
0x3A 0x55          16 bits por pixel
0x36 0x00          MADCTL
0x13               modo normal
0x29               display on
```

Depois disso, o power mode (`0x0A`) lê `9C` e o autodiagnóstico (`0x0F`) lê `C0`. Com reset curto ou sem a espera inicial, a tela às vezes ficava com chuvisco.

## Ligação usada nos testes (ESP32 WROOM, com 1 kΩ em cada sinal)

| Pino | ESP32 | | Pino | ESP32 |
|---|---|---|---|---|
| E1 (RD) | GPIO4 | | D1 (WR) | GPIO22 |
| E2 (RS) | GPIO13 | | D2 (CS) | GPIO23 |
| E3 (DB7) | GPIO14 | | D3 (DB6) | GPIO25 |
| E4 (DB5) | GPIO16 | | D4 (DB4) | GPIO26 |
| E5 (DB3) | GPIO17 | | D5 (DB2) | GPIO27 |
| E6 (DB1) | GPIO18 | | D6 (DB0) | GPIO32 |
| E10 (TE) | GPIO19 | | D8 (RST) | GPIO33 |
| E11 | GPIO21 (pull-up) | | D9, D10 | 3V3 por 22 Ω |
| E8, E9, D7 | GND | | D12 / D11 | 5 V por 470 Ω / GND |

Com os resistores de 1 kΩ, os pulsos de WR precisam de ~1 µs; pulsos mais curtos corrompem a imagem.

A varredura [`scan_display_8080`](../ferramentas/scan_display_8080/) tem essa ligação pronta em `DISPLAY_CFG 1`.

O [`teste_8080`](teste_8080/) usa essa ligação, sem biblioteca: desenha barras e lê de volta os pixels para conferir.

O [`User_Setup.h`](User_Setup.h) para a TFT_eSPI usa **outra ligação**, sem os resistores e com todos os dados abaixo do GPIO32, como a biblioteca exige. **Ainda não foi testado.**

## Pendências

- Função de E7, E11 e E12.
- Confirmar um driver da TFT_eSPI que funcione com este controlador.
