#ifndef MASCOTA_H
#define MASCOTA_H

#include "stm32f4xx_hal.h"

#define MASCOTA_ANCHO  32
#define MASCOTA_ALTO   32

/* Busca dispositivos en el bus I2C. Devuelve cuántos encontró y guarda
 * sus direcciones de 7 bits en 'dirs' (hasta 'max'). */
uint8_t OLED_EscanearI2C(I2C_HandleTypeDef *hi2c, uint8_t *dirs, uint8_t max);

/* Comprueba que la pantalla responde (ACK) en 0x3C. */
HAL_StatusTypeDef OLED_Comprobar(I2C_HandleTypeDef *hi2c);

/* Dibuja la mascota en (x,y). parpadeo=1 -> ojos cerrados. */
void Mascota_Dibujar(uint8_t x, uint8_t y, uint8_t parpadeo);

/* Prueba completa: escanea el bus, enseña el resultado y luego la mascota. */
void OLED_Prueba(I2C_HandleTypeDef *hi2c);

/* Un paso de animación (llamar en el bucle principal). */
void Mascota_Animar(void);

#endif
