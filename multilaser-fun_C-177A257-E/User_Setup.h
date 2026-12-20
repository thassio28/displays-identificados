// TFT_eSPI - display 1,77" C-177A257-E (Multilaser Fun), ST7735S, SPI de 4 fios
// Substitui o User_Setup.h da pasta da biblioteca TFT_eSPI.
#define USER_SETUP_INFO "C-177A257-E"

#define ST7735_DRIVER
#define TFT_WIDTH  128
#define TFT_HEIGHT 160

// Variante de inicializacao. Se aparecer faixa de lixo em alguma borda,
// troque por ST7735_GREENTAB (ou GREENTAB2 / GREENTAB3).
#define ST7735_REDTAB

// Mesma fiacao usada na varredura
#define TFT_DC   16   // FPC 6
#define TFT_CS   17   // FPC 7
#define TFT_RST  18   // FPC 8
#define TFT_MOSI 19   // FPC 9  (SDA)
#define TFT_SCLK 21   // FPC 10 (SCK)
#define TFT_MISO -1   // display sem SDO

// Se vermelho e azul sairem trocados, mude para TFT_RGB
#define TFT_RGB_ORDER TFT_BGR

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT

// Com 1 k em serie, mantenha 2 MHz. Com 22 a 33 ohms, tente 27000000.
#define SPI_FREQUENCY 2000000

// Este display precisa de inversao de cores: chame tft.invertDisplay(true) logo apos tft.init().
