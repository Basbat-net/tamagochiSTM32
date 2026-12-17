#pragma once
#include "Graficos.h"

// =====================================================================
//  Sustituye a VentanaPC. [UNIFICADO] Ya no maneja el SPI: el Lienzo
//  dibuja directamente en los frames de la pantalla de Guillermo y
//  mostrar() los manda con su presentar() (ver puente_pantalla.cpp).
//
//  Cableado (el de la placa perforada de Guillermo, SPI2):
//    TFT SCL -> PB13   TFT SDA -> PB15   TFT CS -> PB12
//    TFT DC  -> PB14   TFT RES -> PB1    TFT BL -> 3V (o PB7)
//  Orientacion, colores y desplazamientos: en pantalla.hpp de Guillermo.
// =====================================================================

class PantallaTFT {
public:
    PantallaTFT() {}
    bool estaAbierta() const { return true; }   // igual que VentanaPC
    void procesarEventos() {}                   // en la STM32 no hay mensajes de ventana
    void mostrar(const Lienzo& lienzo);
};
