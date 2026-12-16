#pragma once
// =====================================================================
//  [UNIFICADO] Todo lo que el juego dibuja pasa por la pantalla y la
//  libreria grafico:: de Guillermo (pantalla.hpp y grafico.hpp).
//  Aqui solo hay:
//    - Paleta: los colores del juego ya en 16 bits (RGB565), con los mismos
//      nombres que tenia el enum Color de antes.
//    - Unas pocas ayudas hechas con grafico:: (texto centrado, barras,
//      la mascota, el fondo de los menus...).
//    - El frame en el que se esta dibujando (pantallaObtener / presentar).
//  Sustituye a Graficos.h, Sprites.h, PantallaTFT.h y puente_pantalla.cpp.
// =====================================================================
#include <stdint.h>
#include "pantalla.hpp"
#include "grafico.hpp"
#include "sprites/poses.hpp"   // POSE_REPOSO, POSE_DEFAULT... (las del script de Guillermo)

// Los colores del juego (antes indices de 8 bits de una paleta, ahora Pixel de 16 bits)
namespace Paleta
    {
    constexpr Pixel TRANSPARENTE = COLOR_TRANSPARENTE;   // magenta: no se dibuja
    constexpr Pixel NEGRO = 0x0000;
    constexpr Pixel BLANCO = 0xFFFF;
    constexpr Pixel ROJO = 0xF800;
    constexpr Pixel VERDE = 0x07E0;
    constexpr Pixel AZUL = 0x001F;
    constexpr Pixel AMARILLO = 0xFFE0;
    constexpr Pixel NARANJA = 0xFC42;
    constexpr Pixel ROSA = 0xFD13;
    constexpr Pixel CIAN = 0x07FF;
    constexpr Pixel GRIS_OSC = 0x6371;
    constexpr Pixel GRIS_CLARO = 0xAD9F;
    constexpr Pixel MORADO = 0x4A4D;
    constexpr Pixel VERDE_OSC = 0x03E0;
    constexpr Pixel CREMA = 0xE733;
    constexpr Pixel MARRON = 0x8200;

    // Interfaz de Javier (marco de 6 niveles + cartel + barras)
    constexpr Pixel FONDO_OSC = 0x18C5;
    constexpr Pixel MARCO_BORDE = 0x420C;
    constexpr Pixel MARCO_LUZ = 0xBE5B;
    constexpr Pixel MARCO_MEDIO = 0x7CB5;
    constexpr Pixel MARCO_OSC = 0x532F;
    constexpr Pixel MARCO_INT_LUZ = 0x9D99;
    constexpr Pixel MARCO_INT_OSC = 0x6391;
    constexpr Pixel TITULO_BG = 0xB5DF;
    constexpr Pixel TITULO_SOMBRA = 0x8CBB;
    constexpr Pixel TITULO_TXT = 0x3149;
    constexpr Pixel CREMA_LUZ = 0xF797;
    constexpr Pixel CREMA_SOM1 = 0xD671;
    constexpr Pixel CREMA_SOM2 = 0xB58D;
    constexpr Pixel STAT_COM = 0xDBC6;
    constexpr Pixel STAT_FEL = 0x4CC9;
    constexpr Pixel STAT_ENE = 0x3C17;
    constexpr Pixel STAT_SUC = 0x8AC6;
    constexpr Pixel STAT_ROJO = 0xCA07;
    constexpr Pixel STAT_MORADO = 0x5A71;
    constexpr Pixel TXT_GRIS = 0x4A6B;
    constexpr Pixel CORAZON = 0xE34F;

    // Colores de los animales (para las manchas del huevo)
    constexpr Pixel AZUL_NOCHE = 0x2968;
    constexpr Pixel CELESTE = 0x9E9F;
    constexpr Pixel NARANJA_GATO = 0xE447;
    constexpr Pixel CORAL = 0xEBC9;
    constexpr Pixel GRIS_PANDA = 0x31A7;
    }

namespace Dibujo
    {
    // ---- El frame en el que se dibuja ----
    // Lo pide a la pantalla de Guillermo (pantallaObtener) la primera vez que se dibuja algo y le copia
    // la ultima imagen que se mando: asi un cartel se puede pintar encima de lo que ya habia.
    PrestamoFrame &frame();
    // Manda el frame a la pantalla (presentar). El siguiente dibujo pide otro
    void mostrar();
    // Mientras se ve un cartel (congelar(true)) lo que se dibuje no se ve: frame() da un prestamo vacio,
    // en el que grafico:: no dibuja nada, y mostrar() no hace nada
    void congelar(bool si);

    // ---- Ayudas hechas con grafico:: ----
    // Texto centrado en horizontal (la letra avanza AVANCE_LETRA pixeles)
    void textoCentrado(PrestamoFrame &f, int y, const char *texto, Pixel color, int escala = 1);
    void caracter(PrestamoFrame &f, int x, int y, char c, Pixel color, int escala = 1);

    // Barra con borde: fondo negro y relleno proporcional a valor/maxValor
    void barra(PrestamoFrame &f, int x, int y, int ancho, int alto, int valor, int maxValor,
               Pixel colorRelleno, Pixel colorBorde = Paleta::BLANCO);
    // Barra de Javier con esquinas recortadas y el relleno separado 1 px del borde
    void barraRetro(PrestamoFrame &f, int x, int y, int ancho, int alto, int valor, int maxValor,
                    Pixel color, Pixel colorFondo = Paleta::CREMA);

    void elipseRellena(PrestamoFrame &f, int cx, int cy, int rx, int ry, Pixel color);

    // Un sprite a otro tamano (ancho x alto), cogiendo el pixel mas cercano. silueta != TRANSPARENTE: todo de ese color
    void spriteEscalado(PrestamoFrame &f, const Sprite &s, int x, int y, int ancho, int alto,
                        bool espejo = false, Pixel silueta = Paleta::TRANSPARENTE);

    // La mascota de una especie dentro de una caja cuadrada de "caja" pixeles con la esquina en (x, y).
    // Si el sprite cabe se dibuja a su tamano (grafico::dibujarSprite), centrado y apoyado abajo;
    // si no cabe, se reduce al tamano de la caja. silueta = gris entera (especie sin descubrir)
    void mascota(PrestamoFrame &f, uint8_t especie, PoseMascota pose, int x, int y, int caja,
                 bool espejo = false, bool silueta = false);

    // Corazon de 5x5 y fondo de los menus (interfaz de Javier)
    void corazon(PrestamoFrame &f, int x, int y, Pixel color = Paleta::CORAZON);
    void fondoMenu(PrestamoFrame &f, const char *titulo);
    }
