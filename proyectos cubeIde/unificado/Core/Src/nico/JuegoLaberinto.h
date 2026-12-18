#pragma once
#include <cstdint>

// =====================================================================
//  Minijuego LABERINTO — 100% con sensor IMU (SIN botones para moverse)
//
//  - Genera laberintos aleatorios de dificultad variable (Facil 7x7,
//    Media 8x8, Dificil 9x9) con camino unico garantizado entre
//    20 y 70 pasos (nunca se puede salir en < 20 ni > 70 pasos).
//  - SOLO avanza dando pasos reales caminando (detector de pasos de la IMU).
//    Inclinar la placa elige direccion en los cruces, pero no mueve la
//    mascota hasta que camines.
// =====================================================================

enum DirLaberinto : uint8_t {
    DIR_LAB_NINGUNA = 0,
    DIR_LAB_NORTE   = 1,
    DIR_LAB_ESTE    = 2,
    DIR_LAB_SUR     = 4,
    DIR_LAB_OESTE   = 8
};

class JuegoLaberinto {
public:
    static constexpr int MAX_ANCHO        = 9;
    static constexpr int MAX_ALTO         = 9;
    static constexpr int MIN_PASOS_SALIDA = 20;
    static constexpr int MAX_PASOS_SALIDA = 70;

    // Ajustes de direccion por inclinacion de la IMU (grados respecto al 0)
    // Si algun eje te resulta invertido segun como montes el MPU6050, pon -1.0f aqui.
    static constexpr float SIGNO_X             = 1.0f;
    static constexpr float SIGNO_Y             = 1.0f;
    static constexpr float UMBRAL_INCLINACION  = 15.0f;   // grados para elegir direccion en cruces
    static constexpr float UMBRAL_GIRO_ESQUINA = 10.0f;   // ayuda suave en giros diagonales

private:
    uint8_t pasoAbierto[MAX_ALTO][MAX_ANCHO];   // mascara de bits DirLaberinto con pasillos abiertos
    uint8_t visitado[MAX_ALTO][MAX_ANCHO];      // rastro de casillas pisadas
    int ancho;
    int alto;
    uint8_t dificultad;                         // 0 = FACIL, 1 = MEDIA, 2 = DIFICIL
    int inicioX, inicioY;
    int salidaX, salidaY;
    int jugadorX, jugadorY;
    int distMinima;                             // camino minimo real (siempre en 20..70)
    int pasosDados;                             // pasos reales dados en la partida actual
    uint8_t dirApuntada;                        // direccion hacia la que avanzara el proximo paso
    uint8_t dirUltima;                          // direccion del ultimo paso (para seguir pasillos sin volver atras)
    bool ganado;
    bool perdido;

    bool generarConRango(int w, int h, int minObj, int maxObj);
    void generarRespaldo();
    uint8_t elegirDireccionAuto() const;
    bool intentarPaso(uint8_t dir);

public:
    JuegoLaberinto();

    void reiniciar();

    // Avanza SOLO con pasos reales de la IMU (pasosNuevos > 0). Sin botones para moverse.
    // Inclinar la placa (dx, dy) actualiza hacia donde mira/gira en los cruces.
    // Devuelve true si la mascota avanzo al menos 1 casilla en este fotograma.
    bool actualizar(bool hayImu, uint16_t pasosNuevos, float dx, float dy);

    int obtenerAncho() const            { return ancho; }
    int obtenerAlto() const             { return alto; }
    uint8_t obtenerDificultad() const   { return dificultad; }
    const char* nombreDificultad() const;
    uint8_t obtenerPasillos(int x, int y) const;
    bool estaVisitado(int x, int y) const;

    int obtenerJugadorX() const         { return jugadorX; }
    int obtenerJugadorY() const         { return jugadorY; }
    int obtenerSalidaX() const          { return salidaX; }
    int obtenerSalidaY() const          { return salidaY; }
    int obtenerPasosDados() const       { return pasosDados; }
    int obtenerDistMinima() const       { return distMinima; }
    uint8_t obtenerDireccion() const    { return dirApuntada; }

    bool haGanado() const               { return ganado; }
    bool haPerdido() const              { return perdido; }
    bool esFinJuego() const             { return ganado || perdido; }
};
