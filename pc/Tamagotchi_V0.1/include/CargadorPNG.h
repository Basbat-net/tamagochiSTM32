#pragma once
#include "Sprites.h"

namespace CargadorPNG {
    // Carga PET.png (cuadrícula 3x3), elimina el fondo exterior y rellena HojaMascota
    bool cargarHojaMascota(const wchar_t* rutaArchivo, HojaMascota& hoja);
}