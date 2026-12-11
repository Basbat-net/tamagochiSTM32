#pragma once
#include <cstdint>

// =====================================================================
//  Minijuego de REACCIÓN: dar el máximo de toques al botón IZQUIERDO
//  en 3 segundos.
//
//  Fases:  PREPARADO (cuenta atrás 3-2-1)  ->  JUGANDO (3 s)  ->  FIN
//
//  No depende de Windows ni de la STM32: quien lo use solo tiene que
//  llamar a actualizar() en cada fotograma diciéndole cuántos ms han
//  pasado y si se ha PULSADO el botón izquierdo en ese fotograma
//  (flanco de bajada: una pulsación = un true, aunque se mantenga).
// =====================================================================

enum class FaseToques {
    PREPARADO,  // cuenta atrás antes de empezar
    JUGANDO,    // contando toques
    FIN         // tiempo agotado, mostrar resultado
};

class JuegoToques {
public:
    static constexpr uint32_t DURACION_CUENTA_ATRAS_MS = 3000;
    static constexpr uint32_t DURACION_JUEGO_MS = 3000;

private:
    FaseToques fase;
    uint32_t tiempoEnFaseMs;
    uint16_t toques;
    uint16_t record;          // no se borra al reiniciar
    bool nuevoRecord;

public:
    JuegoToques();

    void reiniciar();

    // Llamar en cada fotograma.
    //   dtMs              -> milisegundos desde la llamada anterior
    //   pulsoIzquierdo    -> true si el botón izquierdo se ha pulsado en este fotograma
    // Devuelve true en el fotograma en que la partida termina.
    bool actualizar(uint32_t dtMs, bool pulsoIzquierdo);

    FaseToques obtenerFase() const;
    uint16_t obtenerToques() const;
    uint16_t obtenerRecord() const;
    bool esNuevoRecord() const;
    bool esFinJuego() const;

    // Segundos que quedan de la cuenta atrás (3, 2, 1) o del juego (3, 2, 1)
    uint8_t obtenerSegundosRestantes() const;
    // Tiempo restante de juego en tanto por cien (100 al empezar, 0 al acabar). Para dibujar barras.
    uint8_t obtenerPorcentajeRestante() const;

    // Recompensa para la mascota según el resultado
    int obtenerFelicidadGanada() const;
    int obtenerEnergiaGastada() const;
};
