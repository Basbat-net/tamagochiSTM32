#pragma once
#include <cstdint>

// =====================================================================
//  Minijuego de MEMORIA (tipo "Simón dice") con los tres botones:
//  I (izquierdo), C (centro) y D (derecho).
//
//  La mascota enseña una secuencia, el jugador la repite. Cada ronda
//  acertada añade un paso más y va un poco más rápido.
//
//  Fases:
//    MOSTRANDO  -> la máquina enseña la secuencia, botón a botón
//    TU_TURNO   -> el jugador la repite (tiempo límite por pulsación)
//    ACIERTO    -> pausa corta de celebración, luego otra ronda más larga
//    FALLO      -> pulsación equivocada o tiempo agotado: fin de la partida
//
//  Igual que los otros juegos: no depende de Windows ni de la STM32.
//  actualizar() recibe los ms transcurridos y las PULSACIONES (flancos)
//  de cada botón en este fotograma.
// =====================================================================

enum class Boton : uint8_t {
    NINGUNO = 0,
    IZQUIERDO,
    CENTRO,
    DERECHO
};

enum class FaseSecuencia {
    MOSTRANDO,
    TU_TURNO,
    ACIERTO,
    FALLO
};

class JuegoSecuencia {
public:
    static constexpr uint8_t LONGITUD_INICIAL = 3;
    static constexpr uint8_t LONGITUD_MAXIMA = 32;
    static constexpr uint32_t TIEMPO_LIMITE_PULSACION_MS = 3000;

private:
    // Tiempos (ms). Se acortan un poco con cada ronda.
    static constexpr uint32_t ENCENDIDO_INICIAL_MS = 600;
    static constexpr uint32_t ENCENDIDO_MINIMO_MS = 250;
    static constexpr uint32_t APAGADO_MS = 200;
    static constexpr uint32_t PAUSA_ANTES_MOSTRAR_MS = 700;
    static constexpr uint32_t PAUSA_ACIERTO_MS = 900;
    static constexpr uint32_t DESTELLO_PULSACION_MS = 150;

    Boton secuencia[LONGITUD_MAXIMA];
    uint8_t longitud;        // pasos de la ronda actual
    uint8_t indice;          // paso que se está mostrando o que toca pulsar
    FaseSecuencia fase;
    uint32_t tiempoMs;       // tiempo en el paso/fase actual
    bool enPausaInicial;     // pausa antes de enseñar el primer botón

    Boton botonIluminado;    // lo que hay que dibujar encendido ahora mismo
    Boton botonEsperado;     // en caso de fallo: el que había que pulsar
    uint32_t destelloMs;     // cuánto queda del destello de la pulsación del jugador

    uint16_t rondasCompletadas;
    uint16_t record;         // no se borra al reiniciar
    bool nuevoRecord;

    static Boton botonAleatorio();
    uint32_t tiempoEncendidoActual() const;
    void empezarAMostrar();
    void terminarPartida(Boton esperado);

public:
    JuegoSecuencia();

    void reiniciar();

    // Llamar en cada fotograma.
    // Devuelve true en el fotograma en que la partida termina (fallo).
    bool actualizar(uint32_t dtMs, bool pulsoIzq, bool pulsoCentro, bool pulsoDer);

    FaseSecuencia obtenerFase() const;
    Boton obtenerBotonIluminado() const;   // NINGUNO si no hay que encender nada
    Boton obtenerBotonEsperado() const;    // útil para enseñar el fallo
    uint8_t obtenerLongitud() const;       // pasos de la ronda actual
    uint8_t obtenerPasoActual() const;     // cuántos lleva acertados en su turno
    uint16_t obtenerPuntuacion() const;    // rondas completadas
    uint16_t obtenerRecord() const;
    bool esNuevoRecord() const;
    bool esFinJuego() const;
    // Tiempo que le queda al jugador para la siguiente pulsación, en tanto por cien
    uint8_t obtenerPorcentajeTiempoTurno() const;

    // Recompensa para la mascota
    int obtenerFelicidadGanada() const;
    int obtenerEnergiaGastada() const;

    static char letraBoton(Boton b);       // 'I', 'C', 'D' o ' '
};
