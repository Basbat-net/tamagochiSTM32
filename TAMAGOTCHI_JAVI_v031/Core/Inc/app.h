#ifndef APP_H
#define APP_H

/* Punto de entrada del Tamagotchi V0.1 de Javier (C++), adaptado a la
 * STM32F411E-DISCO. Se llama desde main.c (que es C) y no vuelve nunca. */
#ifdef __cplusplus
extern "C" {
#endif

void App_Ejecutar(void);

#ifdef __cplusplus
}
#endif

#endif
