#ifndef APP_H
#define APP_H

/* Tamagotchi V0.1 de Javier (C++), adaptado a la STM32F411E-DISCO.
 * [UNIFICADO] Se usa desde Core/Src/app/juego.cpp:
 *   setup() -> App_Iniciar()     una vez
 *   loop()  -> App_Fotograma()   un fotograma cada vez (lee botones, mueve, dibuja y vuelve) */
#ifdef __cplusplus
extern "C" {
#endif

void App_Iniciar(void);
void App_Fotograma(void);

#ifdef __cplusplus
}
#endif

#endif
