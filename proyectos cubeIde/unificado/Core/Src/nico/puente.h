#pragma once
#include <stdint.h>

// =====================================================================
//  Puente entre el juego de Nico/Javier y las librerias de Guillermo.
//  Este fichero NO incluye nada de Guillermo a proposito: su pantalla.hpp
//  tiene un "namespace Color" que choca con el "enum Color" de Graficos.h.
//  Por eso todo lo de Guillermo se usa solo dentro de puente_*.cpp.
// =====================================================================

// ---- Pantalla (puente_pantalla.cpp) ----
// Pixeles RGB565 del frame en el que se esta dibujando (128x160).
// Si no hay ninguno, pide uno a la pantalla de Guillermo (espera a que haya
// uno libre) y le copia el ultimo que se mando, asi el lienzo se comporta
// igual que antes: lo que no se redibuja se queda como estaba.
extern uint16_t* puenteFrameActual;
uint16_t* puentePantallaPedirFrame();
inline uint16_t* puentePantallaPixeles()
{
    return puenteFrameActual ? puenteFrameActual : puentePantallaPedirFrame();
}
// Manda el frame a la pantalla (equivale al antiguo PantallaTFT::mostrar)
void puentePantallaMostrar();

// ---- Botones (puente_botones.cpp) ----
// 0 = IZQUIERDO (boton B, PE7), 1 = CENTRO (boton A, azul PA0), 2 = DERECHO (boton C, PE8)
struct EstadoPuenteBotones
    {
    bool    mantenido[3];     // pulsado ahora mismo
    uint8_t pulsaciones[3];   // cuantas pulsaciones van (da la vuelta a 255, solo se mira si cambia)
    uint8_t cortas;           // pulsaciones cortas del CENTRO
    uint8_t largas;           // pulsaciones largas del CENTRO (800 ms)
    };
void puenteBotonesIniciar();                  // registra los eventos con escribirBoton()
EstadoPuenteBotones puenteBotonesLeer();

// ---- Tiempo y pasos ----
void puenteEsperar(uint32_t ms);              // esperar() de Guillermo (no bloquea al resto de tareas)
uint32_t puentePasosTotales();                // pasos que lleva contados la IMU de Guillermo
