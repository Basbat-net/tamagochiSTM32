#include "RunnerGame.h"
#include <cstdlib>

JuegoCorrer::JuegoCorrer() {
    reiniciar();
}

void JuegoCorrer::reiniciar() {
    mascota = { 15.0f, static_cast<float>(SUELO_Y - 12), 12, 12 };
    velYMascota = 0.0f;
    estaSaltando = false;

    puntuacion = 0;
    colocarObstaculo(static_cast<float>(ANCHO_PANTALLA));   // [NUEVO] el primero siempre es arbusto
    velocidad = 3.0f;

    finJuego = false;
}

// [NUEVO] Arbusto en el suelo (hay que saltarlo) o pájaro a la altura de un
// salto (hay que quedarse en el suelo: si saltas, chocas con él).
void JuegoCorrer::colocarObstaculo(float x) {
    obstaculoPajaro = (puntuacion >= 2) && (std::rand() % 100 < 35);
    if (obstaculoPajaro) {
        // La mascota de pie ocupa y = 42..54; el pájaro va en el cielo, en 12..22,
        // justo por donde pasa la mascota cuando salta (sube hasta y = 1)
        obstaculo = { x, static_cast<float>(SUELO_Y - 42), 16, 10 };
    }
    else {
        obstaculo = { x, static_cast<float>(SUELO_Y - 10), 12, 10 };
    }
}

bool JuegoCorrer::comprobarColision() const {
    return (mascota.x < obstaculo.x + obstaculo.ancho) &&
        (mascota.x + mascota.ancho > obstaculo.x) &&
        (mascota.y < obstaculo.y + obstaculo.alto) &&
        (mascota.y + mascota.alto > obstaculo.y);
}

// [UNIFICADO] Los numeros de velocidad son "por paso de 33 ms" (el fotograma del PC). Ahora se mueve
// segun los milisegundos que han pasado (dtMs), asi va igual de rapido aunque cambien los fotogramas por segundo.
bool JuegoCorrer::actualizar(bool saltoPulsado, uint32_t dtMs) {
    if (finJuego) return false;
    if (dtMs > 50) dtMs = 50;                  // tras una pausa larga no pega un salto de golpe
    const float k = dtMs / 33.0f;              // [UNIFICADO] cuantos "pasos de 33 ms" han pasado

    bool saltoRealizado = false;

    // 1. Iniciar salto
    if (saltoPulsado && !estaSaltando) {
        velYMascota = FUERZA_SALTO;
        estaSaltando = true;
        saltoRealizado = true;
    }

    // 2. Física vertical (gravedad)
    mascota.y += velYMascota * k;
    velYMascota += GRAVEDAD * k;

    // Tope del suelo
    if (mascota.y >= SUELO_Y - mascota.alto) {
        mascota.y = static_cast<float>(SUELO_Y - mascota.alto);
        velYMascota = 0.0f;
        estaSaltando = false;
    }

    // 3. Mover obstáculo
    obstaculo.x -= velocidad * k;
    if (obstaculo.x + obstaculo.ancho < 0) {
        puntuacion++;
        colocarObstaculo(static_cast<float>(ANCHO_PANTALLA + 10));   // [NUEVO]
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
bool JuegoCorrer::obstaculoEsPajaro() const { return obstaculoPajaro; }