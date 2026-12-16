#ifndef APP_H
#define APP_H

/* Punto de entrada del Tamagotchi V0.1 de Javier (C++), adaptado a la
 * STM32F411E-DISCO. [UNIFICADO] Se llama desde loop() en Core/Src/app/juego.cpp
 * y no vuelve nunca (dentro tiene su propio bucle de fotogramas). */
#ifdef __cplusplus
extern "C" {
#endif

void App_Ejecutar(void);

#ifdef __cplusplus
}
#endif

#endif
