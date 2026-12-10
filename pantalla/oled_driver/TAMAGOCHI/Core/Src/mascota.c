#include "mascota.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

/* Sprites 32x32, 1 bit por píxel, MSB a la izquierda (formato de ssd1306_DrawBitmap) */
const uint8_t mascota_normal[128] = {
    0x00, 0x80, 0x01, 0x00, 0x00, 0x40, 0x02, 0x00,
    0x00, 0x20, 0x04, 0x00, 0x00, 0x1F, 0xF8, 0x00,
    0x00, 0x70, 0x0E, 0x00, 0x01, 0xC0, 0x03, 0x80,
    0x03, 0x00, 0x00, 0xC0, 0x06, 0x00, 0x00, 0x60,
    0x0C, 0x00, 0x00, 0x30, 0x08, 0x00, 0x00, 0x10,
    0x18, 0x70, 0x0E, 0x18, 0x18, 0xB8, 0x17, 0x18,
    0x10, 0xF8, 0x1F, 0x08, 0x10, 0xF8, 0x1F, 0x08,
    0x10, 0x70, 0x0E, 0x08, 0x10, 0x00, 0x00, 0x08,
    0x13, 0x00, 0x00, 0xC8, 0x10, 0x00, 0x00, 0x08,
    0x18, 0x04, 0x20, 0x18, 0x18, 0x03, 0xC0, 0x18,
    0x08, 0x00, 0x00, 0x10, 0x0C, 0x00, 0x00, 0x30,
    0x06, 0x00, 0x00, 0x60, 0x03, 0x00, 0x00, 0xC0,
    0x01, 0xC0, 0x03, 0x80, 0x00, 0x70, 0x0E, 0x00,
    0x00, 0x1F, 0xF8, 0x00, 0x00, 0xF0, 0x0F, 0x00,
    0x00, 0xF0, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

const uint8_t mascota_parpadeo[128] = {
    0x00, 0x80, 0x01, 0x00, 0x00, 0x40, 0x02, 0x00,
    0x00, 0x20, 0x04, 0x00, 0x00, 0x1F, 0xF8, 0x00,
    0x00, 0x70, 0x0E, 0x00, 0x01, 0xC0, 0x03, 0x80,
    0x03, 0x00, 0x00, 0xC0, 0x06, 0x00, 0x00, 0x60,
    0x0C, 0x00, 0x00, 0x30, 0x08, 0x00, 0x00, 0x10,
    0x18, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x18,
    0x10, 0xF8, 0x1F, 0x08, 0x10, 0x00, 0x00, 0x08,
    0x10, 0x00, 0x00, 0x08, 0x10, 0x00, 0x00, 0x08,
    0x13, 0x00, 0x00, 0xC8, 0x10, 0x00, 0x00, 0x08,
    0x18, 0x04, 0x20, 0x18, 0x18, 0x03, 0xC0, 0x18,
    0x08, 0x00, 0x00, 0x10, 0x0C, 0x00, 0x00, 0x30,
    0x06, 0x00, 0x00, 0x60, 0x03, 0x00, 0x00, 0xC0,
    0x01, 0xC0, 0x03, 0x80, 0x00, 0x70, 0x0E, 0x00,
    0x00, 0x1F, 0xF8, 0x00, 0x00, 0xF0, 0x0F, 0x00,
    0x00, 0xF0, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

uint8_t OLED_EscanearI2C(I2C_HandleTypeDef *hi2c, uint8_t *dirs, uint8_t max)
{
    uint8_t n = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(a << 1), 2, 5) == HAL_OK) {
            if (n < max) dirs[n] = a;
            n++;
        }
    }
    return n;
}

HAL_StatusTypeDef OLED_Comprobar(I2C_HandleTypeDef *hi2c)
{
    return HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(0x3C << 1), 3, 10);
}

void Mascota_Dibujar(uint8_t x, uint8_t y, uint8_t parpadeo)
{
    ssd1306_DrawBitmap(x, y, parpadeo ? mascota_parpadeo : mascota_normal,
                       MASCOTA_ANCHO, MASCOTA_ALTO, White);
}

void OLED_Prueba(I2C_HandleTypeDef *hi2c)
{
    (void)hi2c;
    ssd1306_Init();

    ssd1306_Fill(Black);
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("Tamagochi", Font_11x18, White);
    ssd1306_SetCursor(0, 24);
    ssd1306_WriteString("Hola!", Font_7x10, White);
    Mascota_Dibujar(88, 26, 0);
    ssd1306_UpdateScreen();
}

void Mascota_Animar(void)
{
    static uint32_t t = 0;
    static uint8_t parpadeo = 0;
    uint32_t ahora = HAL_GetTick();

    /* ojos abiertos 2,5 s, cerrados 150 ms */
    if (ahora - t >= (parpadeo ? 150u : 2500u)) {
        t = ahora;
        parpadeo = !parpadeo;
        ssd1306_FillRectangle(88, 26, 88 + MASCOTA_ANCHO - 1, 26 + MASCOTA_ALTO - 1, Black);
        Mascota_Dibujar(88, 26, parpadeo);
        ssd1306_UpdateScreen();
    }
}


/* ------------------------------------------------------------------------
 * Caras de la mascota
 * El cuerpo es el mismo sprite pero sin ojos ni boca; la cara se dibuja
 * encima con líneas y círculos, así es fácil hacer muchas expresiones.
 * ------------------------------------------------------------------------ */
static const uint8_t mascota_cuerpo[128] = {
    0x00, 0x80, 0x01, 0x00, 0x00, 0x40, 0x02, 0x00,
    0x00, 0x20, 0x04, 0x00, 0x00, 0x1F, 0xF8, 0x00,
    0x00, 0x70, 0x0E, 0x00, 0x01, 0xC0, 0x03, 0x80,
    0x03, 0x00, 0x00, 0xC0, 0x06, 0x00, 0x00, 0x60,
    0x0C, 0x00, 0x00, 0x30, 0x08, 0x00, 0x00, 0x10,
    0x18, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x18,
    0x10, 0x00, 0x00, 0x08, 0x10, 0x00, 0x00, 0x08,
    0x10, 0x00, 0x00, 0x08, 0x10, 0x00, 0x00, 0x08,
    0x13, 0x00, 0x00, 0xC8, 0x10, 0x00, 0x00, 0x08,
    0x18, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x18,
    0x08, 0x00, 0x00, 0x10, 0x0C, 0x00, 0x00, 0x30,
    0x06, 0x00, 0x00, 0x60, 0x03, 0x00, 0x00, 0xC0,
    0x01, 0xC0, 0x03, 0x80, 0x00, 0x70, 0x0E, 0x00,
    0x00, 0x1F, 0xF8, 0x00, 0x00, 0xF0, 0x0F, 0x00,
    0x00, 0xF0, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* Centros de los ojos y de la boca, relativos a la esquina del sprite */
#define OJO_IZQ_X   10
#define OJO_DER_X   21
#define OJO_Y       12
#define BOCA_X      15
#define BOCA_Y      19

/* Pequeña ayuda: línea con coordenadas relativas al sprite */
static void linea(uint8_t x, uint8_t y, int8_t x1, int8_t y1, int8_t x2, int8_t y2)
{
    ssd1306_Line(x + x1, y + y1, x + x2, y + y2, White);
}

static void ojos_normales(uint8_t x, uint8_t y)
{
    /* ojo relleno con un brillito negro */
    ssd1306_FillCircle(x + OJO_IZQ_X, y + OJO_Y, 2, White);
    ssd1306_FillCircle(x + OJO_DER_X, y + OJO_Y, 2, White);
    ssd1306_DrawPixel(x + OJO_IZQ_X - 1, y + OJO_Y - 1, Black);
    ssd1306_DrawPixel(x + OJO_DER_X - 1, y + OJO_Y - 1, Black);
}

static void ojos_cerrados(uint8_t x, uint8_t y)
{
    linea(x, y, OJO_IZQ_X - 2, OJO_Y, OJO_IZQ_X + 2, OJO_Y);
    linea(x, y, OJO_DER_X - 2, OJO_Y, OJO_DER_X + 2, OJO_Y);
}

static void ojos_felices(uint8_t x, uint8_t y)   /* ^ ^ */
{
    linea(x, y, OJO_IZQ_X - 2, OJO_Y + 1, OJO_IZQ_X, OJO_Y - 1);
    linea(x, y, OJO_IZQ_X, OJO_Y - 1, OJO_IZQ_X + 2, OJO_Y + 1);
    linea(x, y, OJO_DER_X - 2, OJO_Y + 1, OJO_DER_X, OJO_Y - 1);
    linea(x, y, OJO_DER_X, OJO_Y - 1, OJO_DER_X + 2, OJO_Y + 1);
}

static void ojos_tristes(uint8_t x, uint8_t y, uint8_t fase)   /* T T llorando */
{
    linea(x, y, OJO_IZQ_X - 2, OJO_Y - 1, OJO_IZQ_X + 2, OJO_Y - 1);
    linea(x, y, OJO_DER_X - 2, OJO_Y - 1, OJO_DER_X + 2, OJO_Y - 1);
    /* lágrimas que caen (fase alarga la gota) */
    linea(x, y, OJO_IZQ_X, OJO_Y, OJO_IZQ_X, OJO_Y + 2 + fase);
    linea(x, y, OJO_DER_X, OJO_Y, OJO_DER_X, OJO_Y + 2 + fase);
}

static void ojos_x(uint8_t x, uint8_t y)
{
    linea(x, y, OJO_IZQ_X - 2, OJO_Y - 2, OJO_IZQ_X + 2, OJO_Y + 2);
    linea(x, y, OJO_IZQ_X - 2, OJO_Y + 2, OJO_IZQ_X + 2, OJO_Y - 2);
    linea(x, y, OJO_DER_X - 2, OJO_Y - 2, OJO_DER_X + 2, OJO_Y + 2);
    linea(x, y, OJO_DER_X - 2, OJO_Y + 2, OJO_DER_X + 2, OJO_Y - 2);
}

static void boca_sonrisa(uint8_t x, uint8_t y)
{
    linea(x, y, BOCA_X - 3, BOCA_Y - 2, BOCA_X - 2, BOCA_Y - 1);
    linea(x, y, BOCA_X - 1, BOCA_Y,     BOCA_X + 2, BOCA_Y);
    linea(x, y, BOCA_X + 3, BOCA_Y - 1, BOCA_X + 4, BOCA_Y - 2);
}

static void boca_recta(uint8_t x, uint8_t y)
{
    linea(x, y, BOCA_X - 2, BOCA_Y, BOCA_X + 3, BOCA_Y);
}

static void boca_triste(uint8_t x, uint8_t y)
{
    linea(x, y, BOCA_X - 2, BOCA_Y + 1, BOCA_X - 1, BOCA_Y);
    linea(x, y, BOCA_X,     BOCA_Y - 1, BOCA_X + 1, BOCA_Y - 1);
    linea(x, y, BOCA_X + 2, BOCA_Y,     BOCA_X + 3, BOCA_Y + 1);
}

static void boca_abierta(uint8_t x, uint8_t y)
{
    ssd1306_DrawCircle(x + BOCA_X, y + BOCA_Y, 2, White);
}

void Mascota_DibujarCara(uint8_t x, uint8_t y, Cara_t cara, uint8_t parpadeo, uint8_t fase)
{
    /* borra la zona y dibuja el cuerpo vacío */
    ssd1306_FillRectangle(x, y, x + MASCOTA_ANCHO - 1, y + MASCOTA_ALTO - 1, Black);
    ssd1306_DrawBitmap(x, y, mascota_cuerpo, MASCOTA_ANCHO, MASCOTA_ALTO, White);

    switch (cara) {
    case CARA_CONTENTA:
        if (parpadeo) ojos_cerrados(x, y); else ojos_normales(x, y);
        boca_sonrisa(x, y);
        break;
    case CARA_NORMAL:
        if (parpadeo) ojos_cerrados(x, y); else ojos_normales(x, y);
        boca_recta(x, y);
        break;
    case CARA_HAMBRE:
        if (parpadeo) ojos_cerrados(x, y); else ojos_normales(x, y);
        boca_abierta(x, y);
        break;
    case CARA_TRISTE:
        ojos_tristes(x, y, fase);
        boca_triste(x, y);
        break;
    case CARA_COMIENDO:
        ojos_felices(x, y);
        if (fase) boca_abierta(x, y); else boca_recta(x, y);
        break;
    case CARA_JUGANDO:
        ojos_felices(x, y);
        boca_sonrisa(x, y);
        break;
    case CARA_MUERTA:
    default:
        ojos_x(x, y);
        boca_recta(x, y);
        break;
    }
}
