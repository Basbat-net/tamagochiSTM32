#ifndef HAPTICA_HPP
#define HAPTICA_HPP

#include <stdint.h>
#include "common/estado.hpp"

// ---- Motor de vibracion ----
// PE9 va a la puerta de un MOSFET (canal N) que alimenta el motor: pin en alto = vibrando.
// En el circuito: resistencia de puerta a masa (para que no vibre durante el arranque) y diodo en paralelo con el motor.

constexpr uint32_t DURACION_VIBRACION_MS = 100;   // toque corto al pulsar un boton

// Prepara el pin y el temporizador. Llamar una vez, antes de vTaskStartScheduler.
status_t hapticaIniciar();

// Enciende el motor y lo apaga solo pasados duracionMs. No bloquea. Solo desde tareas, no desde interrupciones.
// Si ya estaba vibrando, la duracion vuelve a empezar.
status_t vibrar(uint32_t duracionMs = DURACION_VIBRACION_MS);

#endif /* HAPTICA_HPP */
