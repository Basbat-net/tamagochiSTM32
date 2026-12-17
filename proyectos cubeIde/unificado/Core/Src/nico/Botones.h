#pragma once
#include <cstdint>

// =====================================================================
//  Sustituye al teclado del PC (GetAsyncKeyState) por 3 botones:
//
//  [UNIFICADO] Ahora se leen con los botones de Guillermo (puente_botones.cpp):
//    IZQUIERDO -> boton B: PE7  (pulsador entre PE7 y 3V)
//    CENTRO    -> boton A: PA0  (botón azul USER de la placa)
//    DERECHO   -> boton C: PE8  (pulsador entre PE8 y 3V)
//
//  Equivalencias con el teclado de la versión de Windows:
//    Flecha IZQ  -> IZQUIERDO          Flecha DER -> DERECHO
//    Flecha ABAJO (centro) / ESPACIO / INTRO -> CENTRO (pulsación corta)
//    ESC         -> CENTRO mantenido 0,8 segundos
//    Teclas C, D, T, M, P, E del menú -> cursor con IZQ/DER + CENTRO
// =====================================================================

enum class BotonFisico : uint8_t { IZQUIERDO = 0, CENTRO = 1, DERECHO = 2 };

namespace Botones {
    static constexpr uint32_t TIEMPO_LARGO_MS = 800;    // [UNIFICADO] lo marca Guillermo (TICKS_PULSACION_LARGA)

    void iniciar();
    void actualizar();                      // llamar una vez por fotograma

    bool mantenido(BotonFisico b);          // como GetAsyncKeyState: está pulsado ahora
    bool pulsado(BotonFisico b);            // flanco de pulsación (un true por pulsación)
    bool centroCorto();                     // CENTRO soltado antes de 1 s  ("INTRO")
    bool centroLargo();                     // CENTRO mantenido 1 s          ("ESC")
    void olvidar();                         // descarta pulsaciones pendientes al cambiar de pantalla
}
