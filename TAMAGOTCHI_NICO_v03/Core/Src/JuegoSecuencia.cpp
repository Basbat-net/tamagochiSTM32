#include "JuegoSecuencia.h"
#include <cstdlib>

JuegoSecuencia::JuegoSecuencia() : record(0) {
    reiniciar();
}

Boton JuegoSecuencia::botonAleatorio() {
    // 1, 2 o 3 -> IZQUIERDO, CENTRO, DERECHO
    return static_cast<Boton>(1 + std::rand() % 3);
}

void JuegoSecuencia::reiniciar() {
    for (uint8_t i = 0; i < LONGITUD_MAXIMA; ++i) {
        secuencia[i] = botonAleatorio();
    }
    longitud = LONGITUD_INICIAL;
    rondasCompletadas = 0;
    nuevoRecord = false;
    botonEsperado = Boton::NINGUNO;
    destelloMs = 0;
    empezarAMostrar();
}

void JuegoSecuencia::empezarAMostrar() {
    fase = FaseSecuencia::MOSTRANDO;
    indice = 0;
    tiempoMs = 0;
    enPausaInicial = true;
    botonIluminado = Boton::NINGUNO;
}

uint32_t JuegoSecuencia::tiempoEncendidoActual() const {
    // Cada ronda 40 ms más rápido, sin bajar del mínimo
    uint32_t reduccion = 40u * rondasCompletadas;
    if (ENCENDIDO_INICIAL_MS <= ENCENDIDO_MINIMO_MS + reduccion) return ENCENDIDO_MINIMO_MS;
    return ENCENDIDO_INICIAL_MS - reduccion;
}

void JuegoSecuencia::terminarPartida(Boton esperado) {
    fase = FaseSecuencia::FALLO;
    botonEsperado = esperado;
    botonIluminado = Boton::NINGUNO;
    if (rondasCompletadas > record) {
        record = rondasCompletadas;
        nuevoRecord = true;
    }
}

bool JuegoSecuencia::actualizar(uint32_t dtMs, bool pulsoIzq, bool pulsoCentro, bool pulsoDer) {
    switch (fase) {

    // ------------------------------------------------------------------
    case FaseSecuencia::MOSTRANDO: {
        // Pulsaciones mientras enseña la secuencia: se ignoran
        tiempoMs += dtMs;

        // Antes del primer botón hay una pausa para que el jugador se prepare
        if (enPausaInicial) {
            if (tiempoMs < PAUSA_ANTES_MOSTRAR_MS) return false;
            enPausaInicial = false;
            tiempoMs = 0;
            botonIluminado = secuencia[0];
            return false;
        }

        uint32_t encendido = tiempoEncendidoActual();
        if (tiempoMs < encendido) {
            botonIluminado = secuencia[indice];               // encendido
        }
        else if (tiempoMs < encendido + APAGADO_MS) {
            botonIluminado = Boton::NINGUNO;                  // hueco entre pasos
        }
        else {
            // Paso terminado: siguiente
            tiempoMs = 0;
            indice++;
            if (indice >= longitud) {
                fase = FaseSecuencia::TU_TURNO;
                indice = 0;
                botonIluminado = Boton::NINGUNO;
            }
            else {
                botonIluminado = secuencia[indice];
            }
        }
        return false;
    }

    // ------------------------------------------------------------------
    case FaseSecuencia::TU_TURNO: {
        // El destello de la pulsación del jugador se apaga solo
        if (destelloMs > dtMs) destelloMs -= dtMs;
        else { destelloMs = 0; botonIluminado = Boton::NINGUNO; }

        // ¿Qué ha pulsado? (si pulsa dos a la vez, cuenta como fallo)
        int numPulsados = (pulsoIzq ? 1 : 0) + (pulsoCentro ? 1 : 0) + (pulsoDer ? 1 : 0);
        Boton pulsado = Boton::NINGUNO;
        if (pulsoIzq) pulsado = Boton::IZQUIERDO;
        if (pulsoCentro) pulsado = Boton::CENTRO;
        if (pulsoDer) pulsado = Boton::DERECHO;

        if (numPulsados == 0) {
            tiempoMs += dtMs;
            if (tiempoMs >= TIEMPO_LIMITE_PULSACION_MS) {
                terminarPartida(secuencia[indice]);           // tiempo agotado
                return true;
            }
            return false;
        }

        if (numPulsados > 1 || pulsado != secuencia[indice]) {
            terminarPartida(secuencia[indice]);               // se ha equivocado
            return true;
        }

        // Acierto en este paso
        botonIluminado = pulsado;
        destelloMs = DESTELLO_PULSACION_MS;
        tiempoMs = 0;
        indice++;

        if (indice >= longitud) {
            rondasCompletadas++;
            fase = FaseSecuencia::ACIERTO;
        }
        return false;
    }

    // ------------------------------------------------------------------
    case FaseSecuencia::ACIERTO:
        tiempoMs += dtMs;
        if (tiempoMs >= DESTELLO_PULSACION_MS) botonIluminado = Boton::NINGUNO;
        if (tiempoMs >= PAUSA_ACIERTO_MS) {
            if (longitud < LONGITUD_MAXIMA) {
                longitud++;
                empezarAMostrar();
            }
            else {
                // Ha completado la secuencia máxima: fin con victoria
                terminarPartida(Boton::NINGUNO);
                return true;
            }
        }
        return false;

    // ------------------------------------------------------------------
    case FaseSecuencia::FALLO:
    default:
        return false;
    }
}

FaseSecuencia JuegoSecuencia::obtenerFase() const { return fase; }
Boton JuegoSecuencia::obtenerBotonIluminado() const { return botonIluminado; }
Boton JuegoSecuencia::obtenerBotonEsperado() const { return botonEsperado; }
uint8_t JuegoSecuencia::obtenerLongitud() const { return longitud; }
uint8_t JuegoSecuencia::obtenerPasoActual() const {
    return (fase == FaseSecuencia::TU_TURNO || fase == FaseSecuencia::ACIERTO) ? indice : 0;
}
uint16_t JuegoSecuencia::obtenerPuntuacion() const { return rondasCompletadas; }
uint16_t JuegoSecuencia::obtenerRecord() const { return record; }
bool JuegoSecuencia::esNuevoRecord() const { return nuevoRecord; }
bool JuegoSecuencia::esFinJuego() const { return fase == FaseSecuencia::FALLO; }

uint8_t JuegoSecuencia::obtenerPorcentajeTiempoTurno() const {
    if (fase != FaseSecuencia::TU_TURNO) return 100;
    if (tiempoMs >= TIEMPO_LIMITE_PULSACION_MS) return 0;
    return static_cast<uint8_t>(100 - (tiempoMs * 100) / TIEMPO_LIMITE_PULSACION_MS);
}

int JuegoSecuencia::obtenerFelicidadGanada() const {
    if (fase != FaseSecuencia::FALLO) return 0;
    int f = 3 + 4 * rondasCompletadas;   // 3 por jugar, 4 por ronda superada
    return (f > 30) ? 30 : f;
}

int JuegoSecuencia::obtenerEnergiaGastada() const {
    return (fase == FaseSecuencia::FALLO) ? 3 : 0;
}

char JuegoSecuencia::letraBoton(Boton b) {
    switch (b) {
    case Boton::IZQUIERDO: return 'I';
    case Boton::CENTRO:    return 'C';
    case Boton::DERECHO:   return 'D';
    default:               return ' ';
    }
}
