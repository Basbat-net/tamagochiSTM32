#include "Especies.h"
#include <cstdlib>
#include "sprites/perro.hpp"      // [UNIFICADO] sprites de 16 bits hechos con tools/png_a_sprites.py
#include "sprites/gato.hpp"
#include "sprites/pinguino.hpp"
#include "sprites/elefante.hpp"
#include "sprites/panda.hpp"
#include "sprites/dino.hpp"

static const Especie TABLA[NUM_ESPECIES] = {
    //  nombre        rareza        %   pasos  poses     manchas del huevo
    { "PERRO",      "COMUN",      30,   20,  PERRO,    Paleta::NARANJA      },
    { "GATO",       "COMUN",      30,   20,  GATO,     Paleta::NARANJA_GATO },
    { "PINGUINO",   "ESPECIAL",   20,   30,  PINGUINO, Paleta::AZUL_NOCHE   },
    { "ELEFANTE",   "MITICO",      8,   40,  ELEFANTE, Paleta::CELESTE      },
    { "PANDA",      "MITICO",      8,   40,  PANDA,    Paleta::GRIS_PANDA   },  // antes LEON (no hay sprite de leon)
    { "DINO",       "LEGENDARIO",  4,   60,  DINO,     Paleta::CORAL        },
};

const Especie& Especies::obtener(uint8_t especie) {
    if (especie >= NUM_ESPECIES) especie = 0;
    return TABLA[especie];
}

uint8_t Especies::sortear(uint32_t excluidas) {
    int suma = 0;
    for (uint8_t e = 0; e < NUM_ESPECIES; ++e)
        if (!(excluidas & (1ul << e))) suma += TABLA[e].probabilidad;
    if (suma <= 0) return SIN_ESPECIE;
    int r = std::rand() % suma;
    for (uint8_t e = 0; e < NUM_ESPECIES; ++e) {
        if (excluidas & (1ul << e)) continue;
        if (r < TABLA[e].probabilidad) return e;
        r -= TABLA[e].probabilidad;
    }
    return SIN_ESPECIE;
}
