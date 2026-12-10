#ifndef JUEGO_H
#define JUEGO_H

#include "stm32f4xx_hal.h"

/* Lógica del Tamagochi.
 *  - Comida y felicidad van de 0 a 100 y bajan solas con el tiempo.
 *  - Botón azul USER (PA0):
 *      pulsación corta  -> darle de comer
 *      mantener 1 seg.  -> jugar con él (sube la felicidad, gasta comida)
 *  - La cara de la mascota cambia según cómo esté.
 */

/* Llamar una vez, después de MX_I2C1_Init() (inicializa la pantalla). */
void Juego_Iniciar(void);

/* Llamar en cada vuelta del while(1). No bloquea. */
void Juego_Actualizar(void);

#endif
