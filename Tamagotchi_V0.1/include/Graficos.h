
#pragma once
#include <cstdint>

namespace Pantalla {
    static constexpr int ANCHO = 128;
    static constexpr int ALTO = 160;
}

// Paleta de 8 bits (índice 0 = transparente para sprites)
enum Color : uint8_t {
    TRANSPARENTE = 0,
    NEGRO = 1,
    BLANCO = 2,
    ROJO = 3,
    VERDE = 4,
    AZUL = 5,
    AMARILLO = 6,
    NARANJA = 7,
    ROSA = 8,
    CIAN = 9,
    GRIS_OSC = 10,
    GRIS_CLARO = 11,
    MORADO = 12,
    VERDE_OSC = 13,
    CREMA = 14,
    MARRON = 15
};

// Tabla de colores reales en RGB565 (lista para enviar al ST7735)
extern const uint16_t PALETA_RGB565[16];

class Lienzo {
private:
    uint8_t buffer[Pantalla::ANCHO * Pantalla::ALTO]; // 20 KB exactos

public:
    Lienzo();
    void dibujarCaracter(int x, int y, char c, uint8_t color, int escala = 1);
    void dibujarTexto(int x, int y, const char* texto, uint8_t color, int escala = 1);
    void limpiar(uint8_t color = Color::NEGRO);
    void dibujarPixel(int x, int y, uint8_t color);
    void dibujarRect(int x, int y, int ancho, int alto, uint8_t color, bool relleno = true);
    void dibujarBarra(int x, int y, int ancho, int alto, int valor, int maxValor,
        uint8_t colorRelleno, uint8_t colorBorde = Color::BLANCO);
    void dibujarSprite(int x, int y, int ancho, int alto, const uint8_t* datos,
        int escala = 1, bool espejo = false);

    const uint8_t* obtenerBuffer() const;
};