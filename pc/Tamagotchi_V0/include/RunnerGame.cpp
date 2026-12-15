#include "RunnerGame.h"

JuegoCorrer::JuegoCorrer() {
    reiniciar();
}

void JuegoCorrer::reiniciar() {
    mascota = { 15.0f, static_cast<float>(SUELO_Y - 12), 12, 12 };
    velYMascota = 0.0f;
    estaSaltando = false;

    obstaculo = { static_cast<float>(ANCHO_PANTALLA), static_cast<float>(SUELO_Y - 12), 8, 12 };
    velocidad = 3.0f;

    puntuacion = 0;
    finJuego = false;
}

bool JuegoCorrer::comprobarColision() const {
    return (mascota.x < obstaculo.x + obstaculo.ancho) &&
        (mascota.x + mascota.ancho > obstaculo.x) &&
        (mascota.y < obstaculo.y + obstaculo.alto) &&
        (mascota.y + mascota.alto > obstaculo.y);
}

bool JuegoCorrer::actualizar(bool saltoPulsado) {
    if (finJuego) return false;

    bool saltoRealizado = false;

    // 1. Iniciar salto
    if (saltoPulsado && !estaSaltando) {
        velYMascota = FUERZA_SALTO;
        estaSaltando = true;
        saltoRealizado = true;
    }

    // 2. Física vertical (gravedad)
    mascota.y += velYMascota;
    velYMascota += GRAVEDAD;

    // Tope del suelo
    if (mascota.y >= SUELO_Y - mascota.alto) {
        mascota.y = static_cast<float>(SUELO_Y - mascota.alto);
        velYMascota = 0.0f;
        estaSaltando = false;
    }

    // 3. Mover obstáculo
    obstaculo.x -= velocidad;
    if (obstaculo.x + obstaculo.ancho < 0) {
        obstaculo.x = static_cast<float>(ANCHO_PANTALLA + 10);
        puntuacion++;
        if (velocidad < 7.0f) velocidad += 0.2f;
    }

    // 4. Comprobar colisión
    if (comprobarColision()) {
        finJuego = true;
    }

    return saltoRealizado;
}

bool JuegoCorrer::esFinJuego() const { return finJuego; }
uint32_t JuegoCorrer::obtenerPuntuacion() const { return puntuacion; }
Entidad JuegoCorrer::obtenerMascota() const { return mascota; }
Entidad JuegoCorrer::obtenerObstaculo() const { return obstaculo; }