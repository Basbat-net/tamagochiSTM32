#pragma once
#include <cstdint>

struct Entidad {
    float x, y;
    uint8_t ancho, alto;
};

class JuegoCorrer {
public:
    static constexpr uint8_t ANCHO_PANTALLA = 128;
    static constexpr uint8_t ALTO_PANTALLA = 64;
    static constexpr uint8_t SUELO_Y = 54;

private:
    static constexpr float GRAVEDAD = 1.1f;
    static constexpr float FUERZA_SALTO = -9.5f;

    Entidad mascota;
    float velYMascota;
    bool estaSaltando;

    Entidad obstaculo;
    bool obstaculoPajaro;   // [NUEVO] true = pájaro volando (NO hay que saltar), false = arbusto
    float velocidad;

    void colocarObstaculo(float x);   // [NUEVO] elige arbusto o pájaro y lo pone en x

    uint32_t puntuacion;
    bool finJuego;

    bool comprobarColision() const;

public:
    JuegoCorrer();

    void reiniciar();
    bool actualizar(bool saltoPulsado, uint32_t dtMs); // Devuelve true si se ejecutó un salto [UNIFICADO] dtMs = tiempo pasado

    bool esFinJuego() const;
    uint32_t obtenerPuntuacion() const;
    Entidad obtenerMascota() const;
    Entidad obtenerObstaculo() const;
    bool obstaculoEsPajaro() const;   // [NUEVO]
};