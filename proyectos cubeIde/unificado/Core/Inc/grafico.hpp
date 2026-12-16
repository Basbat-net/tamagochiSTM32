#ifndef GRAFICO_HPP
#define GRAFICO_HPP

#include <stdint.h>
#include "pantalla.hpp"

// (pend) paso 2 de la pantalla: todo este fichero. Logica pura, sin HAL ni FreeRTOS.
//
// Todo dibuja sobre un Frame (la imagen en memoria). Las coordenadas son con signo y (0, 0) es la esquina de arriba a la izquierda.
// TODAS las funciones recortan: lo que cae fuera de la pantalla simplemente no se dibuja, asi una coordenada mala
// (o negativa, o un dibujo que sale por un borde) no escribe fuera del frame.

// ---- Sprites ----
// Una imagen pequena guardada en flash. "datos" tiene ancho * alto pixeles, fila a fila empezando por arriba
struct Sprite
    {
    uint16_t ancho;
    uint16_t alto;
    const Pixel *datos;
    };

// Los pixeles de este color en un sprite no se dibujan (son el "fondo transparente"). Magenta puro
constexpr Pixel COLOR_TRANSPARENTE = crearColor(255, 0, 255);

// ---- Fuente ----
// Fuente de 5 columnas por 8 filas (siete mas una de bajada para letras como la g o la p). Entre letras queda 1 pixel
constexpr uint8_t ANCHO_LETRA = 5;
constexpr uint8_t ALTO_LETRA = 8;
constexpr uint8_t AVANCE_LETRA = 6;     // cuanto se mueve el cursor entre una letra y la siguiente (a escala 1)

namespace grafico
    {
    // "grosor" (linea, rectangulo y circulo) son los pixeles de ancho del trazo. La linea engorda a los dos lados del recorrido;
    // el rectangulo y el circulo engordan hacia dentro, sin cambiar de tamano

    // Pinta todo el frame de un color
    void rellenar(Frame &frame, Pixel color);

    // Un pixel. Fuera de la pantalla no hace nada
    void pixel(Frame &frame, int16_t x, int16_t y, Pixel color);

    // Linea horizontal desde (x, y) hacia la derecha, de "largo" pixeles
    void linea(Frame &frame, int16_t x0, int16_t y0, int16_t x1, int16_t y1, Pixel color, uint8_t grosor = 1);      // de un punto a otro, los dos incluidos

    // Linea vertical desde (x, y) hacia abajo, de "largo" pixeles

    // Rectangulo con esquina arriba a la izquierda en (x, y). Solo el borde, de 1 pixel
    void rectangulo(Frame &frame, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color, uint8_t grosor = 1);

    // El mismo rectangulo pero relleno
    void rectanguloRelleno(Frame &frame, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color);

    // Dibuja el sprite con su esquina de arriba a la izquierda en (x, y). Los pixeles de COLOR_TRANSPARENTE se saltan
    void dibujarFondo(Frame &frame, const Sprite &sprite);      // el sprite en toda la pantalla (si es mas pequeno, se repite)
    void dibujarSprite(Frame &frame, const Sprite &sprite, int16_t x, int16_t y, bool espejo = false);

    // Escribe un texto con la esquina de arriba a la izquierda en (x, y). "escala" agranda cada pixel de la letra
    // (1 = tamano normal, 2 = el doble...). Solo ASCII imprimible (de espacio a ~): cualquier otro caracter sale como '?'.
    // No hace saltos de linea ni se parte al llegar al borde: lo que se sale se recorta
    void circulo(Frame &frame, int16_t centroX, int16_t centroY, int16_t radio, Pixel color, uint8_t grosor = 1);          // solo el borde
    void circuloRelleno(Frame &frame, int16_t centroX, int16_t centroY, int16_t radio, Pixel color);
    void texto(Frame &frame, const char *cadena, int16_t x, int16_t y, Pixel color, uint8_t escala = 1);

    // ---- Las mismas funciones, para dibujar en un PrestamoFrame ----
    // (pend) paso 3: este bloque. Es lo que usa la app. Hacen lo mismo, pero si el prestamo ya no es valido (ya presentado, o vacio)
    // no dibujan nada: asi no se escribe en un frame que se esta mandando a la pantalla
    void rellenar(PrestamoFrame &prestamo, Pixel color);
    void pixel(PrestamoFrame &prestamo, int16_t x, int16_t y, Pixel color);
    void linea(PrestamoFrame &prestamo, int16_t x0, int16_t y0, int16_t x1, int16_t y1, Pixel color, uint8_t grosor = 1);      // de un punto a otro, los dos incluidos
    void rectangulo(PrestamoFrame &prestamo, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color, uint8_t grosor = 1);
    void rectanguloRelleno(PrestamoFrame &prestamo, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color);
    void dibujarFondo(PrestamoFrame &prestamo, const Sprite &sprite);      // el sprite en toda la pantalla (si es mas pequeno, se repite)
    void dibujarSprite(PrestamoFrame &prestamo, const Sprite &sprite, int16_t x, int16_t y, bool espejo = false);
    void circulo(PrestamoFrame &prestamo, int16_t centroX, int16_t centroY, int16_t radio, Pixel color, uint8_t grosor = 1);          // solo el borde
    void circuloRelleno(PrestamoFrame &prestamo, int16_t centroX, int16_t centroY, int16_t radio, Pixel color);
    void texto(PrestamoFrame &prestamo, const char *cadena, int16_t x, int16_t y, Pixel color, uint8_t escala = 1);
    }

#endif /* GRAFICO_HPP */
