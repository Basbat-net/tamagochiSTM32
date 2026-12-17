#include "JuegoCocina.h"
#include <cstdlib>

JuegoCocina::JuegoCocina() {
    reiniciar();
}

void JuegoCocina::reiniciar() {
    mascotaAncho = 10;
    mascotaAlto = 8;
    mascotaX = (ANCHO_PANTALLA - mascotaAncho) / 2.0f;
    mascotaY = static_cast<float>(SUELO_Y - mascotaAlto);

    for (int i = 0; i < MAX_OBJETOS; ++i) {
        objetos[i].activo = false;
    }
    msAparicion = 0;
    ultimoComido = TipoComida::NINGUNO; comidos = 0;
}

void JuegoCocina::generarObjeto() {
    for (int i = 0; i < MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) {
            objetos[i].ancho = 6;
            objetos[i].alto = 6;
            objetos[i].x = static_cast<float>(std::rand() % (ANCHO_PANTALLA - objetos[i].ancho));
            objetos[i].y = 0.0f;
            objetos[i].velocidadY = 1.2f + static_cast<float>(std::rand() % 12) / 10.0f;
            // ~35% de probabilidad de que sea veneno (%)
            objetos[i].esVeneno = (std::rand() % 100) < 35;
            // [NUEVO] Qué comida o qué veneno es (al azar dentro de su grupo)
            objetos[i].tipo = static_cast<TipoComida>(
                (objetos[i].esVeneno ? 3 : 0) + std::rand() % 3);
            objetos[i].activo = true;
            break;
        }
    }
}

bool JuegoCocina::comprobarColision(const ObjetoCocina& obj) const {
    return (mascotaX < obj.x + obj.ancho) &&
        (mascotaX + mascotaAncho > obj.x) &&
        (mascotaY < obj.y + obj.alto) &&
        (mascotaY + mascotaAlto > obj.y);
}

// [UNIFICADO] Los numeros de velocidad son "por paso de 33 ms" (el fotograma del PC). Ahora se mueve
// segun los milisegundos que han pasado (dtMs), asi va igual de rapido aunque cambien los fotogramas por segundo.
int JuegoCocina::actualizar(bool izquierdaPulsada, bool derechaPulsada, uint32_t dtMs) {
    if (dtMs > 50) dtMs = 50;
    const float k = dtMs / 33.0f;              // [UNIFICADO] cuantos "pasos de 33 ms" han pasado
    int cambioComida = 0;
    ultimoComido = TipoComida::NINGUNO; comidos = 0;   // [NUEVO]

    // 1. Movimiento horizontal: solo se mueve mientras se mantiene pulsada una dirección
    if (izquierdaPulsada && !derechaPulsada) {
        mascotaX -= VELOCIDAD_MASCOTA * k;
        if (mascotaX < 0.0f) mascotaX = 0.0f;
    }
    else if (derechaPulsada && !izquierdaPulsada) {
        mascotaX += VELOCIDAD_MASCOTA * k;
        if (mascotaX > ANCHO_PANTALLA - mascotaAncho) {
            mascotaX = static_cast<float>(ANCHO_PANTALLA - mascotaAncho);
        }
    }

    // 2. Generar nuevos objetos periódicamente (cada medio segundo)
    msAparicion += dtMs;
    if (msAparicion >= 500) {
        msAparicion -= 500;
        generarObjeto();
    }

    // 3. Mover objetos hacia abajo y comprobar colisiones
    for (int i = 0; i < MAX_OBJETOS; ++i) {
        if (!objetos[i].activo) continue;

        objetos[i].y += objetos[i].velocidadY * k;

        if (comprobarColision(objetos[i])) {
            cambioComida += objetos[i].esVeneno ? -10 : 10;
            ultimoComido = objetos[i].tipo;   // [NUEVO]
            comidos |= static_cast<uint8_t>(1u << static_cast<uint8_t>(objetos[i].tipo));
            objetos[i].activo = false;
        }
        else if (objetos[i].y >= SUELO_Y) {
            objetos[i].activo = false;
        }
    }

    return cambioComida;
}

float JuegoCocina::obtenerMascotaX() const { return mascotaX; }
float JuegoCocina::obtenerMascotaY() const { return mascotaY; }
const ObjetoCocina* JuegoCocina::obtenerObjetos() const { return objetos; }
TipoComida JuegoCocina::obtenerUltimoComido() const { return ultimoComido; }
uint8_t JuegoCocina::obtenerComidos() const { return comidos; }