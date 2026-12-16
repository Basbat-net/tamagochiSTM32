#pragma once
#include <cstdint>

namespace Pantalla {
    static constexpr int ANCHO = 128;
    static constexpr int ALTO = 160;
    static constexpr int TAM_PALETA = 53;   // [STM32] 37 de Javier + 16 de los sprites nuevos
}

// Paleta de 8 bits (0..15 reservados para sprites/juegos, 16..36 para la interfaz)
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
    MARRON = 15,

    // Interfaz estilo objetivo (6 niveles de marco + cartel + barras)
    FONDO_OSC = 16, // Fondo exterior morado muy oscuro
    MARCO_BORDE = 17, // Nivel 1 y 6: contorno indigo oscuro
    MARCO_LUZ = 18, // Nivel 2 luz: bisel azul claro
    MARCO_MEDIO = 19, // Nivel 3: cuerpo azul pizarra
    MARCO_OSC = 20, // Nivel 4 / sombra: ranura azul oscuro
    MARCO_INT_LUZ = 21, // Nivel 5 luz: filo interior claro
    MARCO_INT_OSC = 22, // Nivel 5 sombra: filo interior medio
    TITULO_BG = 23, // Relleno lavanda del cartel superior
    TITULO_SOMBRA = 24, // Sombra interior del cartel superior
    TITULO_TXT = 25, // Texto morado oscuro del titulo
    CREMA_LUZ = 26, // Tramo central lateral: bisel crema claro
    CREMA_SOM1 = 27, // Tramo central lateral: sombra crema suave
    CREMA_SOM2 = 28, // Tramo central lateral: sombra crema media
    STAT_COM = 29, // Naranja calido (COM)
    STAT_FEL = 30, // Verde retro (FEL y [INTRO] JUEGOS)
    STAT_ENE = 31, // Azul acero (ENE y [D] DUCHA)
    STAT_SUC = 32, // Marron tierra (SUC)
    STAT_ROJO = 33, // Rojo ladrillo (VENENOS)
    STAT_MORADO = 34, // Morado medio (ESTADO)
    TXT_GRIS = 35, // Gris oscuro ([ESC])
    CORAZON = 36, // Rosa coral (corazones de inicio)

    // [STM32] Colores de los sprites nuevos (pinguino, elefante, perro)
    AZUL_NOCHE = 37,
    CELESTE = 38,
    CELESTE_OSC = 39,
    CELESTE_CLARO = 40,
    ROSA_OREJA = 41,
    ROSA_OSC = 42,
    SALMON = 43,
    AMARILLO_PICO = 44,
    CREMA_GATO = 45,
    NARANJA_GATO = 46,
    MARRON_GATO = 47,
    BEIGE_GATO = 48,
    CORAL = 49,
    CORAL_OSC = 50,
    MELOCOTON = 51,
    GRIS_PANDA = 52
};

// Tabla de colores reales en RGB565 (lista para enviar al ST7735)
extern const uint16_t PALETA_RGB565[Pantalla::TAM_PALETA];
static constexpr int NUM_COLORES = Pantalla::TAM_PALETA;   // [STM32] usado por PantallaTFT

// [UNIFICADO] El Lienzo ya no guarda sus 20 KB: cada pixel se pasa a RGB565 con la PALETA y se
// escribe directamente en el frame de la pantalla de Guillermo (ver puente_pantalla.cpp).
// Para el resto del juego funciona igual que antes.
class Lienzo {
public:
    Lienzo();

    void limpiar(uint8_t color = Color::NEGRO);
    void dibujarPixel(int x, int y, uint8_t color);
    void dibujarRect(int x, int y, int ancho, int alto, uint8_t color, bool relleno = true);
    void dibujarBarra(int x, int y, int ancho, int alto, int valor, int maxValor,
        uint8_t colorRelleno, uint8_t colorBorde = Color::BLANCO);
    void dibujarBarraRetro(int x, int y, int ancho, int alto, int valor, int maxValor,
        uint8_t color, uint8_t colorFondo = Color::CREMA);
    void dibujarSprite(int x, int y, int ancho, int alto, const uint8_t* datos,
        int escala = 1, bool espejo = false);

    void dibujarCaracter(int x, int y, char c, uint8_t color, int escala = 1);
    void dibujarTexto(int x, int y, const char* texto, uint8_t color, int escala = 1);
    void dibujarTextoCentrado(int y, const char* texto, uint8_t color, int escala = 1);

};