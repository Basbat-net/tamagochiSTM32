#pragma once
#include <cstring>
#include "Graficos.h"

// Posiciones de la cuadrícula 3x3 de PET.png
enum class PoseMascota : uint8_t {
    POS1_REPOSO = 0, // Fila 1, Col 1: reposo en Correr y Pelota
    POS2_DEFAULT = 1, // Fila 1, Col 2: inicio sana (sin 100/100/100)
    POS3_MOV_IZQ_2 = 2, // Fila 1, Col 3: movimiento lateral IZQ #2 (espejo = DER)
    POS4_DORMIDA = 3, // Fila 2, Col 1: inicio dormida sin venenos
    POS5_MUY_ENFERMA = 4, // Fila 2, Col 2: inicio muy enferma (>= 4 venenos)
    POS6_ENFERMA = 5, // Fila 2, Col 3: inicio enferma (1, 2 o 3 venenos)
    POS7_ESPALDAS = 6, // Fila 3, Col 1: reposo de espaldas (solo Cocina)
    POS8_FELIZ = 7, // Fila 3, Col 2: inicio feliz (100/100/100)
    POS9_MOV_IZQ_1 = 8  // Fila 3, Col 3: movimiento lateral IZQ #1 (espejo = DER)
};

struct HojaMascota {
    static constexpr int ANCHO = 24;
    static constexpr int ALTO = 24;
    static constexpr int TOTAL_POSES = 9;

    uint8_t sprites[TOTAL_POSES][ANCHO * ALTO];

    HojaMascota() {
        std::memset(sprites, Color::TRANSPARENTE, sizeof(sprites));
    }

    const uint8_t* obtener(PoseMascota pose) const {
        return sprites[static_cast<int>(pose)];
    }
};

namespace Sprites {
    inline void dibujarFondoMenu(Lienzo& lienzo, const char* titulo) {
        lienzo.limpiar(Color::NEGRO);

        lienzo.dibujarRect(12, 4, 104, 18, Color::MORADO, true);
        lienzo.dibujarRect(13, 5, 102, 16, Color::BLANCO, false);
        lienzo.dibujarRect(14, 6, 100, 14, Color::CIAN, true);
        for (int x = 16; x < 112; x += 4) {
            lienzo.dibujarRect(x, 6, 1, 14, Color::GRIS_CLARO, true);
        }
        lienzo.dibujarTexto(20, 11, titulo, Color::MORADO, 1);

        lienzo.dibujarRect(2, 26, 124, 132, Color::MORADO, false);
        lienzo.dibujarRect(3, 27, 122, 130, Color::GRIS_OSC, true);
        lienzo.dibujarRect(5, 29, 118, 126, Color::GRIS_CLARO, false);
        lienzo.dibujarRect(3, 50, 4, 84, Color::CREMA, true);
        lienzo.dibujarRect(121, 50, 4, 84, Color::CREMA, true);
        lienzo.dibujarRect(7, 31, 114, 122, Color::CREMA, true);
    }
}