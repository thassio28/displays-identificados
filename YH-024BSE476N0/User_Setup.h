// TFT_eSPI - display YH-024BSE476N0, ST7789V, SPI de 4 fios
// Substitui o User_Setup.h da pasta da biblioteca TFT_eSPI.
#define USER_SETUP_INFO "YH-024BSE476N0"

#define ST7789_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// Mesma fiacao usada na varredura
#define TFT_MOSI 16   // FPC 8  (SDA)
#define TFT_SCLK 17   // FPC 9  (SCK)
#define TFT_MISO 18   // FPC 10 (SDO)
#define TFT_RST  19   // FPC 11 (RST)
#define TFT_CS   21   // FPC 12 (CS)
#define TFT_DC   23   // FPC 16 (D/C)
// TE = FPC 13 -> GPIO22 (opcional, a biblioteca nao usa)

// Se vermelho e azul sairem trocados, mude para TFT_RGB
#define TFT_RGB_ORDER TFT_BGR

// Se a imagem sair em negativo, troque por TFT_INVERSION_ON
#define TFT_INVERSION_OFF

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT

// Com resistores de 1 k nos sinais, mantenha 2 MHz.
// Com 0 a 33 ohms e fios curtos, tente 27000000 e depois 40000000.
#define SPI_FREQUENCY       2000000
#define SPI_READ_FREQUENCY  2000000
