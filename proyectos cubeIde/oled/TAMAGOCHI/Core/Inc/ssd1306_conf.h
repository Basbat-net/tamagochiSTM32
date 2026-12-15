/**
 * Configuración de la librería SSD1306 (afiskon/stm32-ssd1306, licencia MIT)
 * para el Tamagochi: STM32F411E-DISCO + OLED 128x64 por I2C1 (PB6/PB9), dir 0x3C.
 */
#ifndef __SSD1306_CONF_H__
#define __SSD1306_CONF_H__

#define STM32F4

#define SSD1306_USE_I2C
#define SSD1306_I2C_PORT        hi2c1
#define SSD1306_I2C_ADDR        (0x3C << 1)

/* Si la imagen sale al revés, descomenta estas dos líneas */
// #define SSD1306_MIRROR_VERT
// #define SSD1306_MIRROR_HORIZ

#define SSD1306_INCLUDE_FONT_6x8
#define SSD1306_INCLUDE_FONT_7x10
#define SSD1306_INCLUDE_FONT_11x18

#endif /* __SSD1306_CONF_H__ */
