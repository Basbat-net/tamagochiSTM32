#pragma once
// =====================================================================
//  [UNIFICADO] Todo lo que el juego dibuja pasa por la pantalla y la
//  libreria grafico:: de Guillermo (pantalla.hpp y grafico.hpp).
//  Aqui solo hay:
//    - Paleta: los colores del juego ya en 16 bits (RGB565), con los mismos
//      nombres que tenia el enum Color de antes + paleta de modo NOCHE (LDR).
//    - Unas pocas ayudas hechas con grafico:: (texto centrado, barras,
//      la mascota, el fondo de los menus, cielo dia/noche...).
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

    // Interfaz de Javier - Modo DIA (marco de 6 niveles + cartel + barras)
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

    // Interfaz y escenarios - Modo NOCHE (LDR sin luz)
    constexpr Pixel NOCHE_FONDO_OSC     = crearColor(6, 9, 20);
    constexpr Pixel NOCHE_MARCO_BORDE   = crearColor(12, 16, 36);
    constexpr Pixel NOCHE_MARCO_LUZ     = crearColor(88, 104, 152);
    constexpr Pixel NOCHE_MARCO_MEDIO   = crearColor(44, 54, 92);
    constexpr Pixel NOCHE_MARCO_OSC     = crearColor(20, 26, 52);
    constexpr Pixel NOCHE_MARCO_INT_LUZ = crearColor(66, 78, 122);
    constexpr Pixel NOCHE_MARCO_INT_OSC = crearColor(26, 32, 62);
    constexpr Pixel NOCHE_TITULO_BORDE  = crearColor(120, 136, 184);
    constexpr Pixel NOCHE_TITULO_BG     = crearColor(40, 48, 88);
    constexpr Pixel NOCHE_TITULO_SOMBRA = crearColor(24, 30, 60);
    constexpr Pixel NOCHE_TITULO_TXT    = crearColor(224, 232, 255);
    constexpr Pixel NOCHE_PANEL_LUZ     = crearColor(52, 60, 96);
    constexpr Pixel NOCHE_PANEL         = crearColor(26, 32, 56);
    constexpr Pixel NOCHE_PANEL_SOM1    = crearColor(18, 22, 42);
    constexpr Pixel NOCHE_PANEL_SOM2    = crearColor(12, 16, 32);
    constexpr Pixel NOCHE_TXT_PRINCIPAL = crearColor(228, 234, 248);
    constexpr Pixel NOCHE_TXT_GRIS      = crearColor(148, 160, 196);
    constexpr Pixel NOCHE_STAT_COM      = crearColor(255, 192, 92);
    constexpr Pixel NOCHE_STAT_FEL      = crearColor(96, 224, 136);
    constexpr Pixel NOCHE_STAT_ENE      = crearColor(96, 188, 255);
    constexpr Pixel NOCHE_STAT_SUC      = crearColor(204, 152, 104);
    constexpr Pixel NOCHE_STAT_ROJO     = crearColor(255, 112, 112);
    constexpr Pixel NOCHE_STAT_MORADO   = crearColor(188, 156, 255);

    // Escenarios exteriores y tinte de sprites en modo NOCHE
    constexpr Pixel NOCHE_CIELO         = crearColor(10, 22, 68);    // cielo azul marino
    constexpr Pixel NOCHE_CESPED        = crearColor(18, 88, 44);
    constexpr Pixel NOCHE_CESPED_OSC    = crearColor(10, 52, 26);
    constexpr Pixel NOCHE_TIERRA        = crearColor(58, 34, 18);
    constexpr Pixel NOCHE_TINTE_SPRITE  = crearColor(16, 28, 76);

    // Colores de los animales (para las manchas del huevo)
    constexpr Pixel AZUL_NOCHE = 0x2968;
    constexpr Pixel CELESTE = 0x9E9F;
    constexpr Pixel NARANJA_GATO = 0xE447;
    constexpr Pixel CORAL = 0xEBC9;
    constexpr Pixel GRIS_PANDA = 0x31A7;
    }

namespace Dibujo
    {
    // ---- Modo Dia / Noche (controlado por el sensor LDR) ----
    void fijarModoNoche(bool noche);
    bool esModoNoche();

    // Colores dinamicos segun el tema activo (Dia = originales, Noche = interfaz oscura)
    Pixel colorPanel();
    Pixel colorTexto();
    Pixel colorTextoGris();
    Pixel colorTituloBg();
    Pixel colorTituloSombra();
    Pixel colorTituloTxt();
    Pixel colorMarcoBorde();
    Pixel colorStatCom();
    Pixel colorStatFel();
    Pixel colorStatEne();
    Pixel colorStatSuc();
    Pixel colorStatRojo();
    Pixel colorStatMorado();
    Pixel colorCielo();
    Pixel colorCesped();
    Pixel colorCespedOsc();
    Pixel colorTierra();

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
    // Barra de Javier con esquinas recortadas y el relleno separado 1 px del borde.
    // Con colorFondo == TRANSPARENTE usa automaticamente colorPanel() (crema de dia, oscuro de noche).
    void barraRetro(PrestamoFrame &f, int x, int y, int ancho, int alto, int valor, int maxValor,
                    Pixel color, Pixel colorFondo = Paleta::TRANSPARENTE);

    void elipseRellena(PrestamoFrame &f, int cx, int cy, int rx, int ry, Pixel color);

    // Dibuja un sprite a tamano real respetando el modo noche (de dia = grafico::dibujarSprite exacto;
    // de noche = aplica tinte nocturno lunar).
    void sprite(PrestamoFrame &f, const Sprite &s, int x, int y, bool espejo = false);

    // Un sprite a otro tamano (ancho x alto), cogiendo el pixel mas cercano. silueta != TRANSPARENTE: todo de ese color
    void spriteEscalado(PrestamoFrame &f, const Sprite &s, int x, int y, int ancho, int alto,
                        bool espejo = false, Pixel silueta = Paleta::TRANSPARENTE);

    // La mascota de una especie dentro de una caja cuadrada de "caja" pixeles con la esquina en (x, y).
    // Si el sprite cabe se dibuja a su tamano, centrado y apoyado abajo;
    // si no cabe, se reduce al tamano de la caja. silueta = gris entera (especie sin descubrir)
    void mascota(PrestamoFrame &f, uint8_t especie, PoseMascota pose, int x, int y, int caja,
                 bool espejo = false, bool silueta = false);

    // Cielo para minijuegos exteriores (de dia = azul celeste/cian; de noche = azul marino + luna y estrellas)
    void cieloJuego(PrestamoFrame &f, int yInicio, int yFin, uint32_t ahora);

    // Icono pequeno (9x9) de sol (dia) o luna creciente (noche) para indicar el estado del LDR
    void iconoCiclo(PrestamoFrame &f, int x, int y);

    // Corazon de 5x5 y fondo de los menus (interfaz de Javier, adaptada a dia y noche)
    void corazon(PrestamoFrame &f, int x, int y, Pixel color = Paleta::CORAZON);
    void fondoMenu(PrestamoFrame &f, const char *titulo);
    }
