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

/* Inicializa la pantalla y dibuja el texto y la mascota. */
void OLED_Prueba(I2C_HandleTypeDef *hi2c);

/* Un paso de animación (llamar en el bucle principal). */
void Mascota_Animar(void);

/* Caras posibles de la mascota (las usa juego.c) */
typedef enum {
    CARA_CONTENTA,     /* ojos normales, sonrisa grande      */
    CARA_NORMAL,       /* ojos normales, boca recta          */
    CARA_HAMBRE,       /* boca abierta "O"                   */
    CARA_TRISTE,       /* ojos T T llorando, boca triste     */
    CARA_COMIENDO,     /* ojos ^ ^, boca que mastica         */
    CARA_JUGANDO,      /* ojos ^ ^, sonrisa grande           */
    CARA_MUERTA        /* ojos X X                           */
} Cara_t;

/* Dibuja el cuerpo de la mascota en (x,y) con la cara indicada.
 * parpadeo=1 -> ojos cerrados (solo en caras con ojos normales).
 * fase alterna 0/1 para animar (por ejemplo, masticar). */
void Mascota_DibujarCara(uint8_t x, uint8_t y, Cara_t cara, uint8_t parpadeo, uint8_t fase);


#endif
