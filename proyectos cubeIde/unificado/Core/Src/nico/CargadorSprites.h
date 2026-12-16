#pragma once
#include "Sprites.h"

// Sustituye a CargadorPNG (Windows/GDI+). En la STM32 no hay archivos:
// los 9 sprites de PET.png ya vienen convertidos en SpritesPET.cpp (flash).
extern const uint8_t SPRITES_PET[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];        // perro
extern const uint8_t SPRITES_PINGUINO[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];   // [NUEVO]
extern const uint8_t SPRITES_ELEFANTE[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];   // [NUEVO]
extern const uint8_t SPRITES_GATO[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];       // [NUEVO]
extern const uint8_t SPRITES_PANDA[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];      // [NUEVO]
extern const uint8_t SPRITES_DINO[HojaMascota::TOTAL_POSES][HojaMascota::ANCHO * HojaMascota::ALTO];       // [NUEVO]

namespace CargadorSprites {
    // Copia los sprites de flash a la HojaMascota (misma estructura que en el PC)
    bool cargarHojaMascota(HojaMascota& hoja);
}
