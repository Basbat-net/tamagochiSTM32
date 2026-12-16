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
    inline void dibujarCorazon(Lienzo& lienzo, int x, int y, uint8_t color = Color::CORAZON) {
        static const uint8_t CORAZON[5 * 5] = {
            0,1,0,1,0,
            1,1,1,1,1,
            1,1,1,1,1,
            0,1,1,1,0,
            0,0,1,0,0
        };
        for (int dy = 0; dy < 5; ++dy) {
            for (int dx = 0; dx < 5; ++dx) {
                if (CORAZON[dy * 5 + dx]) {
                    lienzo.dibujarPixel(x + dx, y + dy, color);
                }
            }
        }
    }

    inline void dibujarFondoMenu(Lienzo& lienzo, const char* titulo) {
        lienzo.limpiar(Color::FONDO_OSC);

        // =============================================================
        // 1. CARTEL SUPERIOR REDONDEADO (x = 8..119, y = 4..23)
        // =============================================================
        // Contorno exterior indigo con esquinas redondeadas
        lienzo.dibujarRect(9, 4, 110, 1, Color::MARCO_BORDE, true);
        lienzo.dibujarRect(9, 23, 110, 1, Color::MARCO_BORDE, true);
        lienzo.dibujarRect(8, 5, 1, 18, Color::MARCO_BORDE, true);
        lienzo.dibujarRect(119, 5, 1, 18, Color::MARCO_BORDE, true);
        lienzo.dibujarPixel(9, 5, Color::MARCO_BORDE);
        lienzo.dibujarPixel(118, 5, Color::MARCO_BORDE);
        lienzo.dibujarPixel(9, 22, Color::MARCO_BORDE);
        lienzo.dibujarPixel(118, 22, Color::MARCO_BORDE);

        // Borde interior blanco redondeado
        lienzo.dibujarRect(10, 5, 108, 18, Color::BLANCO, true);
        lienzo.dibujarRect(9, 6, 110, 16, Color::BLANCO, true);

        // Relleno lavanda + sombra sutil inferior/derecha
        lienzo.dibujarRect(11, 7, 106, 14, Color::TITULO_BG, true);
        lienzo.dibujarRect(11, 19, 106, 2, Color::TITULO_SOMBRA, true);
        lienzo.dibujarRect(115, 7, 2, 14, Color::TITULO_SOMBRA, true);

        // Titulo centrado en fuente 5x7 negrita
        lienzo.dibujarTextoCentrado(10, titulo, Color::TITULO_TXT, 1);

        // =============================================================
        // 2. MARCO PRINCIPAL DE 6 NIVELES (x = 2..125, y = 27..157)
        // =============================================================
        // Nivel 1: Contorno exterior indigo continuo
        lienzo.dibujarRect(2, 27, 124, 131, Color::MARCO_BORDE, false);

        // Nivel 2: Bisel exterior (arriba/izq luz, abajo/der sombra)
        lienzo.dibujarRect(3, 28, 122, 1, Color::MARCO_LUZ, true);
        lienzo.dibujarRect(3, 28, 1, 129, Color::MARCO_LUZ, true);
        lienzo.dibujarRect(3, 156, 122, 1, Color::MARCO_OSC, true);
        lienzo.dibujarRect(124, 29, 1, 128, Color::MARCO_OSC, true);

        // Nivel 3: Cuerpo medio en azul pizarra (2 px de grosor)
        lienzo.dibujarRect(4, 29, 120, 127, Color::MARCO_MEDIO, false);
        lienzo.dibujarRect(5, 30, 118, 125, Color::MARCO_MEDIO, false);

        // Nivel 4: Ranura profunda
        lienzo.dibujarRect(6, 31, 116, 123, Color::MARCO_OSC, false);

        // Nivel 5: Bisel interior rehundido (arriba/izq sombra, abajo/der luz)
        lienzo.dibujarRect(7, 32, 114, 1, Color::MARCO_INT_OSC, true);
        lienzo.dibujarRect(7, 32, 1, 121, Color::MARCO_INT_OSC, true);
        lienzo.dibujarRect(7, 152, 114, 1, Color::MARCO_INT_LUZ, true);
        lienzo.dibujarRect(120, 33, 1, 120, Color::MARCO_INT_LUZ, true);

        // Nivel 6: Linea interior de contacto con el panel crema
        lienzo.dibujarRect(8, 33, 112, 119, Color::MARCO_BORDE, false);

        // =============================================================
        // 3. TRAMO CENTRAL LATERAL EN 6 NIVELES CREMA (y = 48..136)
        //    Mantiene el relieve 3D sin romper el borde en el centro
        // =============================================================
        const int yCen = 48;
        const int hCen = 89;

        // Cierre limpio de los capuchones azul pizarra arriba y abajo
        lienzo.dibujarRect(3, yCen - 1, 6, 1, Color::MARCO_OSC, true);
        lienzo.dibujarRect(119, yCen - 1, 6, 1, Color::MARCO_OSC, true);
        lienzo.dibujarRect(3, yCen + hCen, 6, 1, Color::MARCO_LUZ, true);
        lienzo.dibujarRect(119, yCen + hCen, 6, 1, Color::MARCO_LUZ, true);

        // Borde izquierdo (x = 2 sigue en MARCO_BORDE, x = 3..8 en tonos crema)
        lienzo.dibujarRect(3, yCen, 1, hCen, Color::CREMA_LUZ, true);   // Nivel 2: luz
        lienzo.dibujarRect(4, yCen, 2, hCen, Color::CREMA, true);       // Nivel 3: cuerpo
        lienzo.dibujarRect(6, yCen, 1, hCen, Color::CREMA_SOM1, true);  // Nivel 4: ranura
        lienzo.dibujarRect(7, yCen, 1, hCen, Color::CREMA_SOM2, true);  // Nivel 5: sombra
        lienzo.dibujarRect(8, yCen, 1, hCen, Color::CREMA_SOM1, true);  // Nivel 6: contacto

        // Borde derecho (x = 119..124 en tonos crema, x = 125 sigue en MARCO_BORDE)
        lienzo.dibujarRect(119, yCen, 1, hCen, Color::CREMA_SOM1, true); // Nivel 6: contacto
        lienzo.dibujarRect(120, yCen, 1, hCen, Color::CREMA_LUZ, true);  // Nivel 5: luz interior
        lienzo.dibujarRect(121, yCen, 1, hCen, Color::CREMA_SOM1, true); // Nivel 4: ranura
        lienzo.dibujarRect(122, yCen, 2, hCen, Color::CREMA, true);      // Nivel 3: cuerpo
        lienzo.dibujarRect(124, yCen, 1, hCen, Color::CREMA_SOM2, true); // Nivel 2: sombra ext.

        // =============================================================
        // 4. INTERIOR CREMA UNIFORME (x = 9..118, y = 34..150)
        // =============================================================
        lienzo.dibujarRect(9, 34, 110, 117, Color::CREMA, true);
    }
}