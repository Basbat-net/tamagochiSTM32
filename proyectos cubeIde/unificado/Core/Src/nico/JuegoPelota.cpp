#include "JuegoPelota.h"
#include <cstdlib>

JuegoPelota::JuegoPelota() : record(0) {
    reiniciar();
}

void JuegoPelota::reiniciar() {
    mascotaAncho = 12;
    mascotaAlto = 8;
    mascotaX = (ANCHO_PANTALLA - mascotaAncho) / 2.0f;
    mascotaY = static_cast<float>(SUELO_Y - mascotaAlto);

    pelotaTam = 4;
    pelotaX = (ANCHO_PANTALLA - pelotaTam) / 2.0f;
    pelotaY = 10.0f;
    // Pequeña velocidad horizontal inicial aleatoria (-1.0 a +1.0)
    pelotaVelX = (std::rand() % 2 == 0 ? 1.0f : -1.0f) * (0.6f + (std::rand() % 6) / 10.0f);
    pelotaVelY = 0.0f;

    puntuacion = 0;
    nuevoRecord = false;
    finJuego = false;
}

bool JuegoPelota::comprobarColisionCabeza() const {
    return (pelotaX < mascotaX + mascotaAncho) &&
        (pelotaX + pelotaTam > mascotaX) &&
        (pelotaY + pelotaTam >= mascotaY) &&
        (pelotaY <= mascotaY + mascotaAlto);
}

bool JuegoPelota::actualizar(bool izquierdaPulsada, bool derechaPulsada) {
    if (finJuego) return false;

    // 1. Movimiento horizontal de la mascota
    if (izquierdaPulsada && !derechaPulsada) {
        mascotaX -= VELOCIDAD_MASCOTA;
        if (mascotaX < 0.0f) mascotaX = 0.0f;
    }
    else if (derechaPulsada && !izquierdaPulsada) {
        mascotaX += VELOCIDAD_MASCOTA;
        if (mascotaX > ANCHO_PANTALLA - mascotaAncho) {
            mascotaX = static_cast<float>(ANCHO_PANTALLA - mascotaAncho);
        }
    }

    // 2. Física de la pelota
    pelotaX += pelotaVelX;
    pelotaY += pelotaVelY;
    pelotaVelY += GRAVEDAD;

    // Rebote en paredes izquierda y derecha
    if (pelotaX <= 0.0f) {
        pelotaX = 0.0f;
        pelotaVelX = -pelotaVelX;
    }
    else if (pelotaX >= ANCHO_PANTALLA - pelotaTam) {
        pelotaX = static_cast<float>(ANCHO_PANTALLA - pelotaTam);
        pelotaVelX = -pelotaVelX;
    }

    // Rebote en el techo
    if (pelotaY <= 0.0f) {
        pelotaY = 0.0f;
        if (pelotaVelY < 0.0f) pelotaVelY = -pelotaVelY * 0.5f;
    }

    // 3. Toque con la cabeza (solo si la pelota está bajando)
    if (pelotaVelY > 0.0f && comprobarColisionCabeza()) {
        pelotaY = mascotaY - pelotaTam;
        pelotaVelY = VELOCIDAD_REBOTE;

        // El ángulo de salida depende de en qué parte de la cabeza golpea
        float centroMascota = mascotaX + mascotaAncho / 2.0f;
        float centroPelota = pelotaX + pelotaTam / 2.0f;
        float desplazamiento = (centroPelota - centroMascota) / (mascotaAncho / 2.0f); // -1.0 a +1.0

        pelotaVelX = desplazamiento * 2.6f;
        // Evitar que rebote completamente vertical para mantener el reto
        if (pelotaVelX > -0.4f && pelotaVelX < 0.4f) {
            pelotaVelX = (std::rand() % 2 == 0) ? 0.7f : -0.7f;
        }

        puntuacion++;
    }

    // 4. Comprobar si la pelota cae al suelo
    if (pelotaY + pelotaTam >= SUELO_Y) {
        pelotaY = static_cast<float>(SUELO_Y - pelotaTam);
        finJuego = true;
        if (puntuacion > record) {
            record = puntuacion;
            nuevoRecord = true;
        }
        return true;
    }

    return false;
}

float JuegoPelota::obtenerMascotaX() const { return mascotaX; }
float JuegoPelota::obtenerMascotaY() const { return mascotaY; }
float JuegoPelota::obtenerPelotaX() const { return pelotaX; }
float JuegoPelota::obtenerPelotaY() const { return pelotaY; }

uint16_t JuegoPelota::obtenerPuntuacion() const { return puntuacion; }
uint16_t JuegoPelota::obtenerRecord() const { return record; }
bool JuegoPelota::esNuevoRecord() const { return nuevoRecord; }
bool JuegoPelota::esFinJuego() const { return finJuego; }

int JuegoPelota::obtenerFelicidadGanada() const {
    if (!finJuego) return 0;
    int f = 2 + static_cast<int>(puntuacion) * 2;
    return (f > 30) ? 30 : f;
}

int JuegoPelota::obtenerEnergiaGastada() const {
    return finJuego ? static_cast<int>(puntuacion / 2) : 0;
}