#pragma once
#include <cstdint>

enum class EstadoMascota {
    DESPIERTO,
    DURMIENDO,
    FELIZ,
    TRISTE,
    MUERTO
};

class Mascota {
private:
    float peso;             // Peso en kg
    int energia;            // 0 a 100
    int felicidad;          // 0 a 100
    int suciedad;           // 0 (limpio) a 100 (muy sucio)
    int comida;             // 0 a 100 (hasta 250 en modo desobediente)
    int contadorSaltos;     // Acumula saltos para bajar 0.1 kg cada 25
    EstadoMascota estado;
    const char* causaMuerte;

    void actualizarEstado();

public:
    Mascota(float pesoInicial = 5.0f, int energiaInicial = 100,
        int felicidadInicial = 50, int suciedadInicial = 10, int comidaInicial = 50);

    void registrarSalto();
    void limpiar(int cantidad = 10);
    void cambiarComida(int cantidad,bool modoDesobediente = false);

    float obtenerPeso() const;
    int obtenerEnergia() const;
    int obtenerFelicidad() const;
    int obtenerSuciedad() const;
    int obtenerComida() const;
    EstadoMascota obtenerEstado() const;
    const char* obtenerNombreEstado() const;
    const char* obtenerCausaMuerte() const;
};