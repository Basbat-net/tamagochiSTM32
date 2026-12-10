#include "CargadorSprites.h"
#include <cstring>

bool CargadorSprites::cargarHojaMascota(HojaMascota& hoja) {
    std::memcpy(hoja.sprites, SPRITES_PET, sizeof(hoja.sprites));
    return true;
}
