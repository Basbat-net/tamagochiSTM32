#pragma once
#include <cstdint>

// [NUEVO] Qué es cada cosa que cae (las 3 primeras son comida buena)
enum class TipoComida : uint8_t {
    ZANAHORIA, POLLO, TOMATE,       // comida: +10 (POLLO antes era lechuga)
    MEDUSA, HIELO, FUEGO,           // venenos: -10 y cada uno su efecto
    NINGUNO
};

struct ObjetoCocina {
    float x, y;
    uint8_t ancho, alto;
    float velocidadY;
    bool esVeneno;
    bool activo;
    TipoComida tipo;      // [NUEVO]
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
    uint32_t msAparicion;   // [UNIFICADO] antes contaba fotogramas
    TipoComida ultimoComido;   // [NUEVO] lo último que ha cogido (NINGUNO si nada)
    uint8_t comidos;           // [NUEVO] bit (1 << tipo) por cada cosa cogida en este fotograma

    void generarObjeto();
    bool comprobarColision(const ObjetoCocina& obj) const;

public:
    JuegoCocina();

    void reiniciar();
    // Devuelve el cambio de comida en este fotograma (+10, -10 o 0)
    int actualizar(bool izquierdaPulsada, bool derechaPulsada, uint32_t dtMs);   // [UNIFICADO] dtMs = tiempo pasado

    float obtenerMascotaX() const;
    float obtenerMascotaY() const;
    const ObjetoCocina* obtenerObjetos() const;
    // [NUEVO] Qué ha cogido en el último fotograma (para los efectos)
    TipoComida obtenerUltimoComido() const;
    uint8_t obtenerComidos() const;            // [NUEVO] todo lo cogido en este fotograma
};