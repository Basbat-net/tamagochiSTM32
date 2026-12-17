#pragma once
#include <cstdint>

class JuegoPelota {
public:
    static constexpr uint8_t ANCHO_PANTALLA = 128;
    static constexpr uint8_t ALTO_PANTALLA = 64;
    static constexpr uint8_t SUELO_Y = 56;

private:
    static constexpr float VELOCIDAD_MASCOTA = 3.8f;
    static constexpr float GRAVEDAD = 0.22f;
    static constexpr float VELOCIDAD_REBOTE = -4.2f;

    float mascotaX;
    float mascotaY;
    uint8_t mascotaAncho;
    uint8_t mascotaAlto;

    float pelotaX;
    float pelotaY;
    float pelotaVelX;
    float pelotaVelY;
    uint8_t pelotaTam;

    uint16_t puntuacion;
    uint16_t record;
    bool nuevoRecord;
    bool finJuego;

    bool comprobarColisionCabeza() const;

public:
    JuegoPelota();

    void reiniciar();

    // Llamar en cada fotograma (~30 FPS).
    // Devuelve true en el fotograma en que la pelota toca el suelo (fin de partida).
    bool actualizar(bool izquierdaPulsada, bool derechaPulsada, uint32_t dtMs);   // [UNIFICADO] dtMs = tiempo pasado

    float obtenerMascotaX() const;
    float obtenerMascotaY() const;
    float obtenerPelotaX() const;
    float obtenerPelotaY() const;

    uint16_t obtenerPuntuacion() const;
    uint16_t obtenerRecord() const;
    bool esNuevoRecord() const;
    bool esFinJuego() const;

    // Recompensa para la mascota
    int obtenerFelicidadGanada() const;
    int obtenerEnergiaGastada() const;
}; 