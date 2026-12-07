#pragma once
#include <cstdint>

struct ObjetoCocina {
    float x, y;
    uint8_t ancho, alto;
    float velocidadY;
    bool esVeneno;
    bool activo;
};

class JuegoCocina {
public:
    static constexpr uint8_t ANCHO_PANTALLA = 128;
    static constexpr uint8_t ALTO_PANTALLA = 64;
    static constexpr uint8_t SUELO_Y = 56;
    static constexpr int MAX_OBJETOS = 6;

private:
    static constexpr float VELOCIDAD_MASCOTA = 3.5f;

    float mascotaX;
    float mascotaY;
    uint8_t mascotaAncho;
    uint8_t mascotaAlto;

    ObjetoCocina objetos[MAX_OBJETOS];
    int contadorAparicion;

    void generarObjeto();
    bool comprobarColision(const ObjetoCocina& obj) const;

public:
    JuegoCocina();

    void reiniciar();
    // Devuelve el cambio de comida en este fotograma (+10, -10 o 0)
    int actualizar(bool izquierdaPulsada, bool derechaPulsada);

    float obtenerMascotaX() const;
    float obtenerMascotaY() const;
    const ObjetoCocina* obtenerObjetos() const;
};