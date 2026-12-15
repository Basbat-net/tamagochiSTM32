#pragma once
#include <cstdint>
#include "Sprites.h"

// =====================================================================
//  Las especies de la Pokédex.
//
//  Para añadir una especie nueva: súmale 1 a NUM_ESPECIES y añade una
//  fila a la tabla de Especies.cpp. Las probabilidades deben sumar 100.
//
//  [PROVISIONAL] Mientras no estén los PNG de cada animal, todas usan
//  el perro de PET.png pintado de otro color (colorCuerpo). Cuando
//  lleguen, cada una tendrá su propia hoja (campo 'hoja').
// =====================================================================

static constexpr uint8_t NUM_ESPECIES = 6;
static constexpr uint8_t SIN_ESPECIE = 0xFF;

struct Especie {
    const char* nombre;        // máx. 10 letras
    const char* rareza;        // "COMUN", "ESPECIAL", "MITICO" o "LEGENDARIO"
    uint8_t probabilidad;      // % de salir de un huevo
    uint16_t pasosHuevo;       // pasos para abrir su huevo
    const uint8_t (*hoja)[HojaMascota::ANCHO * HojaMascota::ALTO]; // 9 poses
    uint8_t colorCuerpo;       // [PROVISIONAL] color que sustituye al naranja
};

namespace Especies {
    const Especie& obtener(uint8_t especie);

    // Elige una especie al azar según las probabilidades
    // Elige una especie al azar según las probabilidades, sin contar las
    // marcadas en 'excluidas' (bit e = especie e). SIN_ESPECIE si no queda ninguna.
    uint8_t sortear(uint32_t excluidas = 0);

    // Rellena la hoja de sprites de la especie (la que usan todos los juegos)
    void cargarHoja(uint8_t especie, HojaMascota& hoja);

    // Color de un píxel de la especie (aplica el cambio de color provisional)
    uint8_t colorPixel(uint8_t especie, uint8_t c);
}
