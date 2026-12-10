#include "PantallaTFT.h"
#include "main.h"
#include <initializer_list>

// Pines (ver PantallaTFT.h)
#define TFT_PUERTO   GPIOE
#define TFT_PIN_RES  GPIO_PIN_8
#define TFT_PIN_BL   GPIO_PIN_9
#define TFT_PIN_DC   GPIO_PIN_10
#define TFT_PIN_CS   GPIO_PIN_11
#define TFT_PIN_SCK  GPIO_PIN_12
#define TFT_PIN_MOSI GPIO_PIN_14

static SPI_HandleTypeDef hspiTft;

static inline void pin(uint16_t p, bool alto) {
    HAL_GPIO_WritePin(TFT_PUERTO, p, alto ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void enviarComando(uint8_t cmd) {
    pin(TFT_PIN_DC, false);
    pin(TFT_PIN_CS, false);
    HAL_SPI_Transmit(&hspiTft, &cmd, 1, HAL_MAX_DELAY);
    pin(TFT_PIN_CS, true);
}

static void enviarDatos(const uint8_t* datos, uint16_t n) {
    pin(TFT_PIN_DC, true);
    pin(TFT_PIN_CS, false);
    HAL_SPI_Transmit(&hspiTft, const_cast<uint8_t*>(datos), n, HAL_MAX_DELAY);
    pin(TFT_PIN_CS, true);
}

static void comando(uint8_t cmd, std::initializer_list<uint8_t> datos = {}) {
    enviarComando(cmd);
    if (datos.size() > 0) enviarDatos(datos.begin(), static_cast<uint16_t>(datos.size()));
}

PantallaTFT::PantallaTFT() {
    // 1. Relojes y pines (lo hacemos aquí para no tener que tocar el .ioc)
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_SPI4_CLK_ENABLE();

    GPIO_InitTypeDef g = {};
    g.Pin = TFT_PIN_RES | TFT_PIN_BL | TFT_PIN_DC | TFT_PIN_CS;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TFT_PUERTO, &g);
    pin(TFT_PIN_CS, true);
    pin(TFT_PIN_BL, true);

    g.Pin = TFT_PIN_SCK | TFT_PIN_MOSI;
    g.Mode = GPIO_MODE_AF_PP;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF5_SPI4;
    HAL_GPIO_Init(TFT_PUERTO, &g);

    hspiTft.Instance = SPI4;
    hspiTft.Init.Mode = SPI_MODE_MASTER;
    hspiTft.Init.Direction = SPI_DIRECTION_2LINES;   // solo usamos MOSI
    hspiTft.Init.DataSize = SPI_DATASIZE_8BIT;
    hspiTft.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspiTft.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspiTft.Init.NSS = SPI_NSS_SOFT;
    hspiTft.Init.BaudRatePrescaler = TFT_SPI_PRESCALER;
    hspiTft.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspiTft.Init.TIMode = SPI_TIMODE_DISABLE;
    hspiTft.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspiTft.Init.CRCPolynomial = 10;
    if (HAL_SPI_Init(&hspiTft) != HAL_OK) {
        Error_Handler();
    }

    // 2. Reset por hardware
    pin(TFT_PIN_RES, true);  HAL_Delay(5);
    pin(TFT_PIN_RES, false); HAL_Delay(20);
    pin(TFT_PIN_RES, true);  HAL_Delay(150);

    // 3. Secuencia de arranque del ST7735S (la típica de los módulos de 1,8")
    comando(0x01); HAL_Delay(150);                   // SWRESET
    comando(0x11); HAL_Delay(255);                   // SLPOUT
    comando(0xB1, { 0x01, 0x2C, 0x2D });             // FRMCTR1
    comando(0xB2, { 0x01, 0x2C, 0x2D });             // FRMCTR2
    comando(0xB3, { 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D }); // FRMCTR3
    comando(0xB4, { 0x07 });                         // INVCTR
    comando(0xC0, { 0xA2, 0x02, 0x84 });             // PWCTR1
    comando(0xC1, { 0xC5 });                         // PWCTR2
    comando(0xC2, { 0x0A, 0x00 });                   // PWCTR3
    comando(0xC3, { 0x8A, 0x2A });                   // PWCTR4
    comando(0xC4, { 0x8A, 0xEE });                   // PWCTR5
    comando(0xC5, { 0x0E });                         // VMCTR1
    comando(TFT_INVERTIR ? 0x21 : 0x20);             // INVON / INVOFF
    comando(0x36, { TFT_MADCTL });                   // MADCTL
    comando(0x3A, { 0x05 });                         // COLMOD: 16 bits RGB565
    comando(0xE0, { 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D,
                    0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10 }); // GMCTRP1
    comando(0xE1, { 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
                    0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10 }); // GMCTRN1
    comando(0x13); HAL_Delay(10);                    // NORON
    comando(0x29); HAL_Delay(100);                   // DISPON
}

void PantallaTFT::mostrar(const Lienzo& lienzo) {
    // Ventana = pantalla entera
    const uint8_t x0 = TFT_OFFSET_X, x1 = TFT_OFFSET_X + Pantalla::ANCHO - 1;
    const uint8_t y0 = TFT_OFFSET_Y, y1 = TFT_OFFSET_Y + Pantalla::ALTO - 1;
    comando(0x2A, { 0x00, x0, 0x00, x1 });           // CASET
    comando(0x2B, { 0x00, y0, 0x00, y1 });           // RASET
    enviarComando(0x2C);                             // RAMWR

    // Igual que VentanaPC::mostrar: índice de paleta -> RGB565, fila a fila
    static uint8_t linea[Pantalla::ANCHO * 2];
    const uint8_t* buf = lienzo.obtenerBuffer();

    pin(TFT_PIN_DC, true);
    pin(TFT_PIN_CS, false);
    for (int y = 0; y < Pantalla::ALTO; ++y) {
        const uint8_t* fila = buf + y * Pantalla::ANCHO;
        for (int x = 0; x < Pantalla::ANCHO; ++x) {
            uint16_t c = PALETA_RGB565[fila[x] < NUM_COLORES ? fila[x] : 0];
            linea[2 * x] = static_cast<uint8_t>(c >> 8);
            linea[2 * x + 1] = static_cast<uint8_t>(c & 0xFF);
        }
        HAL_SPI_Transmit(&hspiTft, linea, sizeof(linea), HAL_MAX_DELAY);
    }
    pin(TFT_PIN_CS, true);
}
