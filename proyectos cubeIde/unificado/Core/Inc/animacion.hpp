#ifndef ANIMACION_HPP
#define ANIMACION_HPP

#include <stdint.h>

// (pend) paso 8 de la pantalla: este fichero y animacion.cpp. Logica pura, sin HAL ni FreeRTOS.
//
// Ayudas para mover cosas por la pantalla, sacadas de las pruebas en la placa (ver las REGLAS PARA ANIMAR en pantalla.hpp):
//  - El movimiento depende del TIEMPO, no del numero de frame. Asi, si suben los fps, el paso por frame baja solo (y con pasos de 1 pixel
//    el tearing casi no se nota).
//  - Los movimientos acaban y empiezan despacio (aceleran y frenan) en vez de ir a velocidad constante.
//
// Todas devuelven un "progreso" de 0 a ANIMACION_ESCALA (0 = al principio, ANIMACION_ESCALA = al final), que se pasa a
// animacionInterpolar para convertirlo en una posicion. Se usan numeros enteros (sin decimales), por eso la escala.

constexpr uint16_t ANIMACION_ESCALA = 1024;

// Progreso de un movimiento de "duracionMs" milisegundos, "transcurridoMs" despues de empezar. Sigue una curva suave: empieza y acaba con
// velocidad cero y va mas rapido en el medio. Antes de empezar da 0 y despues de acabar da ANIMACION_ESCALA. Si la duracion es 0 da el final
uint16_t animacionSuavizar(uint32_t transcurridoMs, uint32_t duracionMs);

// Un vaiven que se repite sin parar: ir (duracionTramoMs), parar (pausaMs), volver (duracionTramoMs), parar (pausaMs), ir...
// "milisegundos" es el tiempo total (por ejemplo HAL_GetTick() o xTaskGetTickCount() si el tick es de 1 ms).
// Da 0 al principio del vaiven y ANIMACION_ESCALA en el otro extremo
uint16_t animacionIdaYVuelta(uint32_t milisegundos, uint32_t duracionTramoMs, uint32_t pausaMs);

// La posicion que corresponde a un progreso: desde (progreso 0) hasta (progreso ANIMACION_ESCALA). Sirve para coordenadas negativas o al reves
int32_t animacionInterpolar(int32_t desde, int32_t hasta, uint16_t progreso);

#endif /* ANIMACION_HPP */
