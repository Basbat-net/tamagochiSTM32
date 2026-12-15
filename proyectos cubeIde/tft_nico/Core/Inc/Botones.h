#pragma once
#include <cstdint>

// =====================================================================
//  Sustituye al teclado del PC (GetAsyncKeyState) por 3 botones:
//
//    IZQUIERDO -> PC6  (pulsador externo entre PC6 y GND)
//    CENTRO    -> PA0  (botón azul USER de la placa)
//    DERECHO   -> PC8  (pulsador externo entre PC8 y GND)
//
//  Equivalencias con el teclado de la versión de Windows:
//    Flecha IZQ  -> IZQUIERDO          Flecha DER -> DERECHO
//    Flecha ABAJO (centro) / ESPACIO / INTRO -> CENTRO (pulsación corta)
//    ESC         -> CENTRO mantenido 1 segundo
//    Teclas C, D, T, M, P, E del menú -> cursor con IZQ/DER + CENTRO
// =====================================================================

enum class BotonFisico : uint8_t { IZQUIERDO = 0, CENTRO = 1, DERECHO = 2 };

namespace Botones {
    static constexpr uint32_t TIEMPO_LARGO_MS = 1000;   // mantener para "ESC"

    void iniciar();
    void actualizar();                      // llamar una vez por fotograma

    bool mantenido(BotonFisico b);          // como GetAsyncKeyState: está pulsado ahora
    bool pulsado(BotonFisico b);            // flanco de pulsación (un true por pulsación)
    bool centroCorto();                     // CENTRO soltado antes de 1 s  ("INTRO")
    bool centroLargo();                     // CENTRO mantenido 1 s          ("ESC")
    void olvidar();                         // descarta pulsaciones pendientes al cambiar de pantalla
}
