#include "JuegoToques.h"

JuegoToques::JuegoToques() : record(0) {
    reiniciar();
}

void JuegoToques::reiniciar() {
    fase = FaseToques::PREPARADO;
    tiempoEnFaseMs = 0;
    toques = 0;
    nuevoRecord = false;
}

bool JuegoToques::actualizar(uint32_t dtMs, bool pulsoIzquierdo) {
    switch (fase) {
    case FaseToques::PREPARADO:
        // Las pulsaciones durante la cuenta atrás no cuentan
        tiempoEnFaseMs += dtMs;
        if (tiempoEnFaseMs >= DURACION_CUENTA_ATRAS_MS) {
            fase = FaseToques::JUGANDO;
            tiempoEnFaseMs = 0;
        }
        return false;

    case FaseToques::JUGANDO:
        if (pulsoIzquierdo && toques < 999) {
            toques++;
        }
        tiempoEnFaseMs += dtMs;
        if (tiempoEnFaseMs >= DURACION_JUEGO_MS) {
            fase = FaseToques::FIN;
            if (toques > record) {
                record = toques;
                nuevoRecord = true;
            }
            return true;
        }
        return false;

    case FaseToques::FIN:
    default:
        return false;
    }
}

FaseToques JuegoToques::obtenerFase() const { return fase; }
uint16_t JuegoToques::obtenerToques() const { return toques; }
uint16_t JuegoToques::obtenerRecord() const { return record; }
bool JuegoToques::esNuevoRecord() const { return nuevoRecord; }
bool JuegoToques::esFinJuego() const { return fase == FaseToques::FIN; }

uint8_t JuegoToques::obtenerSegundosRestantes() const {
    uint32_t total = (fase == FaseToques::PREPARADO) ? DURACION_CUENTA_ATRAS_MS
                   : (fase == FaseToques::JUGANDO)   ? DURACION_JUEGO_MS
                   : 0;
    if (tiempoEnFaseMs >= total) return 0;
    // Redondeo hacia arriba: 2999 ms -> 3 s, 1 ms -> 1 s
    return static_cast<uint8_t>((total - tiempoEnFaseMs + 999) / 1000);
}

uint8_t JuegoToques::obtenerPorcentajeRestante() const {
    if (fase == FaseToques::PREPARADO) return 100;
    if (fase == FaseToques::FIN) return 0;
    return static_cast<uint8_t>(100 - (tiempoEnFaseMs * 100) / DURACION_JUEGO_MS);
}

int JuegoToques::obtenerFelicidadGanada() const {
    if (fase != FaseToques::FIN) return 0;
    if (toques >= 25) return 20;   // muy rápido
    if (toques >= 15) return 12;
    if (toques >= 8)  return 6;
    return 2;                      // al menos ha jugado
}

int JuegoToques::obtenerEnergiaGastada() const {
    return (fase == FaseToques::FIN) ? 5 : 0;
}
