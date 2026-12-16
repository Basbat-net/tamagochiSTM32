#include "grafico.hpp"
#include <math.h>

// (pend) paso 2 de la pantalla: este fichero entero (solo logica pura)

// ---- Fuente 5x8 ----
// Fuente de letras y caracteres (todo esto es generado por IA no me voy a poner a hacer fuentes a mano)
static const uint8_t FUENTE_5X8[95][ANCHO_LETRA] =
    {
    {0x00, 0x00, 0x00, 0x00, 0x00},   // ' '
    {0x00, 0x00, 0x5F, 0x00, 0x00},   // !
    {0x00, 0x07, 0x00, 0x07, 0x00},   // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14},   // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12},   // $
    {0x23, 0x13, 0x08, 0x64, 0x62},   // %
    {0x36, 0x49, 0x56, 0x20, 0x50},   // &
    {0x00, 0x08, 0x07, 0x03, 0x00},   // '
    {0x00, 0x1C, 0x22, 0x41, 0x00},   // (
    {0x00, 0x41, 0x22, 0x1C, 0x00},   // )
    {0x2A, 0x1C, 0x7F, 0x1C, 0x2A},   // *
    {0x08, 0x08, 0x3E, 0x08, 0x08},   // +
    {0x00, 0x80, 0x70, 0x30, 0x00},   // ,
    {0x08, 0x08, 0x08, 0x08, 0x08},   // -
    {0x00, 0x00, 0x60, 0x60, 0x00},   // .
    {0x20, 0x10, 0x08, 0x04, 0x02},   // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E},   // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00},   // 1
    {0x72, 0x49, 0x49, 0x49, 0x46},   // 2
    {0x21, 0x41, 0x49, 0x4D, 0x33},   // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10},   // 4
    {0x27, 0x45, 0x45, 0x45, 0x39},   // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x31},   // 6
    {0x41, 0x21, 0x11, 0x09, 0x07},   // 7
    {0x36, 0x49, 0x49, 0x49, 0x36},   // 8
    {0x46, 0x49, 0x49, 0x29, 0x1E},   // 9
    {0x00, 0x00, 0x14, 0x00, 0x00},   // :
    {0x00, 0x40, 0x34, 0x00, 0x00},   // ;
    {0x00, 0x08, 0x14, 0x22, 0x41},   // <
    {0x14, 0x14, 0x14, 0x14, 0x14},   // =
    {0x00, 0x41, 0x22, 0x14, 0x08},   // >
    {0x02, 0x01, 0x59, 0x09, 0x06},   // ?
    {0x3E, 0x41, 0x5D, 0x59, 0x4E},   // @
    {0x7C, 0x12, 0x11, 0x12, 0x7C},   // A
    {0x7F, 0x49, 0x49, 0x49, 0x36},   // B
    {0x3E, 0x41, 0x41, 0x41, 0x22},   // C
    {0x7F, 0x41, 0x41, 0x41, 0x3E},   // D
    {0x7F, 0x49, 0x49, 0x49, 0x41},   // E
    {0x7F, 0x09, 0x09, 0x09, 0x01},   // F
    {0x3E, 0x41, 0x41, 0x51, 0x73},   // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F},   // H
    {0x00, 0x41, 0x7F, 0x41, 0x00},   // I
    {0x20, 0x40, 0x41, 0x3F, 0x01},   // J
    {0x7F, 0x08, 0x14, 0x22, 0x41},   // K
    {0x7F, 0x40, 0x40, 0x40, 0x40},   // L
    {0x7F, 0x02, 0x1C, 0x02, 0x7F},   // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F},   // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E},   // O
    {0x7F, 0x09, 0x09, 0x09, 0x06},   // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E},   // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46},   // R
    {0x26, 0x49, 0x49, 0x49, 0x32},   // S
    {0x03, 0x01, 0x7F, 0x01, 0x03},   // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F},   // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F},   // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F},   // W
    {0x63, 0x14, 0x08, 0x14, 0x63},   // X
    {0x03, 0x04, 0x78, 0x04, 0x03},   // Y
    {0x61, 0x59, 0x49, 0x4D, 0x43},   // Z
    {0x00, 0x7F, 0x41, 0x41, 0x41},   // [
    {0x02, 0x04, 0x08, 0x10, 0x20},   // barra invertida
    {0x00, 0x41, 0x41, 0x41, 0x7F},   // ]
    {0x04, 0x02, 0x01, 0x02, 0x04},   // ^
    {0x40, 0x40, 0x40, 0x40, 0x40},   // _
    {0x00, 0x03, 0x07, 0x08, 0x00},   // `
    {0x20, 0x54, 0x54, 0x78, 0x40},   // a
    {0x7F, 0x28, 0x44, 0x44, 0x38},   // b
    {0x38, 0x44, 0x44, 0x44, 0x28},   // c
    {0x38, 0x44, 0x44, 0x28, 0x7F},   // d
    {0x38, 0x54, 0x54, 0x54, 0x18},   // e
    {0x00, 0x08, 0x7E, 0x09, 0x02},   // f
    {0x18, 0xA4, 0xA4, 0x9C, 0x78},   // g
    {0x7F, 0x08, 0x04, 0x04, 0x78},   // h
    {0x00, 0x44, 0x7D, 0x40, 0x00},   // i
    {0x20, 0x40, 0x40, 0x3D, 0x00},   // j
    {0x7F, 0x10, 0x28, 0x44, 0x00},   // k
    {0x00, 0x41, 0x7F, 0x40, 0x00},   // l
    {0x7C, 0x04, 0x78, 0x04, 0x78},   // m
    {0x7C, 0x08, 0x04, 0x04, 0x78},   // n
    {0x38, 0x44, 0x44, 0x44, 0x38},   // o
    {0xFC, 0x18, 0x24, 0x24, 0x18},   // p
    {0x18, 0x24, 0x24, 0x18, 0xFC},   // q
    {0x7C, 0x08, 0x04, 0x04, 0x08},   // r
    {0x48, 0x54, 0x54, 0x54, 0x24},   // s
    {0x04, 0x04, 0x3F, 0x44, 0x24},   // t
    {0x3C, 0x40, 0x40, 0x20, 0x7C},   // u
    {0x1C, 0x20, 0x40, 0x20, 0x1C},   // v
    {0x3C, 0x40, 0x30, 0x40, 0x3C},   // w
    {0x44, 0x28, 0x10, 0x28, 0x44},   // x
    {0x4C, 0x90, 0x90, 0x90, 0x7C},   // y
    {0x44, 0x64, 0x54, 0x4C, 0x44},   // z
    {0x00, 0x08, 0x36, 0x41, 0x00},   // {
    {0x00, 0x00, 0x77, 0x00, 0x00},   // |
    {0x00, 0x41, 0x36, 0x08, 0x00},   // }
    {0x02, 0x01, 0x02, 0x04, 0x02}    // ~
    };

// Pequeñas ayudas para recortar (podrian quitarse pero me sirven para pruebas)
static int32_t minimo(int32_t a, int32_t b)
    {
    return (a < b) ? a : b;
    }

static int32_t maximo(int32_t a, int32_t b)
    {
    return (a > b) ? a : b;
    }

// Dibujo como tal
namespace grafico
    {
	// Pinta la pantalla entera de un color
    void rellenar(Frame &frame, Pixel color)
        {
        for (uint32_t i = 0; i < PANTALLA_ANCHO * PANTALLA_ALTO; i++)
            {
            frame.pixeles[i] = color;
            }
        }

    // Pinta un pixel especifico
    void pixel(Frame &frame, int16_t x, int16_t y, Pixel color)
        {
        // Fuera de la pantalla no se escribe. Las coordenadas son con signo, asi que un valor negativo tambien se rechaza aqui
        if (x < 0 || y < 0 || x >= PANTALLA_ANCHO || y >= PANTALLA_ALTO)
            {
            return;
            }
        frame.pixeles[y * PANTALLA_ANCHO + x] = color;
        }


    // Pinta un rectangulo relleno
    void rectanguloRelleno(Frame &frame, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color)
        {
        if (ancho <= 0 || alto <= 0)
            {
            return;
            }
        // Recorte: se queda solo con la parte del rectangulo que cae dentro de la pantalla
        int32_t xInicio = maximo(x, 0);
        int32_t xFin = minimo(static_cast<int32_t>(x) + ancho, PANTALLA_ANCHO);   // exclusivo
        int32_t yInicio = maximo(y, 0);
        int32_t yFin = minimo(static_cast<int32_t>(y) + alto, PANTALLA_ALTO);
        if (xInicio >= xFin || yInicio >= yFin)
            {
            return;   // todo fuera de la pantalla: no hay nada que pintar
            }
        for (int32_t fila = yInicio; fila < yFin; fila++)
            {
            for (int32_t columna = xInicio; columna < xFin; columna++)
                {
                frame.pixeles[fila * PANTALLA_ANCHO + columna] = color;
                }
            }
        }

    // Una linea de (x0, y0) a (x1, y1), con los dos puntos incluidos. Lo que se sale de la pantalla no se dibuja
    void linea(Frame &frame, int16_t x0, int16_t y0, int16_t x1, int16_t y1, Pixel color, uint8_t grosor)
        {
        const int32_t izquierda = x0 < x1 ? x0 : x1;
        const int32_t arriba = y0 < y1 ? y0 : y1;
        const int32_t ancho = (x0 < x1 ? x1 - x0 : x0 - x1) + 1;
        const int32_t alto = (y0 < y1 ? y1 - y0 : y0 - y1) + 1;

        if (grosor == 0)
            {
            return;
            }

        // Horizontal o vertical: es un rectangulo, que se rellena mucho mas rapido
        if (y0 == y1 || x0 == x1)
            {
            const int32_t antes = (grosor - 1) / 2;       // lo que engorda hacia arriba o hacia la izquierda
            const bool horizontal = (y0 == y1);
            rectanguloRelleno(frame, static_cast<int16_t>(horizontal ? izquierda : izquierda - antes),
                              static_cast<int16_t>(horizontal ? arriba - antes : arriba),
                              static_cast<int16_t>(horizontal ? ancho : grosor), static_cast<int16_t>(horizontal ? grosor : alto), color);
            return;
            }

        // En diagonal cada paso pinta un trocito cruzado a la linea: vertical si la linea es mas bien tumbada y horizontal si es mas
        // bien de pie. Se alarga segun la inclinacion para que el grosor se vea igual en todos los angulos
        const bool tumbada = ancho >= alto;
        const float largoLinea = sqrtf(static_cast<float>((ancho - 1) * (ancho - 1) + (alto - 1) * (alto - 1)));
        const int32_t tramo = static_cast<int32_t>(lroundf(grosor * largoLinea / ((tumbada ? ancho : alto) - 1)));

        // En diagonal (algoritmo de Bresenham): se avanza de pixel en pixel, y "error" dice cuando toca moverse en cada eje
        const int32_t pasoX = x0 < x1 ? 1 : -1;
        const int32_t pasoY = y0 < y1 ? 1 : -1;
        int32_t x = x0;
        int32_t y = y0;
        int32_t error = (ancho - 1) - (alto - 1);
        while (true)
            {
            for (int32_t i = -(tramo - 1) / 2; i <= tramo / 2; i++)
                {
                pixel(frame, static_cast<int16_t>(tumbada ? x : x + i), static_cast<int16_t>(tumbada ? y + i : y), color);
                }
            if (x == x1 && y == y1)
                {
                break;
                }
            const int32_t doble = 2 * error;
            if (doble > -(alto - 1))
                {
                error -= alto - 1;
                x += pasoX;
                }
            if (doble < ancho - 1)
                {
                error += ancho - 1;
                y += pasoY;
                }
            }
        }

    // Pinta rectangulo sin rellenar
    void rectangulo(Frame &frame, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color, uint8_t grosor)
        {
        // Un borde de 1 pixel, luego otro por dentro, y asi "grosor" veces o hasta que no quede hueco
        for (int16_t i = 0; i < grosor && ancho - 2 * i > 0 && alto - 2 * i > 0; i++)
            {
            const int16_t izquierda = static_cast<int16_t>(x + i);
            const int16_t arriba = static_cast<int16_t>(y + i);
            const int16_t derecha = static_cast<int16_t>(x + ancho - 1 - i);
            const int16_t abajo = static_cast<int16_t>(y + alto - 1 - i);
            linea(frame, izquierda, arriba, derecha, arriba, color);
            linea(frame, izquierda, abajo, derecha, abajo, color);
            linea(frame, izquierda, arriba, izquierda, abajo, color);
            linea(frame, derecha, arriba, derecha, abajo, color);
            }
        }

    // Los circulos: el diametro es 2 * radio + 1 pixeles. Un pixel (dx, dy) respecto al centro esta dentro si dx*dx + dy*dy <= radio*radio + radio
    // (el "+ radio" es medio pixel de margen: sin el salen picos arriba, abajo y a los lados). linea y pixel ya recortan lo que se sale
    void circuloRelleno(Frame &frame, int16_t centroX, int16_t centroY, int16_t radio, Pixel color)
        {
        if (radio < 0)
            {
            return;
            }
        const int32_t limite = static_cast<int32_t>(radio) * radio + radio;
        int32_t dx = radio;
        for (int32_t dy = 0; dy <= radio; dy++)
            {
            while (dx * dx + dy * dy > limite)        // cada fila es igual o mas estrecha que la anterior
                {
                dx--;
                }
            const int16_t x = static_cast<int16_t>(centroX - dx);
            const int16_t xFin = static_cast<int16_t>(centroX + dx);
            linea(frame, x, static_cast<int16_t>(centroY - dy), xFin, static_cast<int16_t>(centroY - dy), color);
            linea(frame, x, static_cast<int16_t>(centroY + dy), xFin, static_cast<int16_t>(centroY + dy), color);
            }
        }

    void circulo(Frame &frame, int16_t centroX, int16_t centroY, int16_t radio, Pixel color, uint8_t grosor)
        {
        if (radio < 0 || grosor == 0)
            {
            return;
            }
        if (grosor > radio)              // no queda hueco
            {
            circuloRelleno(frame, centroX, centroY, radio, color);
            return;
            }
        if (grosor > 1)
            {
            // Un anillo: lo que esta dentro del circulo de fuera y fuera del de dentro (de radio "radio - grosor")
            const int32_t fuera = static_cast<int32_t>(radio) * radio + radio;
            const int32_t hueco = static_cast<int32_t>(radio - grosor) * (radio - grosor) + (radio - grosor);
            for (int32_t dy = -radio; dy <= radio; dy++)
                {
                for (int32_t dx = -radio; dx <= radio; dx++)
                    {
                    const int32_t distancia = dx * dx + dy * dy;
                    if (distancia <= fuera && distancia > hueco)
                        {
                        pixel(frame, static_cast<int16_t>(centroX + dx), static_cast<int16_t>(centroY + dy), color);
                        }
                    }
                }
            return;
            }
        const int32_t limite = static_cast<int32_t>(radio) * radio + radio;
        int32_t x = radio;
        // Se calcula un octavo del circulo y se copia a los otros siete
        for (int32_t y = 0; y <= x; y++)
            {
            const int32_t puntos[8][2] = {{x, y}, {-x, y}, {x, -y}, {-x, -y}, {y, x}, {-y, x}, {y, -x}, {-y, -x}};
            for (const auto &p : puntos)
                {
                pixel(frame, static_cast<int16_t>(centroX + p[0]), static_cast<int16_t>(centroY + p[1]), color);
                }
            while (x > 0 && x * x + (y + 1) * (y + 1) > limite)
                {
                x--;
                }
            }
        }

    // Cubre toda la pantalla con el sprite: uno de 128x160 entra una vez, uno mas pequeno se repite como un mosaico.
    // Los pixeles transparentes no se pintan (queda lo que hubiera en el frame)
    void dibujarFondo(Frame &frame, const Sprite &sprite)
        {
        if (sprite.datos == nullptr || sprite.ancho == 0 || sprite.alto == 0)
            {
            return;
            }
        for (int32_t y = 0; y < PANTALLA_ALTO; y += sprite.alto)
            {
            for (int32_t x = 0; x < PANTALLA_ANCHO; x += sprite.ancho)
                {
                dibujarSprite(frame, sprite, static_cast<int16_t>(x), static_cast<int16_t>(y));
                }
            }
        }

    // Dibuja como tal un sprite (esto posiblemente es lo que más se use). Con espejo = true sale mirando al otro lado
    void dibujarSprite(Frame &frame, const Sprite &sprite, int16_t x, int16_t y, bool espejo)
        {
        if (sprite.datos == nullptr)
            {
            return;
            }
        // Recorte: rango de filas y columnas DEL SPRITE que caen dentro de la pantalla
        int32_t columnaInicio = maximo(0, -static_cast<int32_t>(x));
        int32_t columnaFin = minimo(sprite.ancho, PANTALLA_ANCHO - static_cast<int32_t>(x));
        int32_t filaInicio = maximo(0, -static_cast<int32_t>(y));
        int32_t filaFin = minimo(sprite.alto, PANTALLA_ALTO - static_cast<int32_t>(y));
        for (int32_t fila = filaInicio; fila < filaFin; fila++)
            {
            for (int32_t columna = columnaInicio; columna < columnaFin; columna++)
                {
                const int32_t origen = espejo ? sprite.ancho - 1 - columna : columna;
                Pixel color = sprite.datos[fila * sprite.ancho + origen];
                if (color != COLOR_TRANSPARENTE)
                    {
                    frame.pixeles[(y + fila) * PANTALLA_ANCHO + (x + columna)] = color;
                    }
                }
            }
        }

    // Escribe texto basado en las fuentes de arriba en un punto de la pantalla
    void texto(Frame &frame, const char *cadena, int16_t x, int16_t y, Pixel color, uint8_t escala)
        {
        if (cadena == nullptr || escala == 0)
            {
            return;
            }
        int32_t cursor = x;    // donde empieza la siguiente letra
        for (; *cadena != '\0'; cadena++)
            {
            if (cursor >= PANTALLA_ANCHO)
                {
                break;   // ya nos hemos salido por la derecha: el resto no se ve
                }
            unsigned char caracter = static_cast<unsigned char>(*cadena);
            if (caracter < 32 || caracter > 126)
                {
                caracter = '?';
                }
            const uint8_t *letra = FUENTE_5X8[caracter - 32];
            for (uint8_t columna = 0; columna < ANCHO_LETRA; columna++)
                {
                for (uint8_t fila = 0; fila < ALTO_LETRA; fila++)
                    {
                    if ((letra[columna] >> fila) & 1)
                        {
                        // Cada pixel de la letra pasa a ser un cuadrado de escala x escala
                        rectanguloRelleno(frame,
                                          static_cast<int16_t>(cursor + columna * escala),
                                          static_cast<int16_t>(y + fila * escala),
                                          escala, escala, color);
                        }
                    }
                }
            cursor += AVANCE_LETRA * escala;
            }
        }

    // ---- Versiones para PrestamoFrame ----
    // (pend) paso 3: todo este bloque. Cada una mira si el prestamo sigue siendo valido y, si lo es, llama a la de arriba
    // Parece que las funciones están duplicadas, pero es para el tema de prestamo de frame (se explica en el pantalla.cpp)
    void rellenar(PrestamoFrame &prestamo, Pixel color)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            rellenar(*frame, color);
            }
        }

    void pixel(PrestamoFrame &prestamo, int16_t x, int16_t y, Pixel color)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            pixel(*frame, x, y, color);
            }
        }

    void linea(PrestamoFrame &prestamo, int16_t x0, int16_t y0, int16_t x1, int16_t y1, Pixel color, uint8_t grosor)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            linea(*frame, x0, y0, x1, y1, color, grosor);
            }
        }

    void rectangulo(PrestamoFrame &prestamo, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color, uint8_t grosor)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            rectangulo(*frame, x, y, ancho, alto, color, grosor);
            }
        }

    void rectanguloRelleno(PrestamoFrame &prestamo, int16_t x, int16_t y, int16_t ancho, int16_t alto, Pixel color)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            rectanguloRelleno(*frame, x, y, ancho, alto, color);
            }
        }

    void dibujarSprite(PrestamoFrame &prestamo, const Sprite &sprite, int16_t x, int16_t y, bool espejo)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            dibujarSprite(*frame, sprite, x, y, espejo);
            }
        }

    void circulo(PrestamoFrame &prestamo, int16_t centroX, int16_t centroY, int16_t radio, Pixel color, uint8_t grosor)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            circulo(*frame, centroX, centroY, radio, color, grosor);
            }
        }

    void circuloRelleno(PrestamoFrame &prestamo, int16_t centroX, int16_t centroY, int16_t radio, Pixel color)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            circuloRelleno(*frame, centroX, centroY, radio, color);
            }
        }

    void dibujarFondo(PrestamoFrame &prestamo, const Sprite &sprite)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            dibujarFondo(*frame, sprite);
            }
        }

    void texto(PrestamoFrame &prestamo, const char *cadena, int16_t x, int16_t y, Pixel color, uint8_t escala)
        {
        Frame *frame = prestamo.frame();
        if (frame != nullptr)
            {
            texto(*frame, cadena, x, y, color, escala);
            }
        }
    }
