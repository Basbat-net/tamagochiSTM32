#pragma once
#include <cstdint>
#include "dibujo.h"

// =====================================================================
//  Las especies de la Pokédex.
//
//  Para añadir una especie nueva: súmale 1 a NUM_ESPECIES y añade una
//  fila a la tabla de Especies.cpp. Las probabilidades deben sumar 100.
//
//  [UNIFICADO] Los dibujos son los Sprite de 16 bits que saca el script
//  de Guillermo (tools/png_a_sprites.py) a partir de los PNG de
//  assets/sprites: 9 poses por animal (POSE_REPOSO ... POSE_MOV_IZQ_1).
// =====================================================================

static constexpr uint8_t NUM_ESPECIES = 6;
static constexpr uint8_t SIN_ESPECIE = 0xFF;

struct Especie {
    const char* nombre;        // máx. 10 letras
    const char* rareza;        // "COMUN", "ESPECIAL", "MITICO" o "LEGENDARIO"
    uint8_t probabilidad;      // % de salir de un huevo
    uint16_t pasosHuevo;       // pasos para abrir su huevo
    const Sprite* poses;       // [UNIFICADO] las 9 poses (PERRO, GATO... de Core/Src/sprites)
    Pixel colorCuerpo;         // color de las manchas de su huevo (una pista de lo que va a salir)
};

namespace Especies {
    const Especie& obtener(uint8_t especie);

    // Elige una especie al azar según las probabilidades, sin contar las
    // marcadas en 'excluidas' (bit e = especie e). SIN_ESPECIE si no queda ninguna.
    uint8_t sortear(uint32_t excluidas = 0);
}
