// TFT_eSPI - display TM030HDH02, paralelo 8080 de 8 bits, 240x320
// *** NAO TESTADO COM A BIBLIOTECA ***
// O pinout e a inicializacao foram confirmados com o teste_8080.ino (sem biblioteca).
// O controlador nao foi identificado (ID 7F 83 BE), entao o driver abaixo e uma tentativa:
// se a imagem sair errada, troque ILI9341_DRIVER por ST7789_DRIVER.
//
// Esta ligacao e DIFERENTE da usada na varredura: no ESP32 a TFT_eSPI exige
// D0-D7, WR e DC em GPIOs abaixo de 32, e os sinais sem os resistores de 1 k
// (use ligacao direta ou 22 a 33 ohms).
#define USER_SETUP_INFO "TM030HDH02"

#define ILI9341_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_RGB_ORDER TFT_RGB   // o teste confirmou RGB com MADCTL = 0x00

#define TFT_PARALLEL_8_BIT

#define TFT_CS   27   // D2
#define TFT_DC   25   // E2  (RS)
#define TFT_RST  33   // D8
#define TFT_WR   23   // D1
#define TFT_RD   26   // E1

#define TFT_D0   13   // D6
#define TFT_D1   14   // E6
#define TFT_D2   16   // D5
#define TFT_D3   17   // E5
#define TFT_D4   18   // D4
#define TFT_D5   19   // E4
#define TFT_D6   21   // D3
#define TFT_D7   22   // E3

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT
