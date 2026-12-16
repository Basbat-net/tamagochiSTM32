#include "Especies.h"
#include "CargadorSprites.h"
#include <cstdlib>

// Color del cuerpo del perro en PET.png (el que se cambia en las provisionales)
static constexpr uint8_t COLOR_ORIGINAL = Color::NARANJA;

static const Especie TABLA[NUM_ESPECIES] = {
    //  nombre        rareza        %   pasos  hoja              color provisional
    { "PERRO",      "COMUN",      30,   20,  SPRITES_PET,      Color::NARANJA       },
    { "GATO",       "COMUN",      30,   20,  SPRITES_GATO,     Color::NARANJA       },
    { "PINGUINO",   "ESPECIAL",   20,   30,  SPRITES_PINGUINO, Color::NARANJA       },
    { "ELEFANTE",   "MITICO",      8,   40,  SPRITES_ELEFANTE, Color::NARANJA       },
    { "PANDA",      "MITICO",      8,   40,  SPRITES_PANDA,    Color::NARANJA       },  // antes LEON (no hay sprite de leon)
    { "DINO",       "LEGENDARIO",  4,   60,  SPRITES_DINO,     Color::NARANJA       },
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

uint8_t Especies::colorPixel(uint8_t especie, uint8_t c) {
    // Solo las provisionales (las que usan el perro) se pintan de otro color
    if (c == COLOR_ORIGINAL && obtener(especie).hoja == SPRITES_PET) return obtener(especie).colorCuerpo;
    return c;
}

void Especies::cargarHoja(uint8_t especie, HojaMascota& hoja) {
    const Especie& e = obtener(especie);
    for (int p = 0; p < HojaMascota::TOTAL_POSES; ++p) {
        for (int i = 0; i < HojaMascota::ANCHO * HojaMascota::ALTO; ++i) {
            hoja.sprites[p][i] = colorPixel(especie, e.hoja[p][i]);
        }
    }
}
