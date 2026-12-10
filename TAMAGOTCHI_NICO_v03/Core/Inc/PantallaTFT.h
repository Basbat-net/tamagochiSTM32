#pragma once
#include "Graficos.h"

// =====================================================================
//  Sustituye a VentanaPC: en vez de una ventana de Windows, manda el
//  Lienzo (128x160, paleta de 16 colores) a la TFT ST7735S de 1,8".
//
//  Cableado (SPI4, todos libres en la STM32F411E-DISCO):
//    TFT VCC -> 3V      TFT GND -> GND
//    TFT SCL -> PE12 (SPI4_SCK)    TFT SDA -> PE14 (SPI4_MOSI)
//    TFT RES -> PE8     TFT DC  -> PE10
//    TFT CS  -> PE11    TFT BL  -> PE9 (se pone a 1 = luz encendida)
// =====================================================================

// ---- AJUSTES (cámbialos si la imagen sale rara) ---------------------
// Orientación y orden de color. 0xC8 = vertical, BGR (lo típico en
// los módulos rojos de 1,8"). Si sale boca abajo prueba 0x08.
// Si el rojo y el azul salen cambiados, quita el 0x08: 0xC0 (o 0x00).
#define TFT_MADCTL        0xC0   // 09/12: con 0xC8 el naranja salía azul en el módulo de Nico
// Desplazamiento de la ventana (algunos módulos "green tab" usan 2 y 1)
#define TFT_OFFSET_X      0
#define TFT_OFFSET_Y      0
// 1 = invertir colores (si el negro sale blanco)
#define TFT_INVERTIR      0
// Divisor del SPI4 (APB2 = 96 MHz): 4 -> 24 MHz. Si ves basura, pon 8.
#define TFT_SPI_PRESCALER SPI_BAUDRATEPRESCALER_4
// ---------------------------------------------------------------------

class PantallaTFT {
public:
    PantallaTFT();
    bool estaAbierta() const { return true; }   // igual que VentanaPC
    void procesarEventos() {}                   // en la STM32 no hay mensajes de ventana
    void mostrar(const Lienzo& lienzo);
};
